#!/usr/bin/env python3
'''
Prepares the assembly files of a program with overlays (doc/overlays.md).

The code space of a process has 64 KiB: a root of 48 KiB that is always there
and a window of 16 KiB where one overlay at a time is mapped. The functions of
an overlay are in an own section (.ovl0, .ovl1, ...) that the link puts at the
address of the window, one after the other in the image. A call to a function of
another overlay goes through a stub in the root, `trap $5` and the data the
kernel needs; the stub has the name of the function, so everything that refers
to the function by name (the root, the other overlays, a pointer in the data)
gets it. The calls inside an overlay go straight to the function, which has the
name NAME.oK in the file of its own overlay.

    ovlprep.py -o outdir [-t thunks.s] group0 file.s ... + group1 file.s ... [+ ...]

writes outdir/<file>.s, the changed copy of every file, and thunks.s, the stubs
for the functions of all overlays (assembled with the root).

A static function whose address is taken (a callback) is made a global one, named
after its file, and gets a stub like the others. The code of the files that are not in a group stays where it is, in .text. A
file is assembled from the compiler's output (ack -mstackette -c.s).
'''
import argparse
import os
import re
import sys

# the first seven sections of ncg (mach.h, modhead): .end (4) of libend, .stk and
# .stkbss of the static objects in the stack space; the overlays come after them
HEADER = '.sect .text; .sect .rom; .sect .data; .sect .bss; .sect .end; .sect .stk; .sect .stkbss'
LABEL = re.compile(r'^([A-Za-z_.][A-Za-z_.0-9]*):')
EXTERN = re.compile(r'^\.extern\s+([A-Za-z_.][A-Za-z_.0-9]*)\s*$')
SECT = re.compile(r'^\.sect\s+(\.\w+)')
CALL = re.compile(r'^(\s*)(calla)(\s+)([A-Za-z_.][A-Za-z_.0-9]*)(\s*)$')
IDENT = re.compile(r'[A-Za-z_.][A-Za-z_.0-9]*')


def functions(lines):
    '''The functions of a file in the order of their labels (a label in the text
    that starts with an underscore): the global ones (they are .extern) and the
    local ones (static, for the check of their use).'''
    ext = set()
    funcs = []
    section = None
    for line in lines:
        m = EXTERN.match(line)
        if m:
            ext.add(m.group(1))
            continue
        m = SECT.match(line)
        if m:
            section = m.group(1)
            continue
        m = LABEL.match(line)
        if m and section == '.text' and not m.group(1).startswith('.') \
                and m.group(1).startswith('_') and m.group(1) not in funcs:
            funcs.append(m.group(1))
    return [f for f in funcs if f in ext], set(f for f in funcs if f not in ext)


def owners(lines, group):
    '''The function each line of the text belongs to (None before the first
    one and outside of the text).'''
    res = []
    section = None
    cur = None
    for line in lines:
        m = SECT.match(line)
        if m:
            section = m.group(1)
        m = LABEL.match(line)
        if m and section == '.text' and m.group(1) in group:
            cur = m.group(1)
        res.append(cur)
    return res


def promote(lines, local, group, base):
    '''The static functions of an overlay that are called from another overlay
    or from the root, or whose address is taken (a callback), become global
    functions, named after the file, so that they get a stub.'''
    esc = []
    own = owners(lines, group)
    for line, fn in zip(lines, own):
        if line.startswith(('.sect', '.extern')) or LABEL.match(line):
            continue
        m = CALL.match(line)
        if m:
            t = m.group(4)
            if t in local and group.get(t) is not None and group.get(fn) != group[t] \
                    and t not in esc:
                esc.append(t)
            continue
        for tok in IDENT.findall(line):
            if tok in local and group.get(tok) is not None and tok not in esc:
                esc.append(tok)
    if not esc:
        return lines, [], local, group
    names = {t: '%s.%s' % (t, base) for t in esc}
    pat = re.compile(r'(?<![A-Za-z_.0-9])(%s)(?![A-Za-z_.0-9])'
                     % '|'.join(re.escape(t) for t in esc))
    out = [pat.sub(lambda m: names[m.group(1)], x) for x in lines]
    for i, line in enumerate(out):
        if line.startswith(HEADER):
            out[i + 1:i + 1] = ['.extern %s' % n for n in names.values()]
            break
    group = {names.get(f, f): k for f, k in group.items()}
    return out, [names[t] for t in esc], local - set(esc), group


