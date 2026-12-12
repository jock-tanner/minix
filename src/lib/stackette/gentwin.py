#!/usr/bin/env python3
'''Generates stackette/twins/*.c (a file for each twin, so that a program gets the ones it uses) and include/minix/twins.h: the twins of the functions
that take pointers to the data space, for pointers into the stack space
(ADDRSPACE.md). A twin has a letter for each pointer parameter in order, d for
the data space and s for the stack space, e.g. sigaction_ds. The data of a
pointer into the stack space is copied through a static object in the data
space and the ordinary function is called.

  python3 gentwin.py <minix dir>
'''
import itertools
import os
import sys

# Pointer parameters: (mode, element type, count, name) with mode in, out, io
# or str (a string, count is the size of the buffer). Other parameters:
# ('arg', type, name).
IN, OUT, IO, STR = 'in', 'out', 'io', 'str'
PATH = 256


def p(mode, ctype, count, name):
    return (mode, ctype, count, name)


def a(ctype, name):
    return ('arg', ctype, name)


def s(name, size=PATH):
    return (STR, 'char', size, name)


# guard of the header, return type, name, parameters
FUNCS = [
    ('_TIMES_H', 'clock_t', 'times', [p(OUT, 'struct tms', 1, 'buffer')]),
    ('_WAIT_H', 'pid_t', 'wait', [p(OUT, 'int', 1, 'stat_loc')]),
    ('_WAIT_H', 'pid_t', 'waitpid', [a('pid_t', 'pid'), p(OUT, 'int', 1, 'stat_loc'), a('int', 'options')]),
    ('_TIME_H', 'time_t', 'time', [p(OUT, 'time_t', 1, 'timeptr')]),
    ('_TIME_H', 'struct tm *', 'localtime', [p(IN, 'time_t', 1, 'timer')]),
    ('_TIME_H', 'struct tm *', 'gmtime', [p(IN, 'time_t', 1, 'timer')]),
    ('_TIME_H', 'char *', 'ctime', [p(IN, 'time_t', 1, 'timer')]),
    ('_TIME_H', 'char *', 'asctime', [p(IN, 'struct tm', 1, 'timeptr')]),
    ('_TIME_H', 'time_t', 'mktime', [p(IO, 'struct tm', 1, 'timeptr')]),
    ('_SIGNAL_H', 'int', 'sigaddset', [p(IO, 'sigset_t', 1, 'set'), a('int', 'sig')]),
    ('_SIGNAL_H', 'int', 'sigdelset', [p(IO, 'sigset_t', 1, 'set'), a('int', 'sig')]),
    ('_SIGNAL_H', 'int', 'sigemptyset', [p(OUT, 'sigset_t', 1, 'set')]),
    ('_SIGNAL_H', 'int', 'sigfillset', [p(OUT, 'sigset_t', 1, 'set')]),
    ('_SIGNAL_H', 'int', 'sigismember', [p(IN, 'sigset_t', 1, 'set'), a('int', 'sig')]),
    ('_SIGNAL_H', 'int', 'sigpending', [p(OUT, 'sigset_t', 1, 'set')]),
    ('_SIGNAL_H', 'int', 'sigsuspend', [p(IN, 'sigset_t', 1, 'sigmask')]),
    ('_SIGNAL_H', 'int', 'sigprocmask', [a('int', 'how'), p(IN, 'sigset_t', 1, 'set'), p(OUT, 'sigset_t', 1, 'oset')]),
    ('_SIGNAL_H', 'int', 'sigaction', [a('int', 'sig'), p(IN, 'struct sigaction', 1, 'act'), p(OUT, 'struct sigaction', 1, 'oact')]),
    ('_TERMIOS_H', 'int', 'tcgetattr', [a('int', 'fd'), p(OUT, 'struct termios', 1, 'termios_p')]),
    ('_TERMIOS_H', 'int', 'tcsetattr', [a('int', 'fd'), a('int', 'opt'), p(IN, 'struct termios', 1, 'termios_p')]),
    ('_UNISTD_H', 'int', 'pipe', [p(OUT, 'int', 2, 'fildes')]),
    ('_UNISTD_H', 'int', 'access', [s('path'), a('int', 'mode')]),
    ('_UNISTD_H', 'int', 'chdir', [s('path')]),
    ('_UNISTD_H', 'int', 'chroot', [s('path')]),
    ('_UNISTD_H', 'int', 'chown', [s('path'), a('uid_t', 'owner'), a('gid_t', 'group')]),
    ('_UNISTD_H', 'int', 'unlink', [s('path')]),
    ('_UNISTD_H', 'int', 'rmdir', [s('path')]),
    ('_UNISTD_H', 'int', 'link', [s('path1'), s('path2')]),
    ('_STAT_H', 'int', 'mkdir', [s('path'), a('mode_t', 'mode')]),
    ('_STAT_H', 'int', 'mkfifo', [s('path'), a('mode_t', 'mode')]),
    ('_STAT_H', 'int', 'chmod', [s('path'), a('mode_t', 'mode')]),
    ('_STAT_H', 'int', 'stat', [s('path'), p(OUT, 'struct stat', 1, 'buf')]),
    ('_FCNTL_H', 'int', 'creat', [s('path'), a('mode_t', 'mode')]),
    ('_UTIME_H', 'int', 'utime', [s('path'), p(IN, 'struct utimbuf', 1, 'times')]),
    ('_UTSNAME_H', 'int', 'uname', [p(OUT, 'struct utsname', 1, 'name')]),
    ('_STDIO_H', 'int', 'remove', [s('path')]),
    ('_STDIO_H', 'int', 'rename', [s('old'), s('new')]),
    ('_STDIO_H', 'FILE *', 'fopen', [s('path'), s('mode', 8)]),
    ('_STDIO_H', 'FILE *', 'popen', [s('command', 512), s('mode', 8)]),
    ('_STDIO_H', 'void', 'perror', [s('message', 80)]),
    ('_STDLIB_H', 'char *', 'getenv', [s('name', 64)]),
    ('_STDLIB_H', 'int', 'system', [s('string', 512)]),
    ('_DIRENT_H', 'DIR *', 'opendir', [s('dirname')]),
]


