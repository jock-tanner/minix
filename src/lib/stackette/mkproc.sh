#!/bin/sh
# Links a Minix process (separate I&D: the code at 0 in the code space, the rom,
# data and bss from 0 in the data space) and writes the a.out executable.
#
#   ACK=.../staging OUT=/tmp/minixlib [OVL=n] [LINKREPORT=1] sh mkproc.sh prog.aout obj.o... [-- --stack N]
#
# LINKREPORT=1 prints what the program is made of (tools-stackette/linkreport.py,
# the largest modules and who needed them; LINKREPORT=N lists N of them).
#
# OVL=n: the program has n overlays (tools-stackette/ovlprep.py): their sections
# are .ovl0 .. .ovl(n-1), sections 7 and up (4 is .end, 5 and 6 are .stk and
# .stkbss, the static objects of the stack space), all at the window, at the end
# of the root: OVLROOT=0xc000 (the default, 48 KiB), or other multiple of 4096.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
: "${ACK:?}"
OUT=${OUT:-$HERE/out}
TOOLS=$(cd "$HERE/../../../tools-stackette" && pwd)
PLAT=$ACK/share/ack/stackette
target=$1; shift
objs=
extra=
while [ $# -gt 0 ]; do
	if [ "$1" = -- ]; then shift; extra="$*"; break; fi
	objs="$objs $1"; shift
done
tmp=$target.out
ovlopt=
i=0
while [ $i -lt "${OVL:-0}" ]; do
	ovlopt="$ovlopt -a$((7 + i)):2 -b$((7 + i)):${OVLROOT:-0xc000}"; i=$((i + 1))
done
# the static objects of the stack space are at the bottom of it
set -- $extra
while [ $# -gt 0 ]; do
	if [ "$1" = --stkspace ]; then
		stksp=$(( ($2 + 4095) / 4096 * 4096 ))
		ovlopt="$ovlopt -a5:2 -a6:2 -b5:$((65536 - stksp))"
	fi
	shift
done
export ACKDIR=$ACK
# only a process with a stack space of its own needs its environment copied
case " $extra " in
*" --stkspace "*) ;;
*) objs="$OUT/initenv0.o $objs";;
esac
# USERPROG=1: a program of the users, not a server. libsys.a holds the kernel's
# printf (kprintf.c, it writes at once with putk), so for such a program libc.a
# goes first: its printf and putchar then share the stdio buffer.
if [ -n "$USERPROG" ]; then
	syslibs="$OUT/libc.a $OUT/libsys.a $OUT/libc.a"
else
	syslibs="$OUT/libsys.a $OUT/libc.a"
fi
libfp=$PLAT/libfp.a
# LIBSIZE=1: only print the bytes of code of the library modules of the link (the
# objects are all the code of the program, not the overlays): the --fixed of
# tools-stackette/ovlauto.py
if [ -n "$LIBSIZE" ]; then
	python3 "$TOOLS/linkreport.py" --fixed - $OUT/crtso.o $objs -- $syslibs "$OUT/libm.a" "$libfp" "$PLAT/libem.a" "$PLAT/libend.a"
	exit 0
fi
link() {
	$ACK/lib/ack/em_led -a0:2 -a1:2 -a2:2 -a3:2 $ovlopt -b1:0 -o "$tmp" "$OUT/crtso.o" $objs \
		$syslibs "$OUT/libm.a" "$libfp" "$PLAT/libem.a" "$PLAT/libend.a"
}
# libc.a has a printf without the conversions of floating point numbers; a
# program that has floating point code gets the whole one (fpio/doprnt.o, as an
# object, since the linker does not go back to an archive): its link is done
# again with it (the code of libfp.a, fpi_core, tells)
link
if [ -f "$OUT/fpio/doprnt.o" ] && "$ACK/bin/anm" -g "$tmp" | grep -q ' _fpi_a$'; then
	objs="$objs $OUT/fpio/doprnt.o"
	link
fi
if [ -n "$LINKREPORT" ]; then
	n=$LINKREPORT; [ "$n" = 1 ] && n=25
	python3 "$TOOLS/linkreport.py" -n "$n" "$tmp" $OUT/crtso.o $objs -- $syslibs "$OUT/libm.a" "$libfp" "$PLAT/libem.a" "$PLAT/libend.a" >&2 || true
fi
python3 "$TOOLS/ack2minix.py" "$tmp" -o "$target" $extra
