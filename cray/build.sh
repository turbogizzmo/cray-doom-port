# build.sh: runs ON the simulated Cray (UNICOS 10, Cray Standard C 6). Compiles Doom from
# /tmp/doom/src into /tmp/doom/doom. One log per file in /tmp/doom/log.
#   sh build.sh [file.c ...]     (no arguments: every file, then link)
cd /tmp/doom/src || exit 1
CRAYLIBS=/usr/gen/lib; export CRAYLIBS
mkdir -p ../log ../obj
# -h nofastmd: full 64-bit integer multiply and divide (the default uses 46 bits)
CF="-h nofastmd -DNORMALUNIX"
date
for f in ${*:-`ls *.c`}; do
  o=../obj/`basename $f .c`.o
  rm -f $o
  /usr/gen/bin/cc $CF -c -o $o $f > ../log/$f.log 2>&1
  if [ -s $o ]; then echo "OK   $f"; else echo "FAIL $f"; fi
done
date
if [ $# -eq 0 ]; then
  /usr/gen/bin/cc -L/usr/gen/lib -o ../doom ../obj/*.o -lm > ../log/link.log 2>&1
  ls -l ../doom
  cat ../log/link.log | head -40
fi
date
