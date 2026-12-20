#!/bin/sh
# make-disk.sh OUT.img: the X-MP's front-end (expander) disk for the Doom test: the stock COS 1.17
# files needed to deadstart an installed system, plus BIN/DOOM (the ACK build, work/ack/doom.abs)
# and BIN/DOOMWAD (doom1.wad as a binary COS dataset).
# Run in a Linux container with this folder at /doom and a built cray-sim checkout
# (https://github.com/andrastantos/cray-sim) at $CRAYSIM (default /cray-sim).
# The WAD is read from /doom/vendor/shareware/doom1.wad (see README: it is not in this repository).
set -e
OUT=${1:?usage: make-disk.sh OUT.img}
SIM=${CRAYSIM:-/cray-sim}
B=$SIM/simulator/_bin/linux_release
OBJ=/doom/work/cos-obj; mkdir -p $OBJ
cd $SIM/target/cos_117
$B/ds_edit c -a disk_content/bin/audit.bin -o $OBJ/audit.ds
$B/ds_edit c -a /doom/vendor/shareware/doom1.wad -o $OBJ/doomwad.ds
$B/exp_disk_create \
-l IOS \
-fixed 0 diskboot.bin \
-fixed 1 dmp.bin \
-d STATION \
-f IOPKERNEL iop_kern.bin \
-f COS_117 disk_content/station/cos_117_2_hdr.bin \
-f COS_117_1 disk_content/station/cos_117_1_hdr.bin \
-f COS_117_2 disk_content/station/cos_117_2_hdr.bin \
-f DEADSTART disk_content/station/deadstart.param \
-f RESTART disk_content/station/restart.param \
-d MARK \
-f \$ACCOUNT disk_content/mark/account.ds \
-f \$BULLETIN disk_content/mark/bulletin.ds \
-f \$VALIDATION disk_content/mark/validation.ds \
-d BIN \
-f AUDIT $OBJ/audit.ds \
-f DOOM /doom/work/ack/doom.abs \
-f DOOMWAD $OBJ/doomwad.ds \
-o "$OUT"
ls -l "$OUT" $OBJ/doomwad.ds
