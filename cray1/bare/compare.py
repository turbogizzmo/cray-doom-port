#!/usr/bin/env python3
"""compare.py REFERENCE.txt CRAY.txt [STATUS.log [STATUS_SECONDS]]
Compare a CRAY-1 run's output (out.txt, written by channel 3) with the reference build's
output for the same arguments (plus -ascii -noesc on the reference).
- 'C' lines: one per frame, the frame buffer's check sums (see c1video.c). A frame
  counts as identical when the whole line is.
- Text frames: the line 'frame N, gametic M' and the 24 lines after it.
With STATUS.log (cray1_run's status lines) it also prints instructions per frame: with
InstructionBurstSize 1, one simulator tick is one instruction. It also prints frames per
second of the host's time, taking the status lines as STATUS_SECONDS apart (default 30,
as run.sh was told)."""
import sys
def parse(path):
    c = {}; text = {}; last = ''
    lines = open(path, errors='replace').read().split('\n')[:-1]   # not a line still being written
    i = 0
    while i < len(lines):
        l = lines[i]
        if l.startswith('C '):
            f = l.split()
            if len(f) == 6:
                c[int(f[1])] = l
        elif l.startswith('frame ') and ', gametic ' in l:
            text[int(l.split()[1].rstrip(','))] = lines[i:i + 25]
            i += 24
        elif 'frames, gametic' in l or 'timed ' in l:
            last = l
        i += 1
    return c, text, last
rc, rt, rl = parse(sys.argv[1])
cc, ct, cl = parse(sys.argv[2])
same = [n for n in cc if rc.get(n) == cc[n]]
diff = sorted(n for n in cc if rc.get(n) != cc[n])
print('reference: %d frames, %d text frames; %s' % (len(rc), len(rt), rl.strip()))
print('CRAY-1:    %d frames, %d text frames; %s' % (len(cc), len(ct), cl.strip()))
if cc:
    print('frames %d to %d: %d identical, %d different%s' % (min(cc), max(cc), len(same), len(diff),
          '' if not diff else ' (first: frame %d)' % diff[0]))
tsame = [n for n in ct if rt.get(n) == ct[n]]
print('text frames: %d of %d identical %s' % (len(tsame), len(ct), sorted(ct)))
if len(sys.argv) > 3:
    s = []; every = float(sys.argv[4]) if len(sys.argv) > 4 else 30.0
    for l in open(sys.argv[3]):
        f = l.split()
        if len(f) > 11 and f[0] == 'STATUS':
            s.append((int(f[1]), int(f[6], 16), int(f[9], 16), int(f[10], 16), int(f[3], 16), len(s)))
    first = next((x for x in s if x[1] >= 1), None)
    if first and s[-1][1] > first[1]:
        t0, f0 = first[0], first[1]; t1, f1 = s[-1][0], s[-1][1]
        print('instructions: %d before the status line that first shows a frame; then %d frames in %d: %.2f million a frame'
              % (t0, f1 - f0, t1 - t0, (t1 - t0) / (f1 - f0) / 1e6))
        secs = (s[-1][5] - first[5]) * every
        print('host time: those %d frames took about %d s: %.2f frames a second, %.2f million instructions a second'
              % (f1 - f0, secs, (f1 - f0) / secs, (t1 - t0) / secs / 1e6))
    if s:
        print('last status: tick %d, frames %d, heap pointer word %#o, lowest stack word seen %#o, state %#x'
              % (s[-1][0], s[-1][1], s[-1][2], s[-1][3], s[-1][4]))
