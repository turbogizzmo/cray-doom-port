#!/usr/bin/env python3
"""ppm2png.py IN.ppm... : write IN.png next to each binary PPM (P6), scaled 2x (no libraries)."""
import sys, zlib, struct
def readppm(p):
    d = open(p, 'rb').read(); parts = []; i = 0
    while len(parts) < 4:
        while d[i:i+1].isspace(): i += 1
        j = i
        while not d[j:j+1].isspace(): j += 1
        parts.append(d[i:j]); i = j
    return int(parts[1]), int(parts[2]), d[i+1:]
def png(path, w, h, rgb, scale=2):
    raw = bytearray()
    for y in range(h):
        row = rgb[y*w*3:(y+1)*w*3]
        srow = bytearray()
        for x in range(w): srow += row[x*3:x*3+3] * scale
        for _ in range(scale): raw += b'\0' + srow
    def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w*scale, h*scale, 8, 2, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b''))
for p in sys.argv[1:]:
    w, h, d = readppm(p); png(p[:-4] + '.png', w, h, d)
