#!/usr/bin/env python3
"""mkc1doom.py PROGRAM.abs WAD OUT.bin "COMMAND LINE" [MEMWORDS [BASE]]
A CRAY-1 memory image for cray1_run that holds Doom, its WAD and its arguments.

Layout, in words relative to the base address BASE (default 0o10000; MEMWORDS is the
machine's memory, default 0o4000000 = 1,048,576 words):
  0o10        heap start (the first word after the WAD)
  0o11        stack top (the last 16-word block of memory)
  0o12, 0o13  the WAD's address in bytes, and its size in bytes
  0o14        BASE, which the channel code adds to make absolute addresses
  0o20-0o77   the command line, ending in a zero byte
  0o100-0o127 the status block (written by the program)
  0o200       the program (ACK's COS absolute file is linked to load here)
  after it    the WAD, unchanged, 8 bytes a word, first byte in the highest bits
Absolute word 0 is the exchange package cray1_run starts from, as in mkimage.py:
monitor mode, base address BASE, limit address MEMWORDS, P at the program's first parcel."""
import sys, struct
abs_, wadf, out, cmd = sys.argv[1:5]
mem = int(sys.argv[5], 0) if len(sys.argv) > 5 else 0o4000000
base = int(sys.argv[6], 0) if len(sys.argv) > 6 else 0o10000
assert base % 16 == 0 and mem % 16 == 0
def put(x, s, e, v):        # bits s..e, 0 = most significant
    return x | (v << (63 - e))
P = 0o1000; XA = 7; MODE = 1
xp = [0] * 16
xp[0] = put(0, 16, 39, P)
xp[1] = put(0, 18, 35, base >> 4)
xp[2] = put(put(0, 18, 35, mem >> 4), 37, 39, MODE)
xp[3] = put(0, 16, 23, XA)
def unblock(raw):
    """The words of a COS blocked dataset without its control words. Every 512-word block
    starts with a block control word; record control words (end of record, file, data)
    lie between the data words. The low 9 bits of each control word count the data words
    up to the next one."""
    w = struct.unpack('>%dQ' % (len(raw) // 8), raw[:len(raw) // 8 * 8])
    out = []; i = 0
    while i < len(w):
        cw = w[i]; typ = cw >> 60; n = cw & 0x1ff
        assert typ in (0, 0o10, 0o16, 0o17), 'not a control word at %d' % i
        if typ == 0o17:
            break
        out += w[i + 1:i + 1 + n]
        i += 1 + n
    return out
words = unblock(open(abs_, 'rb').read())
# the text table: header 0xE, (word count + 1) << 36, load address 0o200; then the image
k = next(i for i, x in enumerate(words) if x >> 60 == 0xE and (x & 0xffffffff) == 0o200)
n = ((words[k] >> 36) & 0xffffff) - 1
prog = struct.pack('>%dQ' % n, *words[k + 1:k + 1 + n])
progwords = (len(prog) + 7) // 8
wad = open(wadf, 'rb').read()
wadwords = (len(wad) + 7) // 8
wadat = (0o200 + progwords + 15) // 16 * 16          # word address of the WAD
heap = wadat + wadwords
top = mem - base - 16
cmdb = cmd.encode('ascii') + b'\0'
assert len(cmdb) <= 48 * 8, 'command line too long'
low = bytearray(8 * 0o200)
struct.pack_into('>5Q', low, 8 * 0o10, heap, top, wadat * 8, len(wad), base)
low[8 * 0o20:8 * 0o20 + len(cmdb)] = cmdb
img = bytearray(struct.pack('>16Q', *xp)) + bytes(8 * (base - 16)) + low + prog
img += bytes(8 * (base + wadat) - len(img)) + wad
img += bytes(-len(img) % 8)
assert len(img) // 8 <= mem
open(out, 'wb').write(img)
print('%s: %d words of %d' % (out, len(img) // 8, mem))
print('  program %d words at %#o, WAD %d words at %#o, heap from %#o, stack top %#o'
      % (progwords, 0o200, wadwords, wadat, heap, top))
print('  free for heap and stack: %d words (%.2f MB)' % (top - heap, (top - heap) * 8 / 1048576))