# Written by hand in spc.c: they use the stack space directly
EXTRA = [
    ('_UNISTD_H', ['ssize_t read_s(int, void __stack *, size_t)',
                   'ssize_t write_s(int, const void __stack *, size_t)',
                   'ssize_t _read_s(int, void __stack *, size_t)',
                   'ssize_t _write_s(int, const void __stack *, size_t)']),
    ('_STAT_H', ['int fstat_s(int, struct stat __stack *)', 'int _fstat_s(int, struct stat __stack *)']),
    ('_STDIO_H', ['char __stack *fgets_sd(__stack char *, int, FILE *)', 'int fputs_sd(const __stack char *, FILE *)',
                  'size_t fread_sd(__stack void *, size_t, size_t, FILE *)', 'size_t fwrite_sd(const __stack void *, size_t, size_t, FILE *)',
                  'char __stack *gets_s(__stack char *)', 'int puts_s(const __stack char *)']),
    ('_M_IOCTL_H', ['int ioctl_s(int, int, void __stack *)', 'int _ioctl_s(int, int, void __stack *)']),
]


def ptr_params(params):
    return [x for x in params if x[0] != 'arg']


def qual_type(par, letter):
    mode, ctype, count, name = par
    if mode in (IN, STR):
        c = 'const '
    else:
        c = ''
    if letter == 's':
        return '%s%s __stack *' % (c, ctype)
    return '%s%s *' % (c, ctype)


def proto(name, ret, params, letters, under=''):
    out = []
    i = 0
    for x in params:
        if x[0] == 'arg':
            out.append('%s %s' % (x[1], x[2]))
        else:
            out.append('%s%s' % (qual_type(x, letters[i]), x[3]))
            i += 1
    return '%s %s%s_%s(%s)' % (ret, under, name, letters, ', '.join(out))


def combos(n):
    for t in itertools.product('ds', repeat=n):
        l = ''.join(t)
        if 's' in l:
            yield l


