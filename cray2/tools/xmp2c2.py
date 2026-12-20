#!/usr/bin/env python3
"""xmp2c2.py: translate ACK's Cray X-MP assembly output into CRAY-2 CAL for cray2sim's assembler.

    python3 -I xmp2c2.py OUT.cal RUNTIME.cal FILE.s [FILE.s ...]

Inputs are either ACK compiler output (`ack -mcos -c.s`, the pseudo-ops of
mach/crayxmp/ncg/table, e.g. `lc a1,15`, `ldl s1,16`) or hand-written X-MP CAL
(ACK's mach/crayxmp/libem/*.s, e.g. `s1  1,a7`). The pseudo-ops are first
expanded to X-MP CAL exactly as plat/cos/include/cal/macros.s expands them, then
each X-MP instruction is rewritten as one or more CRAY-2 instructions
(HR-2000, May 1985, section 3).

Register mapping and the CRAY-2 gaps it covers:
  X-MP B00 (return address)  -> A5.  `r label` becomes `A5 label` + `J A5` (002kxk
                                       puts the return parcel address in A5).
  X-MP A5  (ACK heap pointer) -> Local Memory word 0 (read only, for stack checks).
  X-MP B01                    -> Local Memory word 1.
  A0, S0 (ACK's condition registers) stay A0, S0; CRAY-2 branches name them.
  CRAY-2 has no A-register Common Memory access, no A copy, no add-immediate,
  no mask, complement or negate instruction and no single-register shift by Ak.
  Those use a scratch register saved to and restored from Local Memory words 2-5.
RUNTIME.cal is CRAY-2 CAL placed first (start-up code and error stops).
"""
import math
import re
import sys

LM_HP, LM_B01, LM_ACOPY, LM_S1, LM_S2, LM_A1 = 0, 1, 2, 3, 4, 5

PSEUDO = {'lc', 'lba', 'tr', 'ld', 'ldl', 'st', 'stl', 'push', 'pop', 'inra', 'dcra', 'iadd', 'isub',
          'ineg', 'fadd', 'fsub', 'fmul', 'fneg', 'ands', 'andsc', 'iors', 'xors', 'nots', 'lmask',
          'rmask', 'lshc', 'lsha', 'lshaw', 'rshc', 'rsha'}
JUMPS = {'jaz': 'JZ A0', 'jan': 'JN A0', 'jap': 'JP A0', 'jam': 'JM A0',
         'jsz': 'JZ S0', 'jsn': 'JN S0', 'jsp': 'JP S0', 'jsm': 'JM S0'}
IGNORE = {'entry', 'ext', 'end', 'start', 'section', 'ident', 'killreg', 'killcc'}
NAME = r"[@%A-Za-z_][\w@%]*"


def blm(b):
    """Local Memory word standing in for X-MP B register b (B01-B77; B00 is A5)."""
    n = int(b[1:], 8)
    return LM_B01 if n == 1 else 8 + n


class Err(Exception):
    pass


def cray_float(x):
    """64-bit Cray floating point: sign, 15-bit exponent biased by 0o40000, 48-bit coefficient."""
    if x == 0:
        return 0
    m, e = math.frexp(abs(x))
    c = int(m * (1 << 48))
    if c / (1 << 48) != m:
        raise Err('float %r needs more than 48 bits' % x)
    return (1 << 63 if x < 0 else 0) | ((e + 0o40000) << 48) | c


