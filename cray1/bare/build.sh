#!/bin/sh
# build.sh: cross-compile Doom for a bare CRAY-1 with Kevin Jordan's ACK (github.com/kej715/ack,
# cos target, with patches/ack applied). Run in a container where it is installed, with this
# folder at /doom:
#     sh /doom/cray1/bare/build.sh        -> /doom/work/c1doom/doom.abs and doom.map
# (OUT=dir for another output folder)
# It is tools/ack-build.sh with three differences: src/w_wad.c and src/i_video.c are
# compiled through c1wad.c and c1video.c, ACK's COS start-up (boot.o) and system library
# are replaced by c1start.s and c1lib.c, and cos/coslib.c is not needed.
B=/doom/cray1/bare
O=${OUT:-/doom/work/c1doom}
mkdir -p $O && cd $O || exit 1
rm -f *.o errors.txt doom.abs doom.map
one() {
  c=$1; b=$(basename $c .c)
  ack -mcos -c -O $ACKFLAGS -DNORMALUNIX -DC1BARE -I/doom/src -o $b.o $c > $b.err 2>&1 || echo "FAIL $b"
}
n=0
for c in /doom/src/*.c $B/c1wad.c $B/c1video.c $B/c1lib.c; do
  case $c in */src/w_wad.c|*/src/i_video.c) continue;; esac
  one $c &
  n=$((n+1)); [ $((n % ${JOBS:-4})) = 0 ] && wait
done
wait
cat *.err > errors.txt; rm -f *.err
ack -mcos -c -o c1start.o $B/c1start.s >> errors.txt 2>&1 || echo "FAIL c1start"
ack -mcos -c -o rtc.o /doom/cos/rtc.s >> errors.txt 2>&1 || echo "FAIL rtc"
# the exact integer divide comes from ACK's own libem once patches/ack is applied
# no -.c: ACK's boot.o and c-ansi.o are left out; c1start.o must come first
mv c1start.o 0start.o
ack -mcos -o doom 0start.o [a-z]*.o >> errors.txt 2>&1
ls -l doom.abs
# the load map (ack does not pass -m to ldr): the same link done by ldr itself
L=${ACKLIB:-/usr/local/share/ack/cos}
ldr -m doom.map -o /tmp/c1doom-map.abs 0start.o [a-z]*.o $L/libc.a $L/libem.a $L/libsys.a > /dev/null 2>&1
grep -v "warning\|strict\|has unresolved" errors.txt
