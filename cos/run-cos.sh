#!/bin/bash
# run-cos.sh [DOOM ARGS...]: boot COS 1.17 on the simulated X-MP, log in, fetch DOOM and
# DOOMWAD from the front-end disk made by make-disk.sh, and run Doom on the station console.
# Runs in a Linux container with tmux, with this folder at /doom, a built cray-sim checkout at
# $CRAYSIM (default /cray-sim) and the disk images of an installed COS 1.17 system in $COSDISKS
# (made with cray-sim's COS 1.17 install). Works in its own copy of the machine (/root/cosrun).
# The station console (tmux window 4 of session "cray") is logged to /doom/work/cos-station.txt.
set -u
S=${CRAYSIM:-/cray-sim}
COSDISKS=${COSDISKS:?set COSDISKS to the folder of installed COS 1.17 disk images}
W=/root/cosrun
ARGS=${*:-"'-timedemo','demo1','-nowipe','-every','35','-frames','106'"}
STATION=4; IOP=1
screen() { tmux capture-pane -t "cray:$1.0" -pS - 2>/dev/null; }
wait_for() { local t=${3:-900}; while [ $t -gt 0 ]; do screen $1 | grep -q -- "$2" && return 0; sleep 2; t=$((t-2)); done; echo "TIMEOUT waiting for '$2' on $1"; return 1; }
settle() { local a b n=0; a=$(screen $1 | tail -n 3 | cksum); while [ $n -lt 5 ]; do sleep 1; b=$(screen $1 | tail -n 3 | cksum); [ "$a" = "$b" ] && return 0; a=$b; n=$((n+1)); done; }
type_at() {   # one key at a time, the simulated consoles drop bursts
    local text=$2 i; settle $1
    for ((i = 0; i < ${#text}; i++)); do tmux send-keys -t "cray:$1" -l -- "${text:$i:1}"; sleep 0.12; done
    sleep 1; tmux send-keys -t "cray:$1" Enter; sleep 3
}
step() { wait_for $1 "$2" || exit 1; type_at $1 "$3"; }

# Stop a previous run of this script (the container has no ps or pkill). The simulator goes
# first, with KILL because it ignores TERM, as it reopens console sessions that die; then
# tmux and the console clients.
killall_named() { local p c; for p in /proc/[0-9]*; do c=$(tr '\0' ' ' < $p/cmdline 2>/dev/null); case "$c" in $1) kill -9 ${p#/proc/} 2>/dev/null;; esac; done; }
killall_named 'cray_sim cos_117_tmux.cfg*'; sleep 2
tmux kill-server 2>/dev/null; killall_named 'telnet localhost 2000*'; sleep 1
rm -rf $W; mkdir -p $W/dump $W/tape $W/disk
cp $S/cos_117_tmux.cfg $S/run_tmux $S/boot_tape.tap $W/
cp /doom/work/cos-exp_disk.img $W/exp_disk.img
ln -s $S/target $W/target; ln -s $S/simulator $W/simulator
cp --sparse=always "$COSDISKS"/* $W/disk/
cd $W
tmux new-session -d -s cray -x 80 -y 24
tmux set-hook -g session-created 'run-shell "./run_tmux merge >/dev/null 2>&1; true"'
tmux set-hook -g window-linked 'run-shell "./run_tmux rename >/dev/null 2>&1; true"'
tmux send-keys -t cray 'PATH="$PATH:simulator/_bin/linux_release" cray_sim cos_117_tmux.cfg' Enter
date; echo "deadstart"
step $IOP "AUTODMP" "START COS_117 DEADSTART"
step $IOP "START COMPLETE" "STATION"
sleep 2
step $STATION "CRAY STATION" "LOGON"
step $STATION "COS 1.17" "STMSG"
step $STATION "TO CONTINUE" "REPLY,0,GO"
step $STATION "TO PROCEED" "REPLY,9,CONTINUE"
step $STATION "END OF DATA" "STMSG,INFO"
step $STATION "VALIDATED SUCCESSFULLY" "+"
wait_for $STATION "STARTUP COMPLETE" 1500 || exit 1
date; echo "log in"
step $STATION "STARTUP COMPLETE" "CLASS,ALL,ON"
step $STATION "CLASS" "LIMIT,5"
wait_for $STATION "LIMIT"; type_at $IOP "IAIOP LOG"
wait_for $IOP "LOGGED ON"; sleep 2
step $STATION "LOGON" "IACON"
step $STATION ">" "/LOGON"
step $STATION "ASSEMBLY DATE" "ACCOUNT,AC=CRAY."
wait_for $STATION "ACCOUNT"; sleep 4
tmux pipe-pane -t cray:$STATION "cat >> /doom/work/cos-station.txt"
date; echo "fetch"
type_at $STATION "FETCH,DN=DOOM,MF=AP,AC=ST,TEXT=BIN/DOOM."
wait_for $STATION "DATASET RECEIVED" 300
n=$(screen $STATION | grep -c "DATASET RECEIVED")
type_at $STATION "FETCH,DN=DOOMWAD,MF=AP,AC=ST,TEXT=BIN/DOOMWAD."
t=900; while [ "$(screen $STATION | grep -c "DATASET RECEIVED")" -le "$n" ] && [ $t -gt 0 ]; do sleep 3; t=$((t-3)); done
type_at $STATION "MEMORY,FL,USER."
date; echo "run: DOOM,$ARGS."
type_at $STATION "DOOM,$ARGS."
