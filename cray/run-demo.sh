# run-demo.sh: runs ON the simulated Cray (UNICOS), after build.sh. Plays the whole of demo1
# as a timedemo (every frame drawn, as fast as the machine can), with no screen melt so that
# frame N is game tic N. Every 25th frame is written to ppm/fNNNNN.ppm.
#   full.out   Doom's messages; the last line is "timed N gametics in M realtics"
#   full.trace one line per tic (player position, angle, random index, sum over all things)
#              when g_game.c was compiled with -DDOOMTRACE
cd /tmp/doom
DOOMWADDIR=/tmp/doom; HOME=/tmp/doom; export DOOMWADDIR HOME
rm -rf ppm-f; mkdir ppm-f
date
./doom -timedemo demo1 -nowipe -ppm ppm-f -every 25 > full.out 2> full.trace
date
echo "== done"