def decl_proto(name, ret, params, letters):
    out = []
    i = 0
    for x in params:
        if x[0] == 'arg':
            out.append(x[1])
        else:
            out.append(qual_type(x, letters[i]).rstrip())
            i += 1
    d = ', '.join(out)
    return '_PROTOTYPE( %s %s_%s, (%s) );\n_PROTOTYPE( %s _%s_%s, (%s) );' % (ret, name, letters, d, ret, name, letters, d)


def body(name, ret, params, letters):
    lines = []
    args = []
    copyin = []
    copyout = []
    i = 0
    j = 0
    for x in params:
        if x[0] == 'arg':
            args.append(x[2])
            continue
        mode, ctype, count, pname = x
        if letters[i] == 's':
            j += 1
            t = 't%d' % j
            if mode == STR:
                lines.append('  static char %s[%d];' % (t, count))
                copyin.append('  if (%s != 0) {\n\tstrncpy_ds(%s, %s, sizeof(%s) - 1);\n\t%s[sizeof(%s) - 1] = 0;\n  }' % (pname, t, pname, t, t, t))
            else:
                lines.append('  static %s %s[%d];' % (ctype, t, count))
                if mode in (IN, IO):
                    copyin.append('  if (%s != 0) memcpy_ds(%s, %s, sizeof(%s));' % (pname, t, pname, t))
                if mode in (OUT, IO):
                    copyout.append('  if (%s != 0) memcpy_sd(%s, %s, sizeof(%s));' % (pname, pname, t, t))
            args.append('(%s != 0 ? %s : 0)' % (pname, t))
        else:
            args.append(pname)
        i += 1
    r = []
    r.append('PUBLIC %s' % proto(name, ret, params, letters))
    r.append('{')
    r.extend(lines)
    if ret != 'void':
        r.append('  %s r;' % ret)
    r.append('')
    r.extend(copyin)
    call = '%s(%s)' % (name, ', '.join(args))
    if ret != 'void':
        r.append('  r = %s;' % call)
    else:
        r.append('  %s;' % call)
    # a call that failed has not written its results
    guard = ret in ('int', 'ssize_t', 'pid_t') and name not in STR2
    for c in copyout:
        r.append(c.replace('  if (', '  if (r >= 0 && ', 1) if guard else c)
    if ret != 'void':
        r.append('  return(r);')
    r.append('}')
    # the name for the library itself, that has the underscore in front of
    # the names of the system calls
    names = ', '.join(x[2] if x[0] == 'arg' else x[3] for x in params)
    r.append('')
    r.append('PUBLIC %s' % proto(name, ret, params, letters, '_'))
    r.append('{')
    r.append('  %s%s_%s(%s);' % ('' if ret == 'void' else 'return ', name, letters, names))
    r.append('}')
    return '\n'.join(r)


STR2 = ['strcpy', 'strncpy', 'strcat', 'strncat', 'strcmp', 'strncmp', 'memcpy', 'memmove', 'memcmp',
        'strstr', 'strpbrk', 'strspn', 'strcspn']
NUM = ['strtol', 'strtoul']
COMBOS = {
    'sd': ('__stack', '__data', 0),
    'ds': ('__data', '__stack', 0),
    'ss': ('__stack', '__stack', 1),
}


def template_files(outdir):
    '''The string and number functions: spstr2.h and spnum2.h hold the code.'''
    for name in STR2:
        for sfx, (q1, q2, same) in COMBOS.items():
            text = ['#include <lib.h>', '#include <string.h>', '#include <minix/spc.h>', '',
                    '#define F_%s' % name, '#define Q1 %s' % q1, '#define Q2 %s' % q2, '#define SFX _%s' % sfx]
            if same:
                text.append('#define BACKWARD(p1, p2) ((p2) < (p1))')
            else:
                text.append('#define BACKWARD(p1, p2) 0')
            text.append('#include "../spstr2.h"')
            open(os.path.join(outdir, '%s_%s.c' % (name, sfx)), 'w').write('\n'.join(text) + '\n')
    for name in NUM:
        for sfx, (qs, qe, same) in {'sd': ('__stack', '__data', 0), 'ds': ('__data', '__stack', 0), 'ss': ('__stack', '__stack', 0)}.items():
            text = ['#include <lib.h>', '#include <ctype.h>', '#include <limits.h>', '#include <stdlib.h>', '#include <minix/spc.h>', '',
                    '#define between(a, c, z)  ((unsigned) ((c) - (a)) <= (unsigned) ((z) - (a)))', '',
                    '#define F_%s' % name, '#define QS %s' % qs, '#define QE %s' % qe, '#define SFX _%s' % sfx,
                    '#include "../spnum2.h"']
            open(os.path.join(outdir, '%s_%s.c' % (name, sfx)), 'w').write('\n'.join(text) + '\n')


