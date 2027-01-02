#!/usr/bin/env python3
'''
Lists the functions that the headers of include/ declare and that no library
has: the declarations with _PROTOTYPE( type name, (args) ) and with name _ARGS((args)), without the ones
that are macros in the headers too.

    hdraudit.py [--lib a.a ...] [--skip header ...] [include-dir]

The libraries are the ones of the link (default: OUT from the environment, libc.a,
libsys.a, libm.a, and the libem.a and libfp.a of ACK). ACKDIR is the staging
directory of ACK.
'''
import argparse
import os
import re
import subprocess
import sys
import tempfile

PROTO = re.compile(r'_PROTOTYPE\s*\(\s*[^,()]*?([A-Za-z_]\w*)\s*,\s*\(', re.S)
ARGS = re.compile(r'\b([A-Za-z_]\w*)\s*_ARGS\s*\(\(')
COMMENT = re.compile(r'/\*.*?\*/', re.S)
DEFINE = re.compile(r'^\s*#\s*define\s+(\w+)', re.M)
# headers of the kernel and of the programs that the libraries do not have
# declared by the headers of Minix 2 and not in its libraries either (or only in
# an i386 or a VMD form): listed apart, they are not a gap of the port
KNOWN = {
    'gethostent': 'renamed _gethostent in the library, for its own use',
    'sethostent': 'renamed _sethostent in the library, for its own use',
    'endhostent': 'renamed _endhostent in the library, for its own use',
    'p_query': 'res_debug.c is not in Minix 2',
    'getprocessor': 'i386',
    'prints': 'i386',
    'sys_adjmap': 'i386',
    'sys_execmap': 'i386',
    '__setjmp': 'only with _SETJMP_SYMBOL 1',
    'sigjmp': 'only with _SETJMP_SYMBOL 1',
    'sigreturn': 'the system call, sigreturn.s does the return of a handler',
    'mknod4': 'the 4 argument mknod of Minix-vmd',
    'setpgid': 'no job control in Minix 2',
    'tcgetpgrp': 'no job control in Minix 2',
    'tcsetpgrp': 'no job control in Minix 2',
}
SKIP = 'curses.h tools.h lib.h a.out.h ansi.h termcap.h alloca.h'.split()


def symbols(libs, ack):
    defined = set()
    for lib in libs:
        with tempfile.TemporaryDirectory() as d:
            subprocess.run([ack + '/bin/aal', 'x', os.path.abspath(lib)], cwd=d, check=True)
            for f in os.listdir(d):
                out = subprocess.run([ack + '/bin/anm', '-g', os.path.join(d, f)],
                                     capture_output=True, text=True).stdout
                for line in out.splitlines():
                    p = line.split()
                    if len(p) == 4 and p[1] != 'U' and p[2] == 'E':
                        defined.add(p[3])
    return defined


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lib', action='append')
    ap.add_argument('--skip', action='append', default=[])
    ap.add_argument('inc', nargs='?', default=os.path.join(os.path.dirname(__file__), '..', 'include'))
    a = ap.parse_args()
    ack = os.environ.get('ACKDIR') or os.environ.get('ACK')
    if not ack:
        sys.exit('set ACKDIR to the staging directory of ACK')
    libs = a.lib
    if not libs:
        out = os.environ.get('OUT')
        if not out:
            sys.exit('give --lib or set OUT')
        plat = ack + '/share/ack/stackette'
        libs = [out + '/libc.a', out + '/libsys.a', out + '/libm.a', plat + '/libem.a', plat + '/libfp.a']
    defined = symbols(libs, ack)
    skip = set(SKIP) | set(a.skip)
    inc = a.inc
    files = []
    for root, _, names in os.walk(inc):
        for n in names:
            if n.endswith('.h') and n not in skip:
                files.append(os.path.join(root, n))
    macros = set()
    text = {}
    for f in files:
        text[f] = COMMENT.sub(' ', open(f, errors='replace').read())
        macros.update(DEFINE.findall(text[f]))
    missing = {}
    for f in sorted(files):
        for name in PROTO.findall(text[f]) + ARGS.findall(text[f]):
            if name in macros or '_' + name in defined:
                continue
            missing.setdefault(os.path.relpath(f, inc), []).append(name)
    total = 0
    known = []
    for f, names in missing.items():
        real = sorted(n for n in set(names) if n not in KNOWN)
        known += ['%s (%s, %s)' % (n, f, KNOWN[n]) for n in sorted(set(names)) if n in KNOWN]
        if real:
            print('%s: %s' % (f, ' '.join(real)))
            total += len(real)
    print('%d functions declared and not defined' % total)
    if known:
        print('not in Minix 2 either:')
        for k in known:
            print('  ' + k)
    sys.exit(1 if total else 0)


if __name__ == '__main__':
    main()
