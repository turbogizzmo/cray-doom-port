#!/usr/bin/env python3
"""opscan.py PROGRAM.abs PROGRAM.map : which instructions does the linked program hold?
The simulator used here is an X-MP processor started from a CRAY-1 exchange package
(CRAY1_MODE), so it would also run instructions a CRAY-1 does not have. This reads every
code section named in the load map, steps through it one instruction at a time (two
parcels for 006, 007, 010-017, 020, 021, 040, 041 and 100-137, one for the rest) and
counts the operation codes. It lists separately the codes the X-MP added to the CRAY-1's
set, and any vector instruction (140-177). It counts what is in the file, not what runs."""
import sys, re, struct, collections
def unblock(raw):       # as in mkc1doom.py
    w = struct.unpack('>%dQ' % (len(raw) // 8), raw[:len(raw) // 8 * 8])
    out = []; i = 0
    while i < len(w):
        cw = w[i]; typ = cw >> 60; n = cw & 0x1ff
        if typ == 0o17: break
        out += w[i + 1:i + 1 + n]; i += 1 + n
    return out
words = unblock(open(sys.argv[1], 'rb').read())
k = next(i for i, x in enumerate(words) if x >> 60 == 0xE and (x & 0xffffffff) == 0o200)
img = words[k + 1:]
two = set([0o006, 0o007] + list(range(0o010, 0o022)) + [0o040, 0o041] + list(range(0o100, 0o140)))
count = collections.Counter(); odd = collections.Counter(); nsec = 0; total = 0
for l in open(sys.argv[2]):
    m = re.match(r'\s+\S+\s+Code\s+\d+\s+([0-7]+)a\s+(\d+)\s*$', l)
    if not m: continue
    nsec += 1
    a = int(m.group(1), 8) - 0o200; n = int(m.group(2))
    par = []
    for w in img[a:a + n]:
        par += [(w >> 48) & 0xffff, (w >> 32) & 0xffff, (w >> 16) & 0xffff, w & 0xffff]
    i = 0
    while i < len(par):
        p = par[i]; gh = p >> 9; ii = (p >> 6) & 7; j = (p >> 3) & 7; kk = p & 7
        if p == 0 and all(x == 0 for x in par[i:]):   # padding to the end of the section
            break
        count[gh] += 1; total += 1
        x = None
        if gh == 0 and p: x = '000 with fields'
        elif gh == 1 and (ii > 4 or (ii == 2 and kk) or (ii == 4 and kk)): x = '001%o%o%o' % (ii, j, kk)
        elif gh == 2 and ii > 2: x = '002%o' % ii
        elif gh == 3 and ii > 0: x = '003%o' % ii
        elif gh in (0o26, 0o27) and kk: x = '%03o..%o' % (gh, kk)
        elif gh == 0o70 and kk: x = '070..%o' % kk
        elif gh in (0o72, 0o73) and kk: x = '%03o..%o' % (gh, kk)
        elif gh >= 0o140: x = '%03o (vector)' % gh
        if x: odd[x] += 1
        i += 2 if gh in two else 1
print('%d code sections, %d instructions' % (nsec, total))
print('operation codes present (octal, count):')
print(' '.join('%03o:%d' % (g, c) for g, c in sorted(count.items())))
print('not in the CRAY-1 set, or vector:', dict(odd) if odd else 'none')