def exec_files(outdir, h):
    '''execve, execv and execvp: the path and the argument vectors (the vector
    and its strings) are each in the data or the stack space. spexec2.h holds
    the code.'''
    for name, n in (('execve', 3), ('execv', 2), ('execvp', 2)):
        for l in combos(n):
            def pt(c):
                return 'const __stack char *' if c == 's' else 'const char *'
            def vt(c):
                return '__stack char *const __stack *' if c == 's' else 'char *const *'
            params = [pt(l[0]), vt(l[1])] + ([vt(l[2])] if n == 3 else [])
            d = ', '.join(params)
            for u in ('', '_'):
                h.append('_PROTOTYPE( int %s%s_%s, (%s) );' % (u, name, l, d))
            text = ['#include <lib.h>', '#include <string.h>', '#include <stdlib.h>', '#include <unistd.h>',
                    '#include <errno.h>', '#include <sys/stat.h>', '#include <minix/spc.h>', '',
                    '#define F_%s' % name, '#define SFX _%s' % l, '#define PT %s' % pt(l[0]),
                    '#define AT %s' % vt(l[1])]
            if n == 3:
                text.append('#define ET %s' % vt(l[2]))
            if l[0] == 's':
                text.append('#define PATHFLAG SPC_P1')
            else:
                text.append('#define PATHFLAG 0')
            text.append('#include "../spexec2.h"')
            open(os.path.join(outdir, '%s_%s.c' % (name, l)), 'w').write('\n'.join(text) + '\n')


def main(root):
    head = ['/* Generated by gentwin.py: do not edit. */', '#include <lib.h>', '#include <string.h>',
         '#include <stdio.h>', '#include <stdlib.h>', '#include <signal.h>', '#include <termios.h>',
         '#include <unistd.h>', '#include <fcntl.h>', '#include <utime.h>', '#include <dirent.h>',
         '#include <time.h>', '#include <sys/stat.h>', '#include <sys/times.h>', '#include <sys/wait.h>',
         '#include <sys/utsname.h>', '']
    outdir = os.path.join(root, 'src/lib/stackette/twins')
    os.makedirs(outdir, exist_ok=True)
    template_files(outdir)
    h = ['/* Generated by gentwin.py: do not edit.',
         ' * The twins of the library functions for pointers into the stack space, one',
         ' * letter for each pointer parameter: d for the data space, s for the stack',
         ' * space (see ADDRSPACE.md). cemcom calls them by itself.',
         ' */', '#ifdef __stackette', '']
    guards = []
    for guard, ret, name, params in FUNCS:
        n = len(ptr_params(params))
        h.append('#ifdef %s' % guard)
        for l in combos(n):
            h.append(decl_proto(name, ret, params, l))
            open(os.path.join(outdir, '%s_%s.c' % (name, l)), 'w').write('\n'.join(head) + '\n' + body(name, ret, params, l) + '\n')
        h.append('#endif')
    h.append('#ifdef _UNISTD_H')
    exec_files(outdir, h)
    h.append('#endif')
    for guard, decls in EXTRA:
        h.append('#ifdef %s' % guard)
        for d in decls:
            h.append('%s;' % d)
        h.append('#endif')
    h.append('')
    h.append('#endif /* __stackette */')
    open(os.path.join(root, 'include/minix/twins.h'), 'w').write('\n'.join(h) + '\n')


if __name__ == '__main__':
    main(sys.argv[1])
