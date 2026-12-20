#!/usr/bin/env python3
"""run_test.py IMAGE.bin EXPECT.txt : run a translated C test bare-metal on cray2sim CPU 0 and compare
the words it leaves at 0o20000 with EXPECT.txt (lines: word-offset value name; offset and value are
Python integer literals). Prints every word, the exit line and the clock count; exit status 1 on a mismatch."""
import os
import sys
sys.path.insert(0, os.environ['CRAY2SIM'])   # a built cray2sim checkout
from cray2.client import Sim  # noqa: E402

M = 2 ** 64
want = []
for line in open(sys.argv[2]):
    if line.strip() and not line.startswith('#'):
        k, v, name = line.split(None, 2)
        want.append((int(k, 0), int(v, 0), name.strip()))
s = Sim()
s.cmd('load %s 0' % os.path.abspath(sys.argv[1]))
s.cmd('start 0 0')
for line in s.go():
    print(line)
got = s.read(0o20000, 32)
s.close()
bad = 0
for k, v, name in want:
    ok = got[k] == v % M
    bad += not ok
    sv = got[k] - M if got[k] >> 63 else got[k]
    print('%-30s word %02o  %016x %22d  %s' % (name, k, got[k], sv, 'ok' if ok else 'WRONG, want %d' % v))
print('PASS' if not bad else 'FAIL %d of %d' % (bad, len(want)))
sys.exit(bad != 0)
