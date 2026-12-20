cd /tmp/doom/src
CRAYLIBS=/usr/gen/lib; export CRAYLIBS
/usr/gen/bin/cc -h nofastmd -I/tmp/doom/src -L/usr/gen/lib -o /tmp/doom/probe /tmp/doom/probe.c && /tmp/doom/probe
