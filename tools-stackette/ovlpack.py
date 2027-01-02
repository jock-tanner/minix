#!/usr/bin/env python3
'''
Packs the functions of the assembly files into overlays (doc/overlays.md).

    ovlpack.py -A ACKDIR [-w SIZE] [-r file.s ...] file.s ... > groups

prints the arguments for ovlprep.py: g0 file.s=_f1,_f2 file2.s + g1 ... The
functions go to the overlays in the order of the files, an overlay is full at SIZE
bytes of code (the window has 16 KiB); the files with -r stay in the root.
'''
import argparse
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ovlprep


def sizes(ack, path, tmp):
    lines = open(path).read().split('\n')
    glob, loc = ovlprep.functions(lines)
    funcs = glob + sorted(loc)
    obj = os.path.join(tmp, os.path.basename(path) + '.o')
    env = dict(os.environ, ACKDIR=ack)
    # the static functions are not in the symbol table of the object, unless they
    # are defined: a copy of the file defines them, to find where they are
    src = os.path.join(tmp, os.path.basename(path))
    with open(src, 'w') as f:
        f.write('\n'.join(lines + ['.define %s' % n for n in sorted(loc)]) + '\n')
    subprocess.run([ack + '/bin/ack', '-mstackette', '-c.o', '-o', obj, src], check=True, env=env)
    out = subprocess.run([ack + '/bin/anm', obj], capture_output=True, text=True, env=env).stdout
    addr = {}
    for l in out.splitlines():
        p = l.split()
        if len(p) == 4 and p[1] == '0' and p[3] in funcs:
            addr[p[3]] = int(p[0], 16)
    total = int(subprocess.run([ack + '/bin/asize', obj], capture_output=True, text=True,
                               env=env).stdout.strip().split('\n')[-1].split('+')[0].split('=')[0])
    order = sorted(addr, key=addr.get)
    res = []
    for i, f in enumerate(order):
        end = addr[order[i + 1]] if i + 1 < len(order) else total
        res.append((f, end - addr[f]))
    return res, funcs


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    ap.add_argument('-A', '--ack', required=True)
    ap.add_argument('-w', '--window', type=int, default=0x3f00)
    ap.add_argument('-r', '--root', action='append', default=[])
    ap.add_argument('files', nargs='+')
    a = ap.parse_args()
    bins = [[]]
    used = 0
    with tempfile.TemporaryDirectory() as tmp:
        for p in a.files:
            if p in a.root:
                continue
            res, funcs = sizes(a.ack, p, tmp)
            for f, n in res:
                if n > a.window:
                    sys.exit('%s: %s is %d bytes, more than the window' % (p, f, n))
                if used + n > a.window:
                    bins.append([])
                    used = 0
                bins[-1].append((p, f, n))
                used += n
    args = []
    for k, b in enumerate(bins):
        args.append('g%d' % k)
        perfile = {}
        for p, f, n in b:
            perfile.setdefault(p, []).append(f)
        for p, fl in perfile.items():
            args.append('%s=%s' % (p, ','.join(fl)))
        if k + 1 < len(bins):
            args.append('+')
        print('overlay %d: %d bytes' % (k, sum(n for _, _, n in b)), file=sys.stderr)
    print(' '.join(args))


if __name__ == '__main__':
    main()
