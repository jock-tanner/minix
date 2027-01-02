#!/bin/sh
# Builds the Minix C library with the Stackette ACK: libc.a, libsys.a, libm.a and crtso.o.
#
#   ACK=/path/to/ack/.obj/staging  OUT=/path/to/output  sh build.sh
#
# ACK is the staging directory of an ACK build that has the stackette platform
# (bin/ack, share/ack/stackette, lib/ack). The objects and the three archives
# go to $OUT (default: ./out next to this script's lib directory).
# Minix's own Makefiles need the Minix cc; this script compiles every file
# separately, the way the Makefiles do (-O -D_MINIX -D_POSIX_SOURCE).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
LIB=$(cd "$HERE/.." && pwd)
INC=$(cd "$LIB/../../include" && pwd)
: "${ACK:?set ACK to the staging directory of the ACK build}"
OUT=${OUT:-$LIB/out}
OPT=${OPT:--O}
SPC=${SPC:--Vk -D_ADDRSPACE}	# the locals are in the stack space (ADDRSPACE.md)
PLAT=$ACK/share/ack/stackette
export ACKDIR=$ACK
CC="$ACK/bin/ack -mstackette $OPT $SPC -D_MINIX -D_POSIX_SOURCE -I$INC -I$LIB/.."
mkdir -p "$OUT"
fail=0
cc_dir() {	# dir: every .c file of $LIB/dir
	d=$1; mkdir -p "$OUT/$d"
	for f in "$LIB/$d"/*.c; do
		b=$(basename "$f" .c)
		x=
		if ! (cd "$OUT/$d" && $CC $x -I"$LIB/$d" -c.o "$f" >/dev/null 2>"$b.err"); then
			echo "FAILED: $d/$b.c (see $OUT/$d/$b.err)"; fail=1
		else rm -f "$OUT/$d/$b.err"; fi
	done
}
as_dir() {	# dir: every .s file of $LIB/dir
	d=$1; mkdir -p "$OUT/$d"
	for f in "$LIB/$d"/*.s; do
		b=$(basename "$f" .s)
		(cd "$OUT/$d" && $ACK/bin/ack -mstackette -c.o "$f" >/dev/null 2>"$b.err") || { echo "FAILED: $d/$b.s"; fail=1; }
		rm -f "$OUT/$d/$b.err"
	done
}
for d in ansi posix other stdio syslib math fphook stackette stackette/twins; do cc_dir $d; done
# the network library; hton.c is replaced by stackette/hton.c (the byte order
# of the machine is known there)
mkdir -p "$OUT/ip"
for f in "$LIB"/ip/*.c; do
	b=$(basename "$f" .c)
	[ $b = hton ] && continue
	if ! (cd "$OUT/ip" && $CC -DNDEBUG -I"$LIB/ip" -c.o "$f" >/dev/null 2>"$b.err"); then
		# not ported to the stack space yet (no network in the system)
		echo "SKIPPED: ip/$b.c (see $OUT/ip/$b.err)"
	else rm -f "$OUT/ip/$b.err"; fi
done
as_dir syscall
as_dir stackette

# doprnt.c twice: libc.a has the one without floating point conversions (the
# code of the conversions is 20 KiB, and it is pulled in by every printf), and
# fpio/doprnt.o is the whole one. mkproc.sh links it in a program that has
# floating point code (libfp.a modules in it).
mkdir -p "$OUT/fpio"
(cd "$OUT/fpio" && $CC -I"$LIB/stdio" -c.o "$LIB/stdio/doprnt.c" >/dev/null 2>doprnt.err) || { echo "FAILED: stdio/doprnt.c"; fail=1; }
(cd "$OUT/stdio" && $CC -DNOFLOAT -I"$LIB/stdio" -c.o "$LIB/stdio/doprnt.c" >/dev/null 2>doprnt.err) || { echo "FAILED: stdio/doprnt.c (NOFLOAT)"; fail=1; }
rm -f "$OUT/fpio/doprnt.err" "$OUT/stdio/doprnt.err"

# libc: everything but the dummy float routines (fltpr, strtod of fphook), the
# kernel-side libraries and the startup code; frexp and modf are frexp.e and modf.e
rm -f "$OUT"/libc.a "$OUT"/libsys.a "$OUT"/libm.a
mkdir -p "$OUT/ackc"
for b in frexp modf; do
	(cd "$OUT/ackc" && $ACK/bin/ack -mstackette -c.o -o $b.o "$HERE/$b.e") || { echo "FAILED: $b.e"; fail=1; }
done
$ACK/bin/aal rc "$OUT/libc.a" "$OUT"/ansi/*.o "$OUT"/posix/*.o "$OUT"/other/*.o \
	"$OUT"/stdio/*.o "$OUT"/syscall/*.o "$OUT"/fphook/fphook.o \
	"$OUT"/stackette/sendrec.o "$OUT"/stackette/spc.o "$OUT"/stackette/spnum.o "$OUT"/stackette/spstdio.o "$OUT"/stackette/spmath.o "$OUT"/stackette/initenv.o "$OUT"/stackette/copyargv.o "$OUT"/stackette/twins/*.o "$OUT"/stackette/brksize.o "$OUT"/stackette/winmap.o "$OUT"/stackette/hm.o \
	"$OUT"/stackette/hton.o "$OUT"/ip/*.o "$OUT"/stackette/setjmp.o "$OUT"/stackette/setjmps.o "$OUT"/stackette/sigreturn.o \
	"$OUT"/ackc/frexp.o "$OUT"/ackc/modf.o
$ACK/bin/aal rc "$OUT/libsys.a" "$OUT"/syslib/*.o "$OUT"/stackette/int64.o
$ACK/bin/aal rc "$OUT/libm.a" "$OUT"/math/*.o
cp "$OUT/stackette/crtso.o" "$OUT/crtso.o"
$ACK/bin/ack -mstackette -c.o -o "$OUT/initenv0.o" "$HERE/initenv0.s"
[ $fail = 0 ] && echo "built: $OUT/libc.a libsys.a libm.a crtso.o"
exit $fail
