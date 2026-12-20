#!/bin/sh
# host.sh plain|crayemu OUTDIR: build Doom from ../src on the Mac for testing.
set -e
D=$(cd "$(dirname "$0")/.." && pwd); mode=$1; out=$2; mkdir -p "$out"
F="$EXTRA -O1 -g -w -std=gnu89 -Wno-implicit-int -Wno-int-conversion -DNORMALUNIX -DHOSTTEST"
[ "$mode" = crayemu ] && F="$F -funsigned-char -include $D/tools/crayemu.h"
objs=""
for c in "$D"/src/*.c; do
  o="$out/$(basename "$c" .c).o"
  f="$F"; [ "$(basename "$c")" = i_main.c ] && f=$(echo "$F" | sed 's/-include [^ ]*//')
  # files that use open/read/close get the POSIX headers before int is redefined
  # (the others must not: p_spec.h has enum members called open and close)
  if [ "$mode" = crayemu ]; then
    pre=$(sed -n 's/^#include *<\([^>]*\)>.*/-include \1/p' "$c" | grep -v values.h | tr '\n' ' ')
    f="$pre $f"
  fi
  cc $f -c "$c" -o "$o" 2>>"$out/errors.txt" || echo "FAIL $c"
  objs="$objs $o"
done
cc $EXTRA -o "$out/doom" $objs -lm
