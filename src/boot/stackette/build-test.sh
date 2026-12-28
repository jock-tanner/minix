#!/bin/sh
# Builds the stand-in for the kernel (teststub.c with the kernel's own start
# code and boot.c) for test_loader.py: W/stub.bin, a flash image.
#   ACK=.../staging W=/tmp/loader sh build-test.sh
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
: "${ACK:?}"
W=${W:-/tmp/loader}
TOOLS=$HERE/../../../tools-stackette
KERNEL=$HERE/../../kernel/stackette
PLAT=$ACK/share/ack/stackette
export ACKDIR=$ACK
mkdir -p "$W/stub"
cd "$W/stub"
$ACK/bin/ack -mstackette -O -w -c.o -o boot.o $KERNEL/boot.c
$ACK/bin/ack -mstackette -O -w -c.o -o uart.o $HERE/uart.c
$ACK/bin/ack -mstackette -O -w -c.o -o stub.o $HERE/teststub.c
$ACK/bin/ack -mstackette -c.o -o kboot.o $KERNEL/kboot.s
$ACK/lib/ack/em_led -a0:2 -a1:2 -a2:2 -a3:2 -b1:0x1000 -o stub.out \
	kboot.o boot.o stub.o uart.o "$PLAT/libem.a" "$PLAT/libend.a"
python3 $TOOLS/mkflash.py -k stub.out -o ../stub.bin --stack 0x2000
