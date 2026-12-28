#!/bin/sh
# Builds the loader and its flash image:
#   ACK=.../staging W=/tmp/loader sh build.sh
# W/loader.bin is the image: the window of the flash from offset 0 (the text,
# the rom and the data, see mkflash.py).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
: "${ACK:?}"
W=${W:-/tmp/loader}
TOOLS=$HERE/../../../tools-stackette
PLAT=$ACK/share/ack/stackette
export ACKDIR=$ACK
mkdir -p "$W"
cd "$W"
objs=
for f in boot uart ram xmodem flash main; do
	$ACK/bin/ack -mstackette -O -w -c.o -o $f.o $HERE/$f.c
	objs="$objs $f.o"
done
$ACK/bin/ack -mstackette -c.o -o start.o $HERE/start.s
$ACK/lib/ack/em_led -a0:2 -a1:2 -a2:2 -a3:2 -b1:0x1000 -o loader.out \
	start.o $objs "$PLAT/libem.a" "$PLAT/libend.a"
python3 $TOOLS/mkflash.py -k loader.out -o loader.bin --stack 0x1000
