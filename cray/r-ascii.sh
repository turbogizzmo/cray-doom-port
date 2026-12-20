# r-ascii.sh: run on the simulated Cray from the host: the first 210 tics of demo1 as 80x24 text,
# every 35th frame (one a second of game time), as the console terminal would show them.
cd /tmp/doom
DOOMWADDIR=/tmp/doom; HOME=/tmp/doom; export DOOMWADDIR HOME
./doom -timedemo demo1 -nowipe -ascii -noesc -every 35 -frames 211 2>/dev/null | grep -v wtf
