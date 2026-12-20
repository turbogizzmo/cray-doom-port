#!/bin/sh
# build-test.sh TEST.c [expect-file] : compile a C test with ACK for the X-MP (in the Docker image
# $ACKIMAGE, default ack-cos, with ACK's cos target installed), translate the X-MP code and all of
# ACK's libem to CRAY-2 CAL (xmp2c2.py), assemble it with cray2sim's cal2, and run it bare-metal on
# cray2sim. Needs $ACK (an ACK source tree, for libem) and $CRAY2SIM (a built cray2sim checkout,
# https://github.com/inversemarcus/cray2sim). Work files go to $WORK (default ~/.cache/cray2-test;
# Docker for Mac only mounts folders under $HOME).
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
ACK=${ACK:?set ACK to an ACK source tree}
CRAY2SIM=${CRAY2SIM:?set CRAY2SIM to a built cray2sim checkout}; export CRAY2SIM
W=${WORK:-$HOME/.cache/cray2-test}
mkdir -p "$W"
src=$1; name=$(basename "$src" .c)
cp "$src" "$W/$name.c"
docker run --rm --platform linux/amd64 -v "$W":/w "${ACKIMAGE:-ack-cos}" sh -c "cd /w && ack -mcos -O -c.s $name.c"
python3 -I "$here/tools/xmp2c2.py" "$W/$name.cal" "$here/tools/c2start.cal" "$W/$name.s" "$ACK"/mach/crayxmp/libem/*.s
(cd "$CRAY2SIM" && python3 -I -c "import sys; sys.path.insert(0, '.'); from cray2 import cal2; print(cal2.assemble_file(sys.argv[1], sys.argv[2]), 'words')" "$W/$name.cal" "$W/$name.bin")
[ -n "$2" ] && python3 -I "$here/tools/run_test.py" "$W/$name.bin" "$2"
