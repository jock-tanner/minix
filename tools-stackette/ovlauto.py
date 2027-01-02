#!/usr/bin/env python3
'''
Packs the functions of a program into the root and the overlays so that the
calls between overlays are as few as it can (doc/overlays.md, ovlprep.py).

    ovlauto.py -A ACKDIR [--root N] [--fixed N] [--window N] [-p F,..] [-v] file.s ... > groups

prints the arguments for ovlprep.py, as ovlpack.py does (g0 file.s=_f1,_f2 ... +
g1 ...); the functions that are not in them stay in the root. The files are the
assembly of the compiler (ack -mstackette -c.s).

A call costs something only if the callee is in an overlay and the caller is in
another place (another overlay or the root): a call to the root and a call inside
an overlay are straight. The weight of a call is the guess of how often it is
made: 8 times more for each loop (a backward branch) that it is in, and the
functions whose address is taken (callbacks) are called from the root.

  1. the strongly connected components of the call graph (recursion) are units;
  2. the units are joined, the pair with the heaviest calls between them first,
     while they fit in a window; what is left over is packed by size;
  3. the functions that are called most from outside their overlay, per byte of
     their code, go to the root while it has room (its size is --root less the
     code that is not in the files, --fixed, and a stub for each function of an
     overlay: ovlprep.py gives all of them one);
     (then, unless --no-fill, the functions that lose the least go there too);
  4. the rest is joined again, without the root, and functions are moved from
     an overlay to another while the cost gets smaller.

The report on stderr: the cost (the calls that switch an overlay, weighted) of
the packing and of the files in their order (as ovlpack.py does), the root, and
the overlays. An estimate of the deepest chain of switches is shown too: the
kernel keeps 32 frames of them.
'''
import argparse
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ovlpack
import ovlprep

STUB = 8		# the stub of a function of an overlay: trap $5 and three words (ovlprep.py)
FRAMES = 32	# OVL_DEPTH in src/kernel/proc.h
BRANCH = re.compile(r'^\s*bra\s+([A-Za-z_.][A-Za-z_.0-9]*)\s*$')
CALLEE_WEIGHT = 4       # a callback is called from the root this many times


class Program:
    def __init__(self):
        self.size = {}      # function -> bytes
        self.file = {}      # function -> file
        self.calls = {}     # (caller, callee) -> weight
        self.callback = set()
        self.names = set()
        self.orig = {}      # function -> its name in the file


def analyse(ack, files):
    prog = Program()
    with tempfile.TemporaryDirectory() as tmp:
        parsed = []
        for p in files:
            res, funcs = ovlpack.sizes(ack, p, tmp)
            lines = open(p).read().split('\n')
            glob, loc = ovlprep.functions(lines)
            base = os.path.basename(p)[:-2]
            # the static functions of the files have the same names: the name
            # of the file makes them different (as in the stubs of ovlprep.py)
            key = {n: (n + '.' + base if n in loc else n) for n in set(glob) | loc}
            for f, n in res:
                prog.size[key[f]] = n
                prog.file[key[f]] = p
                prog.orig[key[f]] = f
            parsed.append((p, lines, set(glob) | loc, key))
            prog.names |= set(key.values())
    for p, lines, funcs, key in parsed:
        own = ovlprep.owners(lines, funcs)
        label = {}
        for i, (line, fn) in enumerate(zip(lines, own)):
            m = ovlprep.LABEL.match(line)
            if m and fn is not None:
                label[(fn, m.group(1))] = i
        # the loops: a backward branch covers the lines from its label to it
        depth = [0] * (len(lines) + 1)
        for i, (line, fn) in enumerate(zip(lines, own)):
            m = BRANCH.match(line)
            if m and fn is not None:
                j = label.get((fn, m.group(1)))
                if j is not None and j < i:
                    for k in range(j, i + 1):
                        depth[k] += 1
        for i, (line, fn) in enumerate(zip(lines, own)):
            if fn is None or line.startswith(('.sect', '.extern')):
                continue
            m = ovlprep.CALL.match(line)
            if m:
                t = key.get(m.group(4), m.group(4))
                w = 8 ** min(depth[i], 3)
                prog.calls[(key[fn], t)] = prog.calls.get((key[fn], t), 0) + w
                continue
            if ovlprep.LABEL.match(line):
                line = line[ovlprep.LABEL.match(line).end():]
            for tok in ovlprep.IDENT.findall(line):
                if tok in funcs and tok != fn:
                    prog.callback.add(key[tok])
    for f in prog.callback:
        prog.calls[('', f)] = prog.calls.get(('', f), 0) + CALLEE_WEIGHT
    # the entry of the program is called from the start code
    if '_main' in prog.names:
        prog.calls[('', '_main')] = prog.calls.get(('', '_main'), 0) + 1
    prog.calls = {k: w for k, w in prog.calls.items()
                  if k[1] in prog.names and (k[0] in prog.names or k[0] == '') and k[0] != k[1]}
    return prog


