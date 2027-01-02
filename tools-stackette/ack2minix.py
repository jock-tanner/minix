#!/usr/bin/env python3
'''
Turns an ACK output file linked as a separate I&D program (em_led -b1:0: the
text at 0 in the code space, the rom, the data and the bss from 0 in the data
space) into a Minix a.out executable (include/a.out.h, the short form).

The file is the 32 byte header, the text, then the data space image (the rom
followed by the initialized data). The bss is not stored: a_bss counts it.
a_total is the memory of the data segment, with the bss, the heap (--heap, for
brk, and a click of the safety margin of MM) and the stack, rounded
up to a page, and the stack is at its end; chmem changes it.

    python ack2minix.py prog.out -o prog [--stack BYTES] [--heap BYTES] [--stkspace BYTES]

With --stkspace the program has a stack space of its own (A_SEPSTK, the bytes in
a_syms, at the top of the 64K of the parameter stack space) and a_total has no
stack. The static objects of that space (`__stack`, .stk and .stkbss, the
sections 5 and 6) are at its bottom, linked with -b5:0x10000-stkspace (mkproc.sh
does it): the initialised ones follow the data image in the file (a_version
holds their size), exec reads them there, the rest is zero.
'''
import argparse
import struct
import sys

O_MAGIC = 0x0202
HEAD = '<HHHHHHII'
SECT = '<IIIII'
TEXT, ROM, DATA, BSS = range(4)
STK, STKBSS = 5, 6
NSTD = 7	# the sections of ncg: text, rom, data, bss, end, stk, stkbss, then the overlays
STK_FREE = 0x400	# the least that is left of the stack space for the stack

# overlays (ovlprep.py): the root is some pages (12 by default, 0xc000 bytes), then
# the sections .ovl0, .ovl1, ... from the window, that is at the end of the root
# and has the rest of the 64 KiB, one after the other in the image. The root is
# the address they are linked at (mkproc.sh OVLROOT); the header has it in pages
# (a_ovlroot), or 0 when it is 12.
OVL_ROOT = 0xc000
DPG_BASE = 2

A_STACKETTE = 0x20
A_EXEC = 0x10
A_SEP = 0x20
A_SEPSTK = 0x80
PAGE = 4096


def read_out(d):
    magic, _, _, nsect = struct.unpack_from('<HHHH', d)
    if magic != O_MAGIC or nsect < 4:
        sys.exit('not an ACK output file with four sections')
    off = struct.calcsize(HEAD)
    sects = [struct.unpack_from(SECT, d, off + 20 * i) for i in range(nsect)]
    while len(sects) < NSTD:
        sects.append((0, 0, 0, 0, 0))
    return sects


def contents(sect, d):
    base, size, foff, flen, _ = sect
    return base, d[foff:foff + flen] + bytes(size - flen)


