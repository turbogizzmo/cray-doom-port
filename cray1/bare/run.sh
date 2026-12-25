#!/bin/sh
# run.sh DIR [STATUS_SECONDS]: run the image DIR/img.bin on the simulated CRAY-1 until
# Doom stops, in a Linux container with this folder at /doom and a built cray-sim
# checkout (https://github.com/andrastantos/cray-sim) at $CRAYSIM (default /cray-sim). Doom's text comes out of channel 3 into DIR/out.txt. cray1_run prints the
# status block (words 0o100-0o127 above the base address 0o10000) every STATUS_SECONDS
# (default 5) into DIR/status.log; word 1 of it stops being 1 when Doom has stopped,
# and then this script ends cray1_run, which would otherwise run for ever.
SIM=${SIM:-${CRAYSIM:-/cray-sim}/simulator/_bin/linux_release/cray1_run}
dir=$1; every=${2:-5}
cd "$dir" || exit 1
[ -f c1doom.cfg ] || cp /doom/cray1/bare/c1doom.cfg .
rm -f out.txt status.log
CRAY1_MODE=1 CRAY_CHANNEL_BASE=2 $SIM c1doom.cfg 0 $every 010100 > status.log 2>&1 &
pid=$!
start=$(date +%s)
while kill -0 $pid 2>/dev/null; do
  sleep 2
  s=$(tail -1 status.log | cut -d' ' -f4)
  case "$s" in ""|0000000000000001) ;; *) kill $pid; break;; esac
  [ -n "$MAXSECONDS" ] && [ $(( $(date +%s) - start )) -gt "$MAXSECONDS" ] && { echo "run.sh: time limit"; kill $pid; break; }
done
wait $pid 2>/dev/null
echo "run.sh: $(( $(date +%s) - start )) s; last status:"; tail -1 status.log | cut -c1-200
