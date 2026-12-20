#!/bin/sh
# ack-build.sh: cross-compile Doom for COS on the X-MP with Kevin Jordan's ACK
# (github.com/kej715/ack, cos target, with patches/ack applied). Run in a container where it is
# installed, with this folder at /doom: sh /doom/tools/ack-build.sh  -> /doom/work/ack/doom.abs
cd /doom/work/ack || exit 1
rm -f *.o errors.txt
for c in /doom/src/*.c /doom/cos/coslib.c; do
  b=$(basename $c .c)
  ack -mcos -c -O $ACKFLAGS -DNORMALUNIX -I/doom/src -o $b.o $c >> errors.txt 2>&1 || echo "FAIL $b"
done
ack -mcos -c -o rtc.o /doom/cos/rtc.s >> errors.txt 2>&1 || echo "FAIL rtc"
ack -mcos -.c -o doom *.o >> errors.txt 2>&1 && ls -l doom.abs
grep -v "warning\|strict\|has unresolved" errors.txt
