#!/usr/bin/env python3
'''
Tells what a program is made of: the modules of the archives that the link
pulled in, their sizes, and who needed them.

    linkreport.py [-n N] [-w SYMBOL] [--fixed] prog.out|-  obj.o ... -- lib.a ...

The objects and the archives are the ones of the link, in the order of the
command line (mkproc.sh prints the report itself with LINKREPORT=1). The link
is done again here, the way the linker does: a module of an archive is taken if
it defines a symbol that is undefined up to then, and the archives are scanned
again until nothing more is taken. Then the text sizes are compared with the
output of the linker, to see whether the simulation is right.

Output: the archive modules, the largest first, with the text size, the module
that needed it first (the one that has the reference, and the symbol) and the
total per archive. With -w SYMBOL, the chain of modules that leads from the
objects of the program to the symbol (why is it there?).
'''
import argparse
import os
import subprocess
import sys
import tempfile

ACK = os.environ.get('ACKDIR') or os.environ.get('ACK')


def tool(name):
    return os.path.join(ACK, 'bin', name)


def symbols(path):
    '''The symbols of an object: (defined, undefined, text size).'''
    defs, undefs = set(), set()
    out = subprocess.run([tool('anm'), '-g', path], capture_output=True, text=True).stdout
    for line in out.splitlines():
        f = line.split()
        if len(f) != 4:
            continue
        if f[1] == 'U':
            undefs.add(f[3])
        elif f[2] == 'E':
            defs.add(f[3])
    size = subprocess.run([tool('asize'), path], capture_output=True, text=True).stdout
    try:
        text = int(size.split('=')[0].split('+')[0])
    except ValueError:
        text = 0
    return defs, undefs - defs, text


class Module:
    def __init__(self, name, path, lib):
        self.name = name
        self.lib = lib
        self.defs, self.undefs, self.text = symbols(path)
        self.by = None      # (module, symbol) that needed it first


def members(lib, tmp, index):
    '''The modules of an archive, extracted in a directory of their own.'''
    d = os.path.join(tmp, 'a%d' % index)
    os.mkdir(d)
    subprocess.run([tool('aal'), 'x', os.path.abspath(lib)], cwd=d, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    names = subprocess.run([tool('aal'), 't', os.path.abspath(lib)], capture_output=True,
                           text=True, check=True).stdout.split()
    return [Module(n, os.path.join(d, n), os.path.basename(lib)) for n in names
            if os.path.exists(os.path.join(d, n))]


def link(objs, libs):
    '''Simulates the link. Returns the list of the taken modules, in order.'''
    defined = {}
    undefined = {}      # symbol -> the module that wants it
    for m in objs:
        for s in m.defs:
            defined.setdefault(s, m)
    for m in objs:
        for s in m.undefs:
            if s not in defined:
                undefined.setdefault(s, m)
    taken = []
    changed = True
    while changed:
        changed = False
        for lib in libs:
            for m in lib:
                if m in taken:
                    continue
                want = sorted(s for s in m.defs if s in undefined and s not in defined)
                if not want:
                    continue
                m.by = (undefined[want[0]], want[0])
                taken.append(m)
                changed = True
                for s in m.defs:
                    defined.setdefault(s, m)
                    undefined.pop(s, None)
                for s in m.undefs:
                    if s not in defined:
                        undefined.setdefault(s, m)
    return taken, undefined


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('-n', type=int, default=25, help='how many modules to list')
    ap.add_argument('-w', metavar='SYMBOL', help='why is this symbol in the program?')
    ap.add_argument('--fixed', action='store_true', help='print only the bytes of code of the library modules (for ovlauto.py)')
    ap.add_argument('out', help='the output of the linker (its text size is compared), or - for none')
    ap.add_argument('files', nargs='+', help='objects, then -- and the archives')
    a = ap.parse_args()
    if not ACK:
        sys.exit('set ACKDIR (or ACK) to the staging directory of ACK')
    if '--' in a.files:
        i = a.files.index('--')
        objfiles, libfiles = a.files[:i], a.files[i + 1:]
    else:
        objfiles = [f for f in a.files if not f.endswith('.a')]
        libfiles = [f for f in a.files if f.endswith('.a')]
    with tempfile.TemporaryDirectory() as tmp:
        objs = [Module(os.path.basename(f), f, 'program') for f in objfiles]
        libs = [members(f, tmp, i) for i, f in enumerate(libfiles)]
        taken, undefined = link(objs, libs)
    if a.w:
        why(a.w, objs, taken)
        return
    if a.fixed:
        print(sum(m.text for m in taken))
        return
    own = sum(m.text for m in objs)
    total = own + sum(m.text for m in taken)
    print('%-22s %7s  %s' % ('module', 'text', 'needed by (symbol)'))
    for m in sorted(taken, key=lambda m: -m.text)[:a.n]:
        print('%-22s %7d  %s (%s)' % (m.lib.replace('.a', '') + '/' + m.name.replace('.o', ''),
                                      m.text, m.by[0].name.replace('.o', ''), m.by[1]))
    print()
    print('%-22s %7d' % ('program objects', own))
    for lib in sorted({m.lib for m in taken}):
        ms = [m for m in taken if m.lib == lib]
        print('%-22s %7d  %d modules' % (lib, sum(m.text for m in ms), len(ms)))
    print('%-22s %7d' % ('total (simulated)', total))
    try:
        if a.out == '-':
            raise OSError
        real = int(subprocess.run([tool('asize'), a.out], capture_output=True, text=True)
                   .stdout.split('=')[0].split('+')[0])
        print('%-22s %7d' % ('linker output', real))
    except (ValueError, OSError):
        pass
    if undefined:
        print('undefined:', ' '.join(sorted(undefined)))


def why(symbol, objs, taken):
    by = {}
    for m in taken:
        by[m.name] = m
    target = None
    for m in taken:
        if symbol in m.defs:
            target = m
    if target is None:
        for m in objs:
            if symbol in m.defs:
                print('%s is defined in the program: %s' % (symbol, m.name))
                return
        sys.exit('%s is not in the link' % symbol)
    chain = []
    m = target
    sym = symbol
    while m is not None and m.by is not None:
        chain.append('%s/%s (%s)' % (m.lib.replace('.a', ''), m.name.replace('.o', ''), sym))
        m, sym = m.by
    chain.append('%s (%s)' % (m.name if m else '?', sym))
    print('\n  needed by '.join(chain))


if __name__ == '__main__':
    main()