def rewrite(lines, group, name, owner=None, dpg=None, ndpg=0, pinned=(), ovltop=0):
    '''The file with the functions of its overlays: the code of the function
    k to the section of the overlay, its name NAME.oK, the calls from an overlay
    to a function of the same overlay (in this file) straight to it.'''
    out = []
    declared = False
    top = max([k for k in group.values() if k is not None] or [0])
    section = None
    cursect = '.text'
    cur = None
    extra = set()
    pin = False
    for line in lines:
        if line.startswith(HEADER) and not declared:
            if dpg is not None:
                top = ovltop
            sects = ''.join('; .sect .ovl%d' % i for i in range(top + 1))
            if dpg is not None:
                sects += ''.join('; .sect .dpg%d' % i for i in range(ndpg))
            line = HEADER + sects + line[len(HEADER):]
            declared = True
            out.append(line)
            continue
        m = SECT.match(line)
        if m:
            section = m.group(1)
            if section == '.text':
                line = '.sect %s' % cursect
            elif dpg is not None and section in ('.rom', '.data', '.bss'):
                pin = False
                line = '.sect .dpg%d' % dpg
        if dpg is not None and line.startswith('.comm'):
            name_, _, size = line[5:].strip().partition(',')
            if name_ in pinned:
                out.append('.sect .bss')
                out.append(line)
                line = '.sect .dpg%d' % dpg
            else:
                out.append('.align 2')
                out.append('%s:' % name_)
                line = '.space %s' % size
        elif dpg is not None and section in ('.rom', '.data', '.bss') and LABEL.match(line):
            lab = LABEL.match(line).group(1)
            if lab in pinned:
                out.append('.sect %s' % section)
                out.append('.align 2')
                pin = True
            elif pin:
                out.append('.sect .dpg%d' % dpg)
                pin = False
        m = LABEL.match(line)
        if m and section == '.text' and m.group(1) in group:
            cur = m.group(1)
            k = group[cur]
            cursect = '.text' if k is None else '.ovl%d' % k
            out.append('.sect %s' % cursect)
            out.append('.align 2')
        m = EXTERN.match(line)
        if m and group.get(m.group(1)) is not None:
            line = '.extern %s.o%d' % (m.group(1), group[m.group(1)])
        m = LABEL.match(line)
        if m and section == '.text' and group.get(m.group(1)) is not None:
            line = '%s.o%d:%s' % (m.group(1), group[m.group(1)], line[m.end():])
        k = group.get(cur) if cur else None
        m = CALL.match(line)
        if m and k is not None:
            t = m.group(4)
            if group.get(t) == k or (t not in group and owner and t in owner
                                     and owner[t][1] == k and not os.environ.get('OVL_NODIRECT')):
                if t not in group:
                    extra.add(t)
                line = '%s%s%s%s.o%d%s' % (m.group(1), m.group(2), m.group(3), t, k, m.group(5))
        out.append(line)
    if extra:
        for i, line in enumerate(out):
            if line.startswith(HEADER):
                out[i + 1:i + 1] = ['.extern %s.o%d' % (t, owner[t][1]) for t in sorted(extra)]
                break
    return out