class Translator:
    def __init__(self):
        self.code, self.data = [], []
        self.codesyms, self.datasyms = set(), set()
        self.entries, self.defined, self.externs = {}, {}, set()

    # ---------------- names and expressions ----------------
    def mangle(self, name):
        if name in self.local:
            return self.local[name]
        g = name.replace('@', '_a').replace('%', '_p')
        # global if this file declares it `entry` or does not define it; otherwise local to the file
        # (ACK names file-static C objects @name too, so the prefix alone does not decide)
        glob = name in self.entries[self.fi] or name not in self.defined[self.fi]
        return ('G' if glob else 'F%d' % self.fi) + ('' if g[0] == '_' else '_') + g

    def expr(self, e, kind='W', strict=False):
        """X-MP CAL expression -> Python expression for cal2. W.name = word address of a data label,
        P.name = parcel address of a code label; a bare name takes `kind`."""
        e = e.strip()
        out, pos = '', 0
        tok = re.compile(r"\s*(?:(?P<oct>[oO]'[0-7]+)|(?P<hex>[xX]'[0-9a-fA-F]+)|(?P<num>\d+[fb]?)|(?P<pre>[wWpP])\.(?P<pn>%s)|(?P<pw>[wWpP])\.(?P<pd>\d+)|(?P<name>%s)|(?P<op>[-+*/()]))" % (NAME, NAME))
        while pos < len(e):
            m = tok.match(e, pos)
            if not m:
                raise Err('bad expression ' + e)
            pos = m.end()
            if m.group('oct'):
                out += '0o' + m.group('oct')[2:]
            elif m.group('hex'):
                out += '0x' + m.group('hex')[2:]
            elif m.group('num'):
                n = m.group('num')
                out += self.locref(n) if n[-1] in 'fb' else n
            elif m.group('pd'):
                out += m.group('pd')
            elif m.group('pn') or m.group('name'):
                nm = m.group('pn') or m.group('name')
                if nm not in self.codesyms and nm not in self.datasyms:
                    if strict and not m.group('pre'):   # a bare name in an operand no rule
                        # matched (such as /Hs2) means a form is missing: refuse rather than guess
                        raise Err('unknown name %s in %s' % (nm, e))
                    self.externs.add(nm)
                k = (m.group('pre') or kind).upper()
                s = self.mangle(nm)
                out += '(%s//4)' % s if k == 'W' else s
            else:
                out += '//' if m.group('op') == '/' else m.group('op')
        return out

    def locref(self, r):
        n, d = r[:-1], r[-1]
        defs = self.locdefs.get(n, [])
        if d == 'f':
            c = [u for p, u in defs if p > self.lineno]
            if c:
                return c[0]
        else:
            c = [u for p, u in defs if p <= self.lineno]
            if c:
                return c[-1]
        raise Err('no local label ' + r)

    # ---------------- scratch registers ----------------
    def scratch(self, kind, avoid, slot):
        for n in range(1, 8):
            r = '%s%d' % (kind, n)
            if r not in avoid:
                return r, ['[%d] %s' % (slot, r)], ['%s [%d]' % (r, slot)]
        raise Err('no scratch')

    def areg(self, a, avoid, pre, post):
        """Operand A register; the X-MP heap pointer A5 is read from Local Memory."""
        if a != 'A5':
            return a
        r, sv, rs = self.scratch('A', avoid | {'A5'}, LM_A1)
        pre += sv + ['%s [%d]' % (r, LM_HP)]
        post[:0] = rs
        return r

    # ---------------- one X-MP CAL instruction ----------------
    def xmp(self, res, opd):
        res, opd = res.strip(), opd.strip()
        R, O = res.upper(), opd.upper()
        E = self.code.append
        reg = re.compile(r'^([AS][0-7])$')
        if res in IGNORE or res == 'bss':
            return
        # jumps
        if res == 'j':
            if O == 'B00':
                return E('J A5')
            if re.match(r'^B[0-7][0-7]$', O):    # jump through another B register: via A0, which
                E('A0 [%d]' % blm(O))            # ACK uses only as a condition register
                return E('J A0')
            return E('J %s' % self.expr(opd, 'P'))
        if res == 'r':
            E('A5 %s' % self.expr(opd, 'P'))
            return E('J A5')
        if res in JUMPS:
            return E('%s,%s' % (JUMPS[res], self.expr(opd, 'P')))
        # stores: exp,Ah Ri
        m = re.match(r'^(.*),(A[0-7])$', R)
        if m and reg.match(O):
            return self.mem(store=True, r=O, e=res[:m.end(1)], ah=m.group(2))
        # loads: Ri exp,Ah
        m = re.match(r'^(.*),(A[0-7])$', O)
        if m and reg.match(R):
            return self.mem(store=False, r=R, e=opd[:m.end(1)], ah=m.group(2))
        # B register targets
        if re.match(r'^B[0-7][0-7]$', R):
            if not re.match(r'^A[0-7]$', O):
                raise Err('B from ' + opd)
            if R == 'B00':
                return self.acopy('A5', O)
            return E('[%d] %s' % (blm(R), O))
        if R[0] == 'A' and reg.match(R):
            return self.adest(R, O, opd)
        if R[0] == 'S' and reg.match(R):
            return self.sdest(R, O, opd)
        raise Err('unhandled %s %s' % (res, opd))

    def mem(self, store, r, e, ah):
        E = self.code.extend
        pre, post = [], []
        ah = None if ah == 'A0' else self.areg(ah, {r}, pre, post)
        e = self.expr(e) if e.strip() else '0'
        if ah is None:
            addr = '(%s)' % e
        elif e == '0':
            addr = '(%s)' % ah
        else:
            addr = '(%s,%s)' % (ah, e)
        if r[0] == 'S':
            body = ['%s %s' % (addr, r)] if store else ['%s %s' % (r, addr)]
        else:  # A register through a scratch S register
            s, sv, rs = self.scratch('S', set(), LM_S1)
            body = sv + (['%s %s' % (s, r), '%s %s' % (addr, s)] if store else
                         ['%s %s' % (s, addr), '%s %s' % (r, s)]) + rs
        E(pre + body + post)

    def acopy(self, dst, src):
        if dst != src:
            self.code.extend(['[%d] %s' % (LM_ACOPY, src), '%s [%d]' % (dst, LM_ACOPY)])

    def adest(self, i, O, opd):
        E = self.code.extend
        if i == 'A5':
            raise Err('write to the heap pointer')
        pre, post = [], []
        m = re.match(r'^(A[0-7])([-+*])(A[0-7]|1)$', O)
        if m:
            j = self.areg(m.group(1), {i, m.group(3)}, pre, post)
            if m.group(3) == '1':
                x, sv, rs = self.scratch('A', {i, j}, LM_A1 if 'A5' != m.group(1) else LM_S2)
                return E(pre + sv + ['%s 1' % x, '%s %s%s%s' % (i, j, m.group(2), x)] + rs + post)
            k = self.areg(m.group(3), {i, j}, pre, post)
            if 'A0' in (m.group(1), m.group(3)):
                raise Err('A0 as an arithmetic operand: ' + opd)
            return E(pre + ['%s %s%s%s' % (i, j, m.group(2), k)] + post)
        if re.match(r'^S[0-7]$', O):
            return E(['%s %s' % (i, O)])
        if O == 'B00':
            return self.acopy(i, 'A5')
        if re.match(r'^B(0[1-7]|[1-7][0-7])$', O):
            return E(['%s [%d]' % (i, blm(O))])
        if re.match(r'^ZS[0-7]$', O):
            s, sv, rs = self.scratch('S', set(), LM_S1)
            return E(sv + ['%s Z%s' % (s, O[1:]), '%s %s' % (i, s)] + rs)
        if re.match(r'^A[0-7]$', O):
            j = self.areg(O, {i}, pre, post)
            E(pre)
            self.acopy(i, j)
            return E(post)
        return E(['%s %s' % (i, self.expr(opd, strict=True))])

    def sdest(self, i, O, opd):
        E = self.code.extend
        S = r'S[0-7]'

        def zero_or_ones(val, avoid):           # a scratch S register holding val
            x, sv, rs = self.scratch('S', avoid, LM_S2)
            return x, sv + ['%s %d' % (x, val)], rs
        if re.match('^%s$' % S, O):
            return E([] if O == i else ['%s %s' % (i, O)])
        if re.match(r'^\+?A[0-7]$', O):
            pre, post = [], []
            a = self.areg(O.lstrip('+'), set(), pre, post)
            return E(pre + ['%s %s%s' % (i, '+' if O[0] == '+' else '', a)] + post)
        m = re.match(r'^([<>])(\d+)$', O)
        if m:
            n = int(m.group(2))
            v = (1 << n) - 1 if m.group(1) == '<' else ((1 << n) - 1) << (64 - n)
            return E(['%s %d' % (i, v)])
        m = re.match(r'^(#|-|\+F|-F)(%s)$' % S, O)
        if m:
            op, j = m.groups()
            if op == '#':
                x, pre, post = (i, ['%s -1' % i], []) if i != j else zero_or_ones(-1, {i, j})
                return E(pre + ['%s #%s&%s' % (i, j, x)] + post)
            x, pre, post = (i, ['%s 0' % i], []) if i != j else zero_or_ones(0, {i, j})
            return E(pre + ['%s %s%s%s' % (i, x, op, j)] + post)
        m = re.match(r'^(%s)([&!\\])SB$' % S, O)
        if m:   # X-MP: Sk with k=0 written SB is the sign bit 2**63; the CRAY-2 has no such operand
            x, pre, post = zero_or_ones(-(1 << 63), {i, m.group(1)})
            return E(pre + ['%s %s%s%s' % (i, m.group(1), m.group(2), x)] + post)
        m = re.match(r'^(%s)([-+*]F?|[&!\\])(%s)$' % (S, S), O)
        if m:
            if 'S0' in (m.group(1), m.group(3)):
                raise Err('S0 as an operand: ' + opd)
            return E(['%s %s%s%s' % (i, m.group(1), m.group(2), m.group(3))])
        m = re.match(r'^#(%s)&(%s)$' % (S, S), O)
        if m:
            return E(['%s #%s&%s' % (i, m.group(1), m.group(2))])
        m = re.match(r'^(%s)([<>])(\d+)$' % S, O)
        if m:
            if m.group(1) != i:
                raise Err('shift of another register: ' + opd)
            n = int(m.group(3))
            if n == 0:
                return
            if m.group(2) == '>' and n >= 64:
                return E(['%s 0' % i])
            return E(['%s %s%s%d' % (i, i, m.group(2), n)])
        m = re.match(r'^(%s)([<>])(A[0-7])$' % S, O)
        if m:
            if m.group(1) != i:
                raise Err('shift of another register: ' + opd)
            pre, post = [], []
            a = self.areg(m.group(3), set(), pre, post)
            z, sv, rs = zero_or_ones(0, {i})
            body = '%s %s,%s<%s' % (i, i, z, a) if m.group(2) == '<' else '%s %s,%s>%s' % (i, z, i, a)
            return E(pre + sv + [body] + rs + post)
        m = re.match(r'^(%s),(%s)<(A[0-7])$' % (S, S), O)
        if m and m.group(1) == i:
            pre, post = [], []
            a = self.areg(m.group(3), set(), pre, post)
            return E(pre + ['%s %s,%s<%s' % (i, i, m.group(2), a)] + post)
        if re.match(r'^ZS[0-7]$', O):
            return E(['%s %s' % (i, O)])
        m = re.match(r'^/H(%s)$' % S, O)
        if m:
            return E(['%s /H%s' % (i, m.group(1))])
        m = re.match(r'^(%s)\*I(%s)$' % (S, S), O)
        if m:
            return E(['%s %s*I%s' % (i, m.group(1), m.group(2))])
        return E(['%s %s' % (i, self.expr(opd, strict=True))])

    # ---------------- ACK pseudo-ops -> X-MP CAL (plat/cos/include/cal/macros.s) ----------------
    def pseudo(self, op, a):
        x = self.xmp
        if op == 'lc':
            r, n = a
            if re.match('^' + NAME + '$', n):
                kind = 'P' if n in self.codesyms else 'W'
                return x(r, '%s.%s' % (kind, n))
            return x(r, n)
        if op == 'lba':
            r, lab = a
            m = re.match(r'^(%s)([-+]\d+)?$' % NAME, lab)
            return x(r, '%s*8%s' % ('W.' + m.group(1), m.group(2) or ''))
        if op == 'tr':
            return x(a[0], a[1]) if a[0] != a[1] else None

        def wordexp(L):
            m = re.match(r'^(%s)([-+])(\d+)$' % NAME, L)
            if m:
                return 'W.%s%s%d' % (m.group(1), m.group(2), int(m.group(3)) // 8)
            return L if re.match(r'^-?\d+$', L) else 'W.' + L
        if op == 'ld':
            return x(a[0], '%s,%s' % (wordexp(a[1]), a[2]))
        if op == 'st':
            return x('%s,%s' % (wordexp(a[0]), a[1]), a[2])
        if op == 'ldl':
            return x(a[0], '(%s)/8,a6' % a[1])
        if op == 'stl':
            return x('(%s)/8,a6' % a[0], a[1])
        if op == 'push':
            x('a7', 'a7-1')
            return x(',a7', a[0])
        if op == 'pop':
            x(a[0], ',a7')
            return x('a7', 'a7+1')
        two = {'inra': '%s+1', 'dcra': '%s-1'}
        if op in two:
            return x(a[0], two[op] % a[0])
        three = {'iadd': '%s+%s', 'isub': '%s-%s', 'fadd': '%s+F%s', 'fsub': '%s-F%s', 'fmul': '%s*F%s',
                 'ands': '%s&%s', 'iors': '%s!%s', 'xors': '%s\\%s'}
        if op in three:
            return x(a[0], three[op] % (a[1], a[2]))
        if op == 'andsc':
            return x(a[0], '#%s&%s' % (a[2], a[1]))
        one = {'ineg': '-%s', 'fneg': '-F%s', 'nots': '#%s'}
        if op in one:
            return x(a[0], one[op] % a[1])
        if op == 'lmask':
            return x(a[0], '>' + a[1])
        if op == 'rmask':
            return x(a[0], '<' + a[1])
        if op == 'lshc':
            return x(a[0], '%s<%s' % (a[0], a[1]))
        if op == 'rshc':
            return x(a[0], '%s>%s' % (a[0], a[1]))
        if op == 'lsha':
            return x(a[0], '%s<%s' % (a[0], a[1]))
        if op == 'rsha':
            return x(a[0], '%s>%s' % (a[0], a[1]))
        if op == 'lshaw':
            return x(a[0], '%s,%s<%s' % (a[0], a[1], a[2]))
        raise Err('pseudo-op ' + op)

    # ---------------- files ----------------
    def parse(self, text):
        out = []
        for raw in text.splitlines():
            if not raw.strip() or raw.lstrip().startswith(('*', '!')):
                continue
            s = raw.split(';', 1)[0].rstrip()
            label = None
            m = re.match(r'^\s*(%s|\d+):\s*(.*)$' % NAME, s)
            if m:
                label, s = m.group(1), m.group(2)
            f = s.split()
            out.append((label, f[0] if f else '', ' '.join(f[1:]) if len(f) > 1 else ''))
        return out

    def scan(self, fi, lines):
        """First pass: which labels are code and which are data."""
        sect = 'code'
        self.defined[fi] = {lb for lb, op, arg in lines if lb and op != 'section'}
        self.entries[fi] = set()
        for label, op, arg in lines:
            if op == 'entry':
                self.entries[fi].update(a.strip() for a in arg.split(','))
            if op == 'ext':                       # declared externals are code entry points
                self.codesyms.update(a.strip() for a in arg.split(','))
            if op == 'section':
                sect = 'code' if arg.split(',')[0].strip().lower() == 'code' else 'data'
                continue
            if label and not label.isdigit():
                (self.codesyms if sect == 'code' and not arg.lower().startswith('w.') else self.datasyms).add(label)

    def translate(self, fi, lines):
        self.fi, self.local, self.locdefs = fi, {}, {}
        for n, (label, op, arg) in enumerate(lines):
            if label and label.isdigit():
                self.locdefs.setdefault(label, []).append((n, 'F%d_L%s_%d' % (fi, label, n)))
        sect = 'code'
        for n, (label, op, arg) in enumerate(lines):
            self.lineno = n
            try:
                if op == 'section':
                    sect = 'code' if arg.split(',')[0].strip().lower() == 'code' else 'data'
                    continue
                if label:
                    name = [u for p, u in self.locdefs.get(label, []) if p == n][0] if label.isdigit() \
                        else self.mangle(label)
                    if sect == 'code':
                        self.code.append('%s:' % name)
                    else:
                        self.data += ['ALIGN', '%s:' % name]
                if not op or op == '=':
                    continue
                if sect == 'data':
                    if op in ('data', 'con'):
                        for v in arg.split(','):
                            v = v.strip()
                            if re.match(r'^-?\d+$', v) or v.lower().startswith("o'"):
                                w = int(self.expr(v), 0) if v[0] != '-' else int(v)
                            elif re.match(r'^-?[\d.]+(e[-+]?\d+)?$', v, re.I):
                                w = cray_float(float(v))
                            else:
                                self.data.append('CON %s' % self.expr(v))
                                continue
                            self.data.append('CON %d' % (w & (2 ** 64 - 1)))
                    elif op in ('ilb', 'dlb'):
                        # macros.s: ILB = VWD 39/0,24/P.(A),1/0 (code byte address, parcel*2);
                        #           DLB = VWD 39/0,22/W.(A),3/0 (data byte address, word*8)
                        self.data.append('CON (%s)*%d' % (self.expr(arg, 'P' if op == 'ilb' else 'W'),
                                                          2 if op == 'ilb' else 8))
                    elif op == 'bssz':
                        self.data.append('BSSZ %s' % self.expr(arg))
                    elif op not in IGNORE and op != 'bss':
                        raise Err('data-section op ' + op)
                    continue
                if op in PSEUDO and op not in ('j', 'r'):
                    self.pseudo(op, [t.strip() for t in arg.split(',')])
                else:
                    self.xmp(op, arg)
            except Err as e:
                raise Err('file %d line %d (%s %s %s): %s' % (fi, n + 1, label, op, arg, e))


def main():
    out, runtime, files = sys.argv[1], sys.argv[2], sys.argv[3:]
    t = Translator()
    parsed = [t.parse(open(f).read()) for f in files]
    for g in re.findall(r'^G_a(\w+):', open(runtime).read(), re.M):
        t.codesyms.add('@' + g)
    for fi, lines in enumerate(parsed):
        t.scan(fi, lines)
    for fi, lines in enumerate(parsed):
        t.translate(fi, lines)
    with open(out, 'w') as f:
        f.write('; generated by xmp2c2.py from %s\n' % ' '.join(files))
        f.write(open(runtime).read())
        f.write('\n'.join(t.code + t.data) + '\n')
    print('%s: %d code lines, %d data lines' % (out, len(t.code), len(t.data)))
    if t.externs:
        print('undefined externals (%d): %s' % (len(t.externs), ' '.join(sorted(t.externs))))


if __name__ == '__main__':
    main()
