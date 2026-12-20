#!/usr/bin/env python3
"""mkimage.py PROGRAM.abs OUT.bin [BASE_WORDS] : a CRAY-1 memory image for cray1_run.
Word 0: an exchange package (the CRAY-1 layout that cray-sim's
exchange_packet.h reads in CRAY1_MODE) that starts the program in monitor mode with base address
BASE (default 0o10000 words), limit 1M words, P = parcel 0o1000 (word 0o200, where ACK's COS
loader image starts its code). The COS absolute file holds loader tables (module names, dates) and then a text table: a
header word 0xE... whose low 32 bits are the load address (word 0o200, after the Job
Communication Block COS would have there), followed by the memory image. That image is
copied to BASE + its load address."""
import sys, struct
abs_, out = sys.argv[1], sys.argv[2]
base = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0o10000
def put(x, s, e, v):        # bits s..e, 0 = most significant
    return x | (v << (63 - e))
P = 0o1000; LA = 0x100000; XA = 7; MODE = 1
w = [0] * 16
w[0] = put(0, 16, 39, P)
w[1] = put(0, 18, 35, base >> 4)
w[2] = put(put(0, 18, 35, LA >> 4), 37, 39, MODE)
w[3] = put(0, 16, 23, XA)
data = open(abs_, 'rb').read()
words = struct.unpack('>%dQ' % (len(data) // 8), data[:len(data) // 8 * 8])
k = next(i for i, x in enumerate(words) if x >> 60 == 0xE and (x & 0xffffffff) == 0o200)
load = words[k] & 0xffffffff
img = struct.pack('>16Q', *w) + bytes(8 * (base + load - 16)) + data[(k + 1) * 8:]
open(out, 'wb').write(img)
print(out, len(img) // 8, 'words; program at word', oct(base))