def components(nodes, succ):
    '''The strongly connected components (Tarjan).'''
    sys.setrecursionlimit(10000)
    index = {}
    low = {}
    stack = []
    on = set()
    res = []
    counter = [0]

    def visit(v):
        index[v] = low[v] = counter[0]
        counter[0] += 1
        stack.append(v)
        on.add(v)
        for w in succ.get(v, ()):
            if w not in index:
                visit(w)
                low[v] = min(low[v], low[w])
            elif w in on:
                low[v] = min(low[v], index[w])
        if low[v] == index[v]:
            c = []
            while True:
                w = stack.pop()
                on.discard(w)
                c.append(w)
                if w == v:
                    break
            res.append(c)

    for v in sorted(nodes):
        if v not in index:
            visit(v)
    return res


def cluster(prog, funcs, window):
    '''Joins the functions (the units of the recursion) into groups of at most
    window bytes, the heaviest calls between them first. Returns a list of sets.'''
    funcs = set(funcs)
    succ = {}
    for (u, v) in prog.calls:
        if u in funcs and v in funcs:
            succ.setdefault(u, []).append(v)
    groups = {}
    for i, comp in enumerate(components(funcs, succ)):
        groups[i] = set(comp)
    which = {f: i for i, g in groups.items() for f in g}
    size = {i: sum(prog.size[f] for f in g) for i, g in groups.items()}
    for i, n in size.items():
        if n > window:
            print('warning: %s (%d bytes) does not fit in a window' %
                  (' '.join(sorted(groups[i])), n), file=sys.stderr)
    weight = {}
    for (u, v), w in prog.calls.items():
        if u in funcs and v in funcs and which[u] != which[v]:
            k = (min(which[u], which[v]), max(which[u], which[v]))
            weight[k] = weight.get(k, 0) + w
    while weight:
        best = None
        for (a, b), w in weight.items():
            if size[a] + size[b] > window:
                continue
            key = (w, -(size[a] + size[b]))
            if best is None or key > best[0]:
                best = (key, a, b)
        if best is None:
            break
        _, a, b = best
        groups[a] |= groups.pop(b)
        size[a] += size.pop(b)
        for k in [k for k in weight if b in k]:
            w = weight.pop(k)
            other = k[0] if k[1] == b else k[1]
            if other == a:
                continue
            nk = (min(a, other), max(a, other))
            weight[nk] = weight.get(nk, 0) + w
    # what is left over is packed by size (first fit, the largest first)
    left = sorted(groups, key=lambda i: -size[i])
    bins = []
    for i in left:
        for b in bins:
            if b[0] + size[i] <= window:
                b[0] += size[i]
                b[1] |= groups[i]
                break
        else:
            bins.append([size[i], set(groups[i])])
    return [b[1] for b in bins]


def cost(prog, where):
    '''The weight of the calls that switch an overlay; where: function -> None
    (root) or the number of an overlay.'''
    total = 0
    for (u, v), w in prog.calls.items():
        ov = where.get(v)
        if ov is not None and where.get(u) != ov:
            total += w
    return total


