#!/usr/bin/env python3
"""angwrap.py FILE...: wrap assignments to angle variables in ANGMASK(), in place.
An angle_t is 64 bits on a Cray; Doom expects angle arithmetic to wrap at 2^32.
Handles `A += e;`, `A -= e;` and `A = e;` where e has + - or <<, for the angle
lvalues named below. Comparisons are fixed by hand."""
import re, sys
NAMES = r'(?:[\w]+->)*(?:angle|an|bangle|exact|lineangle|moveangle|deltaangle|viewangle|angle1|angle2|span|tspan|badguyangle|diffang|distangle|offsetangle|rw_normalangle|rw_centerangle|rw_angle1|ang)'
pat = re.compile(r'^(\s*)(' + NAMES + r')\s*(\+=|-=|=)\s*([^;]*);(.*)$')
for f in sys.argv[1:]:
    L = open(f, encoding='latin-1').read().split('\n')
    for i, l in enumerate(L):
        m = pat.match(l)
        if not m or 'ANGMASK' in l or 'FINEANGLE' in l:
            continue
        ind, lv, op, e, rest = m.groups()
        if op == '=' and not re.search(r'[-+]|<<', e):
            continue
        if op != '=':
            e = '%s %s (%s)' % (lv, op[0], e.strip())
        L[i] = '%s%s = ANGMASK(%s);%s' % (ind, lv, e.strip(), rest)
        print('%s:%d: %s' % (f, i + 1, L[i].strip()))
    open(f, 'w', encoding='latin-1').write('\n'.join(L))