def build(d, stack, heap=0, stkspace=0):
    sects = read_out(d)
    tbase, text = contents(sects[TEXT], d)
    rbase, rom = contents(sects[ROM], d)
    dbase, data = contents(sects[DATA], d)
    bbase, bsize = sects[BSS][0], sects[BSS][1]
    dpgs = [x for x in sects[NSTD:] if x[0] == DPG_BASE]
    rom0 = PAGE if dpgs else 0
    if tbase != 0 or rbase != rom0:
        sys.exit(f'link with -b1:{rom0:#x}: the text must start at 0, the rom at {rom0:#x}')
    if dbase != rom0 + len(rom):
        sys.exit(f'the data starts at {dbase:#x}, the rom ends at {rom0 + len(rom):#x}')
    if bbase != dbase + len(data):
        sys.exit('the bss does not follow the data')
    image = rom + data
    tail = b''
    stkimage = b''
    nstk = sects[STK][1] + sects[STKBSS][1]
    if nstk:
        if not stkspace:
            sys.exit('the program has static __stack objects: link it with --stkspace')
        top = (stkspace + PAGE - 1) // PAGE * PAGE
        base = 0x10000 - top
        _, stkimage = contents(sects[STK], d)
        if sects[STK][0] != base % 0x10000 and sects[STK][1]:
            sys.exit(f'link with -b{STK}:{base:#x}: the .stk starts at {sects[STK][0]:#x}')
        if sects[STKBSS][1] and sects[STKBSS][0] != base + len(stkimage):
            sys.exit('the .stkbss does not follow the .stk')
        if top - nstk < STK_FREE:
            sys.exit(f'the static objects of the stack space take {nstk:#x} of {top:#x} bytes: too little is left for the stack')
        if len(stkimage) > 0xfffe:
            sys.exit('the .stk is too big')
    if dpgs:
        # the first page of the data space is the window of the data pages (it is
        # zero), the initial contents of the pages follow the image in the file:
        # the program copies them to its pool at the start
        for k, x in enumerate(dpgs):
            _, dpg = contents(x, d)
            if DPG_BASE + len(dpg) > PAGE:
                sys.exit(f'the data page {k} has {len(dpg):#x} bytes, the limit is {PAGE - DPG_BASE:#x}')
            tail += bytes(DPG_BASE) + dpg + bytes(PAGE - DPG_BASE - len(dpg))
        image = bytes(PAGE) + image
    if len(text) & 1:
        text += b'\0'
    ovls = [x for x in sects[NSTD:] if x[0] != DPG_BASE]
    ovlroot = 0
    if ovls:
        # the overlays are linked at the address of the window, that is the size
        # of the root; it is a number of pages, and what is not the root is the window
        root = ovls[0][0]
        if root % PAGE or not PAGE <= root <= 0x10000 - PAGE:
            sys.exit(f'the overlays start at {root:#x}: it must be a multiple of {PAGE:#x} from {PAGE:#x} to {0x10000 - PAGE:#x}')
        win = 0x10000 - root
        if len(ovls) < 2:
            sys.exit('overlays: at least two')
        if len(text) > root:
            sys.exit(f'the root has {len(text):#x} bytes of code, the limit is {root:#x}')
        text += bytes(root - len(text))
        for k, sect in enumerate(ovls):
            obase, ovl = contents(sect, d)
            if obase != root:
                sys.exit(f'link with -b{NSTD + k}:{root:#x}: the overlay {k} starts at {obase:#x}')
            if len(ovl) > win:
                sys.exit(f'the overlay {k} has {len(ovl):#x} bytes, the limit is {win:#x}')
            text += ovl + bytes(win - len(ovl))
        if root != OVL_ROOT:
            ovlroot = root // PAGE
    elif len(text) > 0x10000:
        sys.exit(f'the code has {len(text):#x} bytes, the limit is 0x10000: use overlays')
    bss = bsize
    if stkspace:
        stkspace = (stkspace + PAGE - 1) // PAGE * PAGE
        if stkspace > 0x10000:
            sys.exit(f'the stack space has {stkspace:#x} bytes, the limit is 0x10000')
        stack = 0
    total = len(image) + bss + heap + stack
    total = (total + PAGE - 1) // PAGE * PAGE
    if total > 0x10000:
        sys.exit(f'the data segment needs {total:#x} bytes, the limit is 0x10000')
    hdr = struct.pack(
        '<BBBBBBHllllll',
        0x01, 0x03, A_EXEC | A_SEP | (A_SEPSTK if stkspace else 0), A_STACKETTE, 32, ovlroot, len(stkimage),
        len(text), len(image), bss, 0, total, stkspace,
    )
    assert len(hdr) == 32, len(hdr)
    return hdr + text + image + stkimage + tail, len(text), len(image), bss, total


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('infile')
    ap.add_argument('-o', '--output', required=True)
    ap.add_argument('--stack', type=lambda x: int(x, 0), default=0x2000)
    ap.add_argument('--heap', type=lambda x: int(x, 0), default=0)
    ap.add_argument('--stkspace', type=lambda x: int(x, 0), default=0)
    a = ap.parse_args()
    out, t, d, b, total = build(open(a.infile, 'rb').read(), a.stack, a.heap, a.stkspace)
    open(a.output, 'wb').write(out)
    print(f'text {t}, data {d}, bss {b}, total {total}', file=sys.stderr)


if __name__ == '__main__':
    main()