def chain(prog, where):
    '''The most switches on a path of calls (the cycles are cut where they are
    found): an estimate of the frames that the kernel needs.'''
    succ = {}
    for (u, v) in prog.calls:
        if u:
            succ.setdefault(u, []).append(v)
    memo = {}
    busy = set()

    def depth(f):
        if f in memo:
            return memo[f]
        if f in busy:
            return 0
        busy.add(f)
        best = 0
        for g in succ.get(f, ()):
            d = depth(g) + (1 if where.get(g) is not None and where.get(g) != where.get(f) else 0)
            best = max(best, d)
        busy.discard(f)
        memo[f] = best
        return best

    sys.setrecursionlimit(10000)
    return max([depth(f) for f in prog.names] or [0])


def stubs(prog, where):
    '''The functions of the overlays that are called from outside their overlay.'''
    res = set()
    for (u, v) in prog.calls:
        if where.get(v) is not None and where.get(u) != where.get(v):
            res.add(v)
    return res | {f for f in prog.callback if where.get(f) is not None}


def pack(prog, root_budget, window, pinned, fill=True):
    funcs = set(prog.names)
    total = sum(prog.size[f] for f in funcs)
    if total <= root_budget:
        return {f: None for f in funcs}
    # 2: the groups, everything in overlays
    groups = cluster(prog, funcs - pinned, window)
    where = {f: None for f in pinned}
    for k, g in enumerate(groups):
        for f in g:
            where[f] = k
    # 3: the root: a function, or a whole group, that is called from outside
    # its group much, per byte of code; a group goes to the root even if it is
    # not called from outside, as long as there is room, because the root costs
    # nothing (no stubs, no disk space for the overlays)
    root = set(pinned)
    used = sum(prog.size[f] for f in root)
    while True:
        cur = {f: (None if f in root else where[f]) for f in funcs}
        budget = root_budget - used - STUB * len([f for f in cur if cur[f] is not None])
        best = None
        cands = []
        for f in funcs - root:
            if prog.size[f] > budget:
                continue
            gain = 0
            for (u, v), w in prog.calls.items():
                if v == f and cur.get(u) != cur[f]:
                    gain += w
                if u == f and v != f and cur.get(v) == cur[f] and v not in root:
                    gain -= w
            if gain > 0:
                cands.append((gain / prog.size[f], prog.size[f], [f]))
        for k, g in enumerate(groups):
            g = [f for f in g if f not in root]
            n = sum(prog.size[f] for f in g)
            if not g or n > budget:
                continue
            gs = set(g)
            gain = sum(w for (u, v), w in prog.calls.items() if v in gs and u not in gs and cur.get(u) is not None
                       or (v in gs and u == ''))
            cands.append((gain / n, n, g))
        if not cands and fill:
            # the rest of the room: the functions that lose the least per byte
            for f in funcs - root:
                if prog.size[f] > budget:
                    continue
                gain = 0
                for (u, v), w in prog.calls.items():
                    if v == f and cur.get(u) != cur[f]:
                        gain += w
                    if u == f and v != f and cur.get(v) == cur[f] and v not in root:
                        gain -= w
                cands.append((gain / prog.size[f], prog.size[f], [f]))
        if not cands:
            break
        _, _, pick = max(cands, key=lambda c: (c[0], c[1]))
        root.update(pick)
        used += sum(prog.size[f] for f in pick)
    # 4: again, without the root
    rest = funcs - root
    need = root_budget - used
    groups = cluster(prog, rest, window) if rest else []
    where = {f: None for f in root}
    for k, g in enumerate(groups):
        for f in g:
            where[f] = k
    fill = [sum(prog.size[f] for f in g) for g in groups]
    for _ in range(5):
        moved = False
        for f in sorted(rest):
            here = where[f]
            base = cost(prog, where)
            best = None
            for k in range(len(groups)):
                if k == here or fill[k] + prog.size[f] > window:
                    continue
                where[f] = k
                c = cost(prog, where)
                if c < base and (best is None or c < best[0]):
                    best = (c, k)
            where[f] = here
            if best:
                fill[here] -= prog.size[f]
                fill[best[1]] += prog.size[f]
                where[f] = best[1]
                moved = True
        if not moved:
            break
    # the overlays that are empty now
    used_k = sorted({k for k in where.values() if k is not None})
    renum = {k: i for i, k in enumerate(used_k)}
    return {f: (None if k is None else renum[k]) for f, k in where.items()}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    ap.add_argument('-A', '--ack', required=True)
    ap.add_argument('--root', type=lambda x: int(x, 0), default=0xc000,
                    help='size of the root (default 48 KiB)')
    ap.add_argument('--limit', type=lambda x: int(x, 0), default=0x10000,
                    help='the code space, what a program without overlays can have (default 64 KiB)')
    ap.add_argument('--window', type=lambda x: int(x, 0), default=0x3f00,
                    help='size of an overlay (default 16 KiB less some for the alignment)')
    ap.add_argument('--fixed', type=lambda x: int(x, 0), default=0,
                    help='code of the root that is not in the files (the library)')
    ap.add_argument('-p', '--pin', default='', help='functions that stay in the root')
    ap.add_argument('--no-fill', action='store_true', help='leave room in the root that no function gains from')
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('files', nargs='+')
    a = ap.parse_args()
    prog = analyse(a.ack, a.files)
    pinned = {f for f in a.pin.split(',') if f}
    missing = pinned - prog.names
    if missing:
        sys.exit('no function %s' % ' '.join(sorted(missing)))
    if a.fixed + sum(prog.size.values()) <= a.limit:
        print('the code (%d bytes and %d of the rest) fits in the %d bytes of the code space: no overlays' %
              (sum(prog.size.values()), a.fixed, a.limit), file=sys.stderr)
        return
    budget = a.root - a.fixed
    where = pack(prog, budget, a.window, pinned, not a.no_fill)
    if all(k is None for k in where.values()):
        print('the code (%d bytes) fits in the root (%d): no overlays' %
              (sum(prog.size.values()), budget), file=sys.stderr)
        return
    # the files in their order, as ovlpack.py does, for the comparison
    naive = {}
    k = 0
    used = 0
    for p in a.files:
        for f in sorted((f for f in prog.names if prog.file[f] == p),
                        key=lambda f: list(prog.size).index(f)):
            if used + prog.size[f] > a.window:
                k += 1
                used = 0
            naive[f] = k
            used += prog.size[f]
    root = [f for f, k in where.items() if k is None]
    n = 1 + max(k for k in where.values() if k is not None)
    st = [f for f in prog.names if where[f] is not None]
    print('root: %d bytes of the program in %d functions, %d stubs of %d bytes (one for each function of an overlay); %d of %d bytes are free' %
          (sum(prog.size[f] for f in root), len(root), len(st), STUB,
           budget - sum(prog.size[f] for f in root) - STUB * len(st), budget), file=sys.stderr)
    for k in range(n):
        fs = [f for f, g in where.items() if g == k]
        print('overlay %d: %d bytes, %d functions' % (k, sum(prog.size[f] for f in fs), len(fs)),
              file=sys.stderr)
        if a.verbose:
            print('   ' + ' '.join(sorted(fs)), file=sys.stderr)
    if a.verbose:
        print('root: ' + ' '.join(sorted(root)), file=sys.stderr)
    print('switches (weighted): %d, in the order of the files: %d; deepest chain: %d of %d frames' %
          (cost(prog, where), cost(prog, naive), chain(prog, where), FRAMES), file=sys.stderr)
    args = []
    for k in range(n):
        args.append('g%d' % k)
        per = {}
        for f in sorted(prog.names):
            if where[f] == k:
                per.setdefault(prog.file[f], []).append(prog.orig[f])
        for p in a.files:
            if p in per:
                args.append('%s=%s' % (p, ','.join(per[p])))
        if k + 1 < n:
            args.append('+')
    print(' '.join(args))


if __name__ == '__main__':
    main()
