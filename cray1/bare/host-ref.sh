#!/bin/sh
# host-ref.sh OUTDIR: the reference build on the Mac (or any PC) for the CRAY-1 run.
# It is tools/host.sh's "plain" build (clang, 32-bit int, the PC code paths) with
# src/i_video.c compiled through c1video.c, so that -cksum prints the same line per
# frame as the CRAY-1 build does.
set -e
D=$(cd "$(dirname "$0")/../.." && pwd); out=$1; mkdir -p "$out"
F="$EXTRA -O1 -g -w -std=gnu89 -Wno-implicit-int -Wno-int-conversion -DNORMALUNIX -DHOSTTEST -I$D/src"
objs=""
for c in "$D"/src/*.c "$D"/cray1/bare/c1video.c; do
  [ "$(basename "$c")" = i_video.c ] && continue
  o="$out/$(basename "$c" .c).o"
  cc $F -c "$c" -o "$o" 2>>"$out/errors.txt" || echo "FAIL $c"
  objs="$objs $o"
done
cc $EXTRA -o "$out/doom" $objs -lm