def check_dpg(files, dpgs):
    '''The names that a file of a data page exports from its data and a file that
    is not in the same page uses: they stay out of the page, which is not shown
    all the time (a variable that is shared, such as `verbose` of file.c).'''
    defined = {}
    for p, lines, group in files:
        base = os.path.splitext(os.path.basename(p))[0]
        if base not in dpgs:
            continue
        ext = set()
        for line in lines:
            m = EXTERN.match(line)
            if m:
                ext.add(m.group(1))
        section = None
        for line in lines:
            m = SECT.match(line)
            if m:
                section = m.group(1)
            if line.startswith('.comm'):
                n = line[5:].strip().partition(',')[0]
                if n in ext:
                    defined[n] = base
                continue
            m = LABEL.match(line)
            if m and section in ('.rom', '.data', '.bss') and m.group(1) in ext:
                defined[m.group(1)] = base
    pinned = set()
    for p, lines, group in files:
        base = os.path.splitext(os.path.basename(p))[0]
        for line in lines:
            if LABEL.match(line) or line.startswith('.extern'):
                continue
            for t in IDENT.findall(line):
                if t in defined and dpgs.get(base) != dpgs[defined[t]]:
                    pinned.add(t)
    return pinned


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    ap.add_argument('-o', '--outdir', required=True)
    ap.add_argument('-t', '--thunks', default=None)
    ap.add_argument('--dpg', default='', help='the files (basenames) whose data goes to a data page, the pages separated by +')
    ap.add_argument('args', nargs='+')
    a = ap.parse_args()
    groups = []
    cur = None
    for x in a.args:
        if x == '+':
            cur = None
        elif cur is None:
            cur = (x, [])
            groups.append(cur)
        else:
            cur[1].append(x)
    if len(groups) < 2:
        sys.exit('at least two overlays: with one the code fits in the 64 KiB')
    os.makedirs(a.outdir, exist_ok=True)
    # the files: [path, {function: group}]; a file in a group as path=f1,f2 has
    # only these functions there, the others stay in the root
    spec = {}
    order = []
    for k, (gname, paths) in enumerate(groups):
        for p in paths:
            p, _, fl = p.partition('=')
            if p not in spec:
                spec[p] = {}
                order.append(p)
            spec[p][k] = fl.split(',') if fl else None
    owner = {}
    files = []
    for p in order:
        lines = open(p).read().split('\n')
        glob, loc = functions(lines)
        allf = glob + sorted(loc)
        group = {f: None for f in allf}
        for k, fl in spec[p].items():
            for f in (allf if fl is None else fl):
                if f not in group:
                    sys.exit('%s: no function %s' % (p, f))
                group[f] = k
        base = os.path.splitext(os.path.basename(p))[0]
        lines, more, loc, group = promote(lines, loc, group, base)
        glob = glob + more
        for f in glob:
            if group[f] is None:
                continue
            if f in owner:
                sys.exit('%s: %s is also in %s' % (p, f, owner[f][0]))
            owner[f] = (groups[group[f]][0], group[f])
        files.append((p, lines, group))
    dpgs = {}
    for k, pg in enumerate(x for x in a.dpg.split('+') if x):
        for f in pg.split(','):
            dpgs[f] = k
    pinned = check_dpg(files, dpgs)
    if pinned:
        print('data pages: stay outside: %s' % ' '.join(sorted(pinned)), file=sys.stderr)
    for p, lines, group in files:
        base = os.path.splitext(os.path.basename(p))[0]
        out = rewrite(lines, group, p, owner, dpgs.get(base), len(set(dpgs.values())),
                      pinned, len(groups) - 1)
        dst = os.path.join(a.outdir, os.path.basename(p))
        open(dst, 'w').write('\n'.join(out))
    thunks = [HEADER, '.sect .text', '.align 2', '__ovlret:', '\ttrap $6']
    for f in owner:
        k = owner[f][1]
        thunks += [
            '.extern %s' % f,
            '.align 2',
            '%s:' % f,
            '\ttrap $5',
            '.data2 %d' % k,
            '.data2 %s.o%d' % (f, k),
            '.data2 __ovlret',
        ]
    thunks.append('')
    t = a.thunks or os.path.join(a.outdir, 'ovl_thunks.s')
    open(t, 'w').write('\n'.join(thunks))
    print('%d functions in %d overlays' % (len(owner), len(groups)),
          file=sys.stderr)


if __name__ == '__main__':
    main()
