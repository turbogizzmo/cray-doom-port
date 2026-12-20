#!/usr/bin/env python3
"""sra.py FILE...: rewrite every right shift `a >> b` in C source as SRA(a, b), in place.

Why: Cray Standard C on UNICOS fills with 0s when a negative signed value is shifted
right (documented in the Cray C reference manual, S-2179, "Shift operators"), and Doom
expects the sign to be kept (x >> FRACBITS on negative fixed-point numbers). SRA() in
crayport.h shifts arithmetically. A shift by ANGLETOFINESHIFT (an angle being turned into
a table index) becomes FINEANGLE(a) instead, which first wraps the angle to 32 bits.

`a >>= b` is left alone and reported: those are fixed by hand.
Operands are found with a small precedence-aware scanner (shift binds tighter than
relational, equality, bitwise and logical operators, looser than + - * / % and unary).
"""
import re, sys

TOK = re.compile(r'''
   (?P<ws>[ \t\r\f\v]+|\\\n)
 | (?P<nl>\n)
 | (?P<com>/\*.*?\*/|//[^\n]*)
 | (?P<str>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
 | (?P<num>\.?[0-9][0-9A-Za-z_.]*)
 | (?P<id>[A-Za-z_][A-Za-z_0-9]*)
 | (?P<op>>>=|<<=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[-+*/%&|^~!<>=?:,;.(){}\[\]#])
''', re.S | re.X)

KEYWORDS = {'return', 'case', 'else', 'do', 'if', 'while', 'for', 'switch', 'sizeof',
            'int', 'unsigned', 'long', 'short', 'char', 'signed', 'const', 'static',
            'extern', 'register', 'goto', 'default'}
OPEN, CLOSE = {'(': ')', '[': ']', '{': '}'}, {')': '(', ']': '[', '}': '{'}


def tokenize(src):
    toks, pos, line_is_directive = [], 0, False
    bol = True
    while pos < len(src):
        m = TOK.match(src, pos)
        if not m:
            raise SystemExit('cannot tokenize at %r' % src[pos:pos + 30])
        kind = m.lastgroup
        text = m.group()
        if kind == 'op' and text == '#' and bol:
            line_is_directive = True
        if kind == 'nl':
            # a newline only matters inside a preprocessor directive
            if line_is_directive:
                toks.append(('dirend', text, m.start(), m.end()))
            line_is_directive = False
            bol = True
        elif kind not in ('ws', 'com'):
            toks.append((kind, text, m.start(), m.end()))
            bol = False
        pos = m.end()
    return toks


def is_stop_back(t):
    k, s = t[0], t[1]
    if k == 'dirend':
        return True
    if k == 'op' and s in ('<', '>', '<=', '>=', '==', '!=', '&&', '||', '?', ':', '=', ',',
                           ';', '|', '^', '#', '>>=', '<<=', '+=', '-=', '*=', '/=', '%=',
                           '&=', '|=', '^=', '{', '}'):
        return True
    return False


def left_operand(toks, i):
    """index of first token of the left operand of the shift at toks[i]"""
    j = i - 1
    need = True            # need an operand (scanning backwards)
    start = i
    while j >= 0:
        k, s = toks[j][0], toks[j][1]
        if need:
            if k in ('id', 'num', 'str') and not (k == 'id' and s in KEYWORDS):
                need = False; start = j; j -= 1; continue
            if k == 'op' and s in (')', ']'):
                depth, jj = 0, j
                while jj >= 0:
                    if toks[jj][1] in CLOSE: depth += 1
                    elif toks[jj][1] in OPEN: depth -= 1
                    if depth == 0: break
                    jj -= 1
                start = jj
                # `x[...]` needs x; `(...)` is a complete operand (maybe a call)
                if s == ']':
                    need = True
                else:
                    need = False
                    if jj > 0 and toks[jj - 1][0] == 'id' and toks[jj - 1][1] not in KEYWORDS:
                        start = jj - 1; jj -= 1      # function call
                j = jj - 1; continue
            if k == 'op' and s in ('++', '--'):
                start = j; j -= 1; continue
            break
        else:
            if k == 'op' and s in ('.', '->'):
                need = True; start = j; j -= 1; continue
            if k == 'op' and s in ('+', '-', '*', '/', '%', '<<', '>>', '&'):
                if s == '&':
                    # binary & binds looser than shift: stop; unary & would follow a stop
                    # or an open bracket
                    prev = toks[j - 1] if j > 0 else None
                    if prev is None or is_stop_back(prev) or prev[1] in OPEN or \
                            (prev[0] == 'id' and prev[1] in KEYWORDS):
                        start = j; j -= 1; continue
                    break
                need = True; start = j; j -= 1; continue
            if k == 'op' and s in ('!', '~', '++', '--'):
                start = j; j -= 1; continue
            if k == 'op' and s == ')':
                # a cast in front of the operand
                depth, jj = 0, j
                while jj >= 0:
                    if toks[jj][1] in CLOSE: depth += 1
                    elif toks[jj][1] in OPEN: depth -= 1
                    if depth == 0: break
                    jj -= 1
                start = jj; j = jj - 1; continue
            break
    if need and start == i:
        raise SystemExit('no left operand at token %d' % i)
    return start


def right_operand(toks, i):
    """index one past the last token of the right operand"""
    j = i + 1
    while j < len(toks):
        k, s = toks[j][0], toks[j][1]
        if k == 'dirend':
            break
        if k == 'op':
            if s in OPEN:
                depth, jj = 0, j
                while jj < len(toks):
                    if toks[jj][1] in OPEN: depth += 1
                    elif toks[jj][1] in CLOSE: depth -= 1
                    if depth == 0: break
                    jj += 1
                j = jj + 1; continue
            if s in CLOSE or s in ('<<', '>>', '<', '>', '<=', '>=', '==', '!=', '&', '^', '|',
                                   '&&', '||', '?', ':', ',', ';', '=', '>>=', '<<=', '+=',
                                   '-=', '*=', '/=', '%=', '&=', '|=', '^='):
                break
        j += 1
    return j


def rewrite(src, name):
    n = 0
    while True:
        toks = tokenize(src)
        idx = next((i for i, t in enumerate(toks) if t[0] == 'op' and t[1] == '>>'), None)
        if idx is None:
            break
        a = left_operand(toks, idx)
        b = right_operand(toks, idx)
        left = src[toks[a][2]:toks[idx - 1][3]]
        right = src[toks[idx + 1][2]:toks[b - 1][3]]
        if right.strip() == 'ANGLETOFINESHIFT':
            new = 'FINEANGLE(%s)' % left.strip()
        else:
            new = 'SRA(%s, %s)' % (left.strip(), right.strip())
        src = src[:toks[a][2]] + new + src[toks[b - 1][3]:]
        n += 1
    for t in tokenize(src):
        if t[1] == '>>=':
            line = src.count('\n', 0, t[2]) + 1
            print('%s:%d: >>= left for hand fixing' % (name, line))
    return src, n


if __name__ == '__main__':
    for f in sys.argv[1:]:
        with open(f, encoding='latin-1') as h:
            s = h.read()
        out, n = rewrite(s, f)
        if n:
            with open(f, 'w', encoding='latin-1') as h:
                h.write(out)
            print('%s: %d shifts rewritten' % (f, n))
