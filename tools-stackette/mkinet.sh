#!/bin/sh
# Builds inet with overlays (ovlprep.py, doc in src/lib/stackette/README). The
# groups below are the overlays, the other files of inet are linked in the root.
# The objects of all the files are compiled before, in $W/inet and
# $W/inet_generic (the Makefile does it); this script compiles the files of the
# groups again, to assembly, for ovlprep.py.
#
#   ACK=.../staging OUT=libdir M=minix-tree W=workdir [AUTO=1 [ROOT=0xc000]] sh mkinet.sh
#
# AUTO=1: the groups are not the ones below but the result of ovlauto.py, that
# packs the functions of all the files by their calls; ROOT is the size of the
# root in bytes (a multiple of 4096, the window is the rest of 64 KiB).
#
# The result is $W/inetovl/inet.aout; /bin/inet, with /etc/inet.conf
# "eth0 ENC28J 0 { default; };" and the node /dev/ip: c 7 0.
set -e
: "${ACK:?}" "${OUT:?}" "${M:?}" "${W:?}"
export ACKDIR=$ACK
D=$W/inetovl
rm -rf "$D"; mkdir -p "$D/s" "$D/o"
CC="$ACK/bin/ack -mstackette -O -D_MINIX -D_POSIX_SOURCE -I$M/include -I$M/src/inet -I$M/src/inet/generic -I$M/src"
G0="tcp tcp_lib"
G1="tcp_recv tcp_send"
G2="udp ip_ioctl psip"
args=
skip=
n=0
if [ -n "$AUTO" ]; then
	ROOT=${ROOT:-0xc000}
	all=
	for f in "$W"/inet/*.o "$W"/inet_generic/*.o; do
		b=$(basename "$f" .o)
		src=$M/src/inet/generic/$b.c
		[ "$(dirname "$f")" = "$W/inet" ] && src=$M/src/inet/$b.c
		$CC -c.s -o "$D/s/$b.s" "$src" 2>/dev/null
		all="$all $f"
	done
	fixed=$(ACK=$ACK OUT=$OUT LIBSIZE=1 sh "$M/src/lib/stackette/mkproc.sh" "$D/x" $all -- --stack 0x2000 --heap 0x2000)
	# the estimate of the root is not exact (the alignment, what the linker
	# pulls in): when the root is too big the packing is done again with as
	# much more of the library as it was too big by
	try=0
	while :; do
		python3 "$M/tools-stackette/ovlauto.py" -A "$ACK" --root "$ROOT" --window $((0x10000 - ROOT - 0x100)) \
			--fixed "$fixed" "$D"/s/*.s >"$D/groups" 2>"$D/report"
		cat "$D/report"
		args=$(cat "$D/groups")
		n=$(( $(echo "$args" | grep -o ' + ' | wc -l) + 1 ))
		skip=
		for f in $args; do
			case $f in *.s=*) b=$(basename "${f%%=*}" .s); skip="$skip $b";; esac
		done
		rm -rf "$D/p" "$D/o"; mkdir -p "$D/o"
		python3 "$M/tools-stackette/ovlprep.py" -o "$D/p" -t "$D/p/ovl_thunks.s" $args
		for f in "$D"/p/*.s; do
			$ACK/bin/ack -mstackette -c.o -o "$D/o/$(basename "$f" .s).o" "$f"
		done
		roots=
		for f in "$W"/inet/*.o "$W"/inet_generic/*.o; do
			b=$(basename "$f" .o)
			case " $skip " in *" $b "*) continue;; esac
			roots="$roots $f"
		done
		groups=
		for f in "$D"/o/*.o; do
			case $f in *ovl_thunks.o) ;; *) groups="$groups $f";; esac
		done
		if out=$(ACK=$ACK OUT=$OUT OVL=$n OVLROOT=$ROOT sh "$M/src/lib/stackette/mkproc.sh" "$D/inet.aout" \
			$roots "$D/o/ovl_thunks.o" $groups -- --stack 0x2000 --heap 0x2000 2>&1); then
			echo "$out"; exit 0
		fi
		over=$(echo "$out" | sed -n 's/^the root has 0x\([0-9a-f]*\) bytes of code, the limit is 0x\([0-9a-f]*\)$/\1 \2/p')
		try=$((try + 1))
		if [ -z "$over" ] || [ $try -ge 4 ]; then echo "$out"; exit 1; fi
		set -- $over
		fixed=$((fixed + 0x$1 - 0x$2 + 64))
		echo "the root is too big by $((0x$1 - 0x$2)) bytes: again with --fixed $fixed"
	done
else
for g in G0 G1 G2; do
	eval list=\$$g
	args="$args ${args:+ + }g$n"
	for f in $list; do
		$CC -c.s -o "$D/s/$f.s" "$M/src/inet/generic/$f.c" 2>/dev/null
		args="$args $D/s/$f.s"; skip="$skip $f"
	done
	n=$((n + 1))
done
fi
python3 "$M/tools-stackette/ovlprep.py" -o "$D/p" -t "$D/p/ovl_thunks.s" $args
for f in "$D"/p/*.s; do
	$ACK/bin/ack -mstackette -c.o -o "$D/o/$(basename "$f" .s).o" "$f"
done
roots=
for f in "$W"/inet/*.o "$W"/inet_generic/*.o; do
	b=$(basename "$f" .o)
	case " $skip " in *" $b "*) continue;; esac
	roots="$roots $f"
done
groups=
for f in "$D"/o/*.o; do
	case $f in *ovl_thunks.o) ;; *) groups="$groups $f";; esac
done
ACK=$ACK OUT=$OUT OVL=$n OVLROOT=${ROOT:-0xc000} sh "$M/src/lib/stackette/mkproc.sh" "$D/inet.aout" \
	$roots "$D/o/ovl_thunks.o" $groups -- --stack 0x2000 --heap 0x2000
