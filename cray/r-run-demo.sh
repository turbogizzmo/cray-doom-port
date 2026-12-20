# r-run-demo.sh: run on the simulated Cray from the host; starts run-demo.sh in the
# background (it takes about 45 minutes on the simulated SV1) and returns.
cd /tmp/doom
nohup sh run-demo.sh > full.log 2>&1 &
sleep 2; cat full.log
