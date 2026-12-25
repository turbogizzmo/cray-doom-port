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
def unblock(raw):
    # A COS absolute file is a blocked dataset: every 512-word block starts with a block
    # control word, and record control words lie between the data words. The low 9 bits
    # of each count the data words up to the next one. Without this, a program longer
    # than one block was loaded with control words inside it.
    w = struct.unpack('>%dQ' % (len(raw) // 8), raw[:len(raw) // 8 * 8])
    out = []; i = 0
    while i < len(w):
        cw = w[i]; n = cw & 0x1ff
        if cw >> 60 == 0o17: break
        out += w[i + 1:i + 1 + n]; i += 1 + n
    return out
words = unblock(open(abs_, 'rb').read())
k = next(i for i, x in enumerate(words) if x >> 60 == 0xE and (x & 0xffffffff) == 0o200)
n = ((words[k] >> 36) & 0xffffff) - 1
data = struct.pack('>%dQ' % len(words), *words)
load = words[k] & 0xffffffff
img = struct.pack('>16Q', *w) + bytes(8 * (base + load - 16)) + data[(k + 1) * 8:(k + 1 + n) * 8]
open(out, 'wb').write(img)
print(out, len(img) // 8, 'words; program at word', oct(base))
