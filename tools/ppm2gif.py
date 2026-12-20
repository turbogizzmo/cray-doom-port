#!/usr/bin/env python3
"""ppm2gif.py OUT.gif DELAY_CS IN.ppm...: join binary PPM (P6) frames into a looping animated GIF.
Doom draws with 256 colours, so each frame has at most 256 and gets its own colour table.
No libraries: the LZW coder is below."""
import sys, struct

def readppm(p):
    d = open(p, 'rb').read(); parts = []; i = 0
    while len(parts) < 4:
        while d[i:i+1].isspace(): i += 1
        j = i
        while not d[j:j+1].isspace(): j += 1
        parts.append(d[i:j]); i = j
    return int(parts[1]), int(parts[2]), d[i+1:]

def lzw(indices, mincode=8):
    clear, end = 1 << mincode, (1 << mincode) + 1
    out = bytearray(); acc = 0; nbits = 0
    def emit(code, size):
        nonlocal acc, nbits
        acc |= code << nbits; nbits += size
        while nbits >= 8:
            out.append(acc & 0xff); acc >>= 8; nbits -= 8
    table = {bytes([i]): i for i in range(clear)}
    size = mincode + 1; nxt = end + 1
    emit(clear, size)
    w = b''
    for k in indices:
        wk = w + bytes([k])
        if wk in table:
            w = wk; continue
        emit(table[w], size)
        if nxt < 4096:
            table[wk] = nxt; nxt += 1
            if nxt > (1 << size) and size < 12: size += 1
        else:
            emit(clear, size)
            table = {bytes([i]): i for i in range(clear)}
            size = mincode + 1; nxt = end + 1
        w = bytes([k])
    if w: emit(table[w], size)
    emit(end, size)
    if nbits: out.append(acc & 0xff)
    return bytes(out)

def main():
    out, delay, files = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
    w, h, _ = readppm(files[0])
    g = bytearray(b'GIF89a' + struct.pack('<HHBBB', w, h, 0, 0, 0))
    g += b'\x21\xff\x0bNETSCAPE2.0\x03\x01\x00\x00\x00'          # loop for ever
    for f in files:
        fw, fh, rgb = readppm(f)
        cols = {}; idx = bytearray(fw * fh)
        for p in range(fw * fh):
            c = rgb[p*3:p*3+3]
            n = cols.get(c)
            if n is None:
                n = cols[c] = len(cols)
                if n > 255: sys.exit(f + ': more than 256 colours')
            idx[p] = n
        pal = bytearray(768)
        for c, n in cols.items(): pal[n*3:n*3+3] = c
        g += b'\x21\xf9\x04\x04' + struct.pack('<H', delay) + b'\x00\x00'
        g += b'\x2c' + struct.pack('<HHHHB', 0, 0, fw, fh, 0x87) + pal
        data = lzw(idx)
        g += b'\x08'
        for i in range(0, len(data), 255):
            g += bytes([len(data[i:i+255])]) + data[i:i+255]
        g += b'\x00'
    g += b'\x3b'
    open(out, 'wb').write(g)

main()
