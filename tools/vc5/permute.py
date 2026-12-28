#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Search for a matching spelling of near misses by random meaning-preserving rewrites.

    tools/vc5/permute.py [--minutes N] [--slice N] [--helpers] ADDR...

The function is looked up in every C file of src/ and its folders, and compiled with that file's own options. Each function runs in its own process (JOBS=N at a time, default 5, niced) in turns of
--slice minutes: a turn takes the best spelling so far, applies one to four random rewrites
to make K=16 copies, compiles them in a file with everything that stands before the function
(VC5's code depends on that), and goes on from copies that are not worse. The rewrites
(see RULES) keep the meaning: calls are never moved, statements only swapped when neither
touches what the other writes, brackets come from the parser (cparse.py).

For a function without arguments the calling conventions are tried first (MATCHING.md).

State is in .work/permute/ADDR/: best.c (the function's text), log.txt, and MATCH once a
spelling gives the game's bytes. 0xADDR@NAME rewrites the inline helper NAME instead and scores the
function at 0xADDR, which must call it (from that function's own best.c). --helpers adds one such
search for every helper that each ADDR calls (not those with more than 10 callers: these confirm its spelling). When a helper matches, all its callers are compiled: the ones that would no
longer match are printed (LOSES) and in lost.txt, and --apply refuses. Each search starts with a scan of the function as it is with 25 to
550 more symbols: a better score there (HEADERS in the log) says that the file lacks a header, and which spelling is right cannot be seen before
that is solved (MATCHING.md, "the headers are wrong"). A quarter of the batches is compiled with 64 to 448 more
symbols before the function; a better score there is kept in bandN.c and in the log (0 rows: the
spelling is right, move the function). tools/vc5/permute_test.py checks that the rewrites keep the meaning. ADDR+N searches with N declarations added at the top of the
file (see MATCHING.md on symbol numbers), in .work/permute/ADDR+N/. Nothing in src/ is written: apply with --apply ADDR...,
then read the diff and run src/check.sh.
"""
import copy, difflib, os, random, re, shutil, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cart, cparse, objmatch
from cparse import ex, st
R = cart.R
OUT = R / '.work' / 'permute'
K = int(os.environ.get('K', 16))
INTS = {'int', 'long', 'unsigned int', 'unsigned', 'short', 'unsigned short', 'char', 'unsigned char', 'DWORD', 'const int'}


def source(a):
    """the file of src/ with the function at address a (0xADDR, 0xADDR+N, 0xADDR@NAME)"""
    a = re.match(r'0x[0-9a-f]+', a)[0]
    for f in sorted((R / 'src').rglob('*.c')):
        if re.search(r'^/\* %s[: ]' % a, f.read_text(), re.M):
            return f
    raise SystemExit(f'{a} is not in src')


def options(src):
    """the options of a file: its own cflags line, else those of src/check.sh"""
    m = re.search(r'^/\* cflags: (.*) \*/$', src, re.M)
    return m[1].split() if m else ['/O2']


def headers():
    return sorted((R / 'src').rglob('*.h'))


def span(src, a):
    i = re.search(r'\n/\* %s[: ]' % a, src).start() + 1
    return i, cart.body_end(src, i)


# ---- what the source says about types
class Types:
    def __init__(self, src):
        self.names = cparse.typedefs(src)
        self.glob, self.field, self.member = {}, {}, {}  # member: per struct
        self.wrap = ''  # a helper int f(int n) that returns n, defined before the function
        for m in re.finditer(r'^extern ((?:const |unsigned )*\w+) (\**)(\w+)((?:\[\w*\])*);', src, re.M):
            self.glob[m[3]] = m[1] + (' ' + m[2] if m[2] else '') + ('[]' * m[4].count('['))
        for b in re.finditer(r'^typedef struct[^{;]*\{(.*?)^\}\s*(\w*)', src, re.M | re.S):
            for m in re.finditer(r'^\s+((?:const |unsigned |struct )*\w+) (\**)(\w+)((?:\[[^\]]*\])*);', b[1], re.M):
                t = m[1] + (' ' + m[2] if m[2] else '') + ('[]' * m[4].count('['))
                self.field.setdefault(m[3], set()).add(t)
                self.member[b[2], m[3]] = t

    def of(self, e, loc):
        k = e[0]
        if k == 'num':
            return 'int' if e[1][0] != "'" and e[1][-1] not in 'uU' else 'int'
        if k == 'id':
            return loc.get(e[1]) or self.glob.get(e[1])
        if k == 'mem':
            s = self.of(e[2], loc)
            t = s and self.member.get((s.rstrip('* '), e[3]))
            if t:
                return t
            f = self.field.get(e[3], ())
            return next(iter(f)) if len(f) == 1 else None
        if k == 'cast':
            return e[1].replace('**', ' **').replace('  ', ' ').strip()
        if k == 'idx':
            t = self.of(e[1], loc)
            if t and t.endswith('[]'):
                return t[:-2]
            return t[:-1].strip() if t and t.endswith('*') else None
        if k == 'un':
            t = self.of(e[2], loc)
            if e[1] == '*':
                return None if not t else t[:-2] if t.endswith('[]') else t[:-1].strip() if t.endswith('*') else None
            if e[1] == '&':
                return t + ('*' if t.endswith('*') else ' *') if t and not t.endswith(']') else None
            return 'int' if e[1] == '!' else self.wide(t)
        if k == 'bin':
            a, b = self.of(e[2], loc), self.of(e[3], loc)
            if e[1] in ('<', '>', '<=', '>=', '==', '!=', '&&', '||'):
                return 'int'
            if not a or not b:
                return None
            pa, pb = a.endswith(('*', ']')), b.endswith(('*', ']'))
            if pa and pb:
                return 'int' if e[1] == '-' else None
            if pa or pb:
                t = a if pa else b
                return t[:-2] + ' *' if t.endswith('[]') and '*' not in t and t.count('[') == 1 else t if t.endswith('*') else None
            a, b = self.wide(a), self.wide(b)
            if not a or not b:
                return None
            if e[1] in ('<<', '>>'):
                return a
            return 'unsigned int' if 'unsigned int' in (a, b) else 'int'
        return None

    def wide(self, t):
        if t in ('unsigned int', 'unsigned', 'DWORD'):
            return 'unsigned int'
        return 'int' if t in INTS else None


# ---- walking
def exprs(node, parent=None, i=None):
    """every expression below a node as (holder list, index)"""
    if parent is not None:
        yield parent, i
    k = node[0]
    for j in {'bin': (2, 3), 'un': (2,), 'post': (2,), 'cast': (2,), 'idx': (1, 2), 'mem': (2,),
              'tern': (1, 2, 3), 'asg': (2, 3)}.get(k, ()):
        yield from exprs(node[j], node, j)
    if k == 'call':
        yield from exprs(node[1], node, 1)
        for j in range(len(node[2])):
            yield from exprs(node[2][j], node[2], j)


def holders(s):
    """a statement's own expressions as (holder, index)"""
    k = s[0]
    for j in {'expr': (1,), 'if': (1,), 'while': (1,), 'do': (2,), 'for': (1, 2, 3), 'switch': (1,), 'ret': (1,)}.get(k, ()):
        if s[j] is not None:
            yield s, j
    if k == 'decl':
        for d in s[2]:
            if d[2] is not None:
                yield d, 2


def subs(s):
    """child statements as (holder, index)"""
    for j in {'if': (2, 3), 'while': (2,), 'do': (1,), 'for': (4,), 'switch': (2,)}.get(s[0], ()):
        if s[j] is not None:
            yield s, j
    if s[0] == 'block':
        for j in range(len(s[1])):
            yield s[1], j


def allst(s):
    yield s
    for h, j in subs(s):
        yield from allst(h[j])


def lists(root):
    return [s[1] for s in allst(root) if s[0] == 'block']


def every(root):
    for s in allst(root):
        for h, j in holders(s):
            yield from exprs(h[j], h, j)


def effects(e):
    return any(h[j][0] in ('call', 'asg', 'post', 'raw') and h[j][0] != 'raw' or h[j][0] == 'un' and h[j][1] in ('++', '--')
               for h, j in exprs(e, [e], 0))


def ids(e):
    return {h[j][1] for h, j in exprs(e, [e], 0) if h[j][0] == 'id'}


def ids_st(s):
    r = set()
    for x in allst(s):
        for h, j in holders(x):
            r |= ids(h[j])
        if x[0] == 'decl':
            r |= {d[1] for d in x[2]}
    return r


# ---- what a simple statement reads and writes
def simple(s, loc):
    """(writes, reads) of an assignment or increment without calls, else None"""
    if s[0] == 'decl' and len(s[2]) == 1 and s[2][0][2] is not None and s[2][0][2][0] != 'raw' and 'static' not in s[1]:
        e = ['asg', '=', ['id', s[2][0][1]], s[2][0][2]]
    elif s[0] == 'expr':
        e = s[1]
    else:
        return None
    if e[0] == 'asg':
        lhs, rest = e[2], [e[3]]
    elif e[0] == 'post' or e[0] == 'un' and e[1] in ('++', '--'):
        lhs, rest = e[2], []
    else:
        return None
    w = [lhs]
    while rest and rest[0][0] == 'asg':
        w.append(rest[0][2])
        rest = [rest[0][3]]
    if any(effects(x) for x in w + rest) or any(b[j][0] == 'id' and 'volatile' in str(loc.get(b[j][1])) for x in w + rest for b, j in exprs(x, [x], 0)):
        return None
    reads = [h[j] for x in rest for h, j in exprs(x, [x], 0) if h[j][0] in ('id', 'mem', 'idx', 'un')]
    for x in w:
        reads += [h[j] for h, j in exprs(x, [x], 0) if h[j] is not x and h[j][0] in ('id', 'mem', 'idx', 'un')]
        if e[0] != 'asg' or e[1] != '=':
            reads.append(x)
    return w, reads


def clash(a, b, loc, taken):
    """may lvalues a and b be the same storage?"""
    def cls(x):
        if x[0] == 'id':
            return 'reg' if x[1] in loc and x[1] not in taken and '[' not in str(loc[x[1]]) else 'glob' if x[1] not in loc else 'mem'
        return 'mem'
    ca, cb = cls(a), cls(b)
    if a == b:
        return True
    if 'reg' in (ca, cb):
        return False
    if a[0] == 'id' and b[0] == 'id':
        return False
    if a[0] == 'mem' and b[0] == 'mem' and a[2] == b[2]:
        return a[3] == b[3]
    if a[0] == 'mem' and b[0] == 'mem' and a[3] != b[3]:
        return False
    if a[0] == 'idx' and b[0] == 'idx' and a[1] == b[1] and a[2][0] == b[2][0] == 'num':
        return a[2][1] == b[2][1]
    if {a[0], b[0]} == {'id', 'mem'}:
        return False  # a named global scalar against a structure's member
    if a[0] == 'un' and a[1] not in ('*',) or b[0] == 'un' and b[1] not in ('*',):
        return False
    return True


def indep(s, t, loc, taken):
    a, b = simple(s, loc), simple(t, loc)
    if not a or not b:
        return False
    return not any(clash(x, y, loc, taken) for x in a[0] for y in b[0] + b[1]) and \
        not any(clash(x, y, loc, taken) for x in b[0] for y in a[1])


# ---- rewrites: each takes (root, info, rng) and returns True when it changed the tree
FLIP = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}
NEG = {'<': '>=', '>': '<=', '<=': '>', '>=': '<', '==': '!=', '!=': '=='}


def pick(root, rng, ok):
    c = [(h, j) for h, j in every(root) if ok(h[j])]
    return rng.choice(c) if c else None


def r_commute(root, inf, rng):
    p = pick(root, rng, lambda e: e[0] == 'bin' and e[1] in ('+', '*', '&', '|', '^', *FLIP) and not (effects(e[2]) and effects(e[3]))
             and not ((effects(e[2]) or effects(e[3])) and any(x[0] != 'num' for x in e[2:] if not effects(x))))
    if not p:
        return False
    e = p[0][p[1]]
    e[1], e[2], e[3] = FLIP.get(e[1], e[1]), e[3], e[2]
    return True


def r_assoc(root, inf, rng):
    def ok(e):
        return e[0] == 'bin' and e[1] in '+-*&|^' and not effects(e) and any(x[0] == 'bin' for x in e[2:]) and e[1] != '-' or \
            e[0] == 'bin' and e[1] == '-' and e[2][0] == 'bin' and e[2][1] in '+-' and not effects(e)
    p = pick(root, rng, ok)
    if not p:
        return False
    h, j = p
    _, op, a, b = h[j]
    if op == '-':  # (x + y) - b -> (x - b) + y; (x - y) - b -> x - b - y or x - (y + b)
        x, y = a[2], a[3]
        h[j] = ['bin', a[1], ['bin', '-', x, b], y] if a[1] == '+' or rng.random() < .5 else ['bin', '-', x, ['bin', '+', y, b]]
        return True
    if a[0] == 'bin' and a[1] == op:
        h[j] = ['bin', op, a[2], ['bin', op, a[3], b]] if rng.random() < .5 else ['bin', op, ['bin', op, a[2], b], a[3]]
        return True
    if b[0] == 'bin' and b[1] == op:
        h[j] = ['bin', op, ['bin', op, a, b[2]], b[3]]
        return True
    if op == '+' and a[0] == 'bin' and a[1] == '-':  # (x - y) + b
        h[j] = ['bin', '-', ['bin', '+', a[2], b], a[3]] if rng.random() < .5 else ['bin', '+', a[2], ['bin', '-', b, a[3]]]
        return True
    if op == '+' and b[0] == 'bin' and b[1] == '-':
        h[j] = ['bin', '-', ['bin', '+', a, b[2]], b[3]]
        return True
    return False


def num(e):
    return int(e[1], 0) if e[0] == 'num' and re.fullmatch(r'0[xX][0-9a-fA-F]+|\d+', e[1]) else None


def r_const(root, inf, rng):
    def ok(e):
        if e[0] != 'bin':
            return False
        a, b = inf.T.of(e[2], inf.loc), num(e[3])
        if b is None or a not in INTS:
            return False
        return e[1] in ('-', '+') or e[1] == '<<' and b < 31 or e[1] == '*' and b and b & b - 1 == 0 or \
            e[1] in ('<', '<=', '>', '>=') and 0 < b < 0x7fff0000 and 'unsigned' not in a
    p = pick(root, rng, ok)
    if not p:
        return False
    h, j = p
    _, op, a, _ = h[j]
    b = num(h[j][3])
    n = lambda v: ['num', hex(v) if v > 255 and v & 0xf == 0 else str(v)] if v >= 0 else ['un', '-', ['num', hex(-v) if -v > 255 and v & 0xf == 0 else str(-v)]]
    if op in '+-':
        h[j] = ['bin', '-' if op == '+' else '+', a, n(-b)]
    elif op == '<<':
        h[j] = ['bin', '*', a, n(1 << b)]
    elif op == '*':
        h[j] = ['bin', '<<', a, n(b.bit_length() - 1)] if b != 2 or rng.random() < .5 or effects(a) else ['bin', '+', a, copy.deepcopy(a)]
    else:
        h[j] = {'<': ['bin', '<=', a, n(b - 1)], '<=': ['bin', '<', a, n(b + 1)],
                '>': ['bin', '>=', a, n(b + 1)], '>=': ['bin', '>', a, n(b - 1)]}[op]
    return True


def r_asgop(root, inf, rng):
    p = pick(root, rng, lambda e: e[0] == 'asg' and not effects(e[2]) and (e[1] != '=' or e[3][0] == 'bin' and e[3][1] in '+-*&|^' and
             (e[3][2] == e[2] or e[3][1] != '-' and e[3][3] == e[2])))
    if not p:
        return False
    e = p[0][p[1]]
    if e[1] != '=':
        op = e[1][:-1]
        e[1], e[3] = '=', ['bin', op, copy.deepcopy(e[2]), e[3]] if op in ('-', '/', '%', '<<', '>>') or rng.random() < .5 or effects(e[3]) else \
            ['bin', op, e[3], copy.deepcopy(e[2])]
    else:
        b = e[3]
        e[1], e[3] = b[1] + '=', b[3] if b[2] == e[2] else b[2]
    return True


def r_index(root, inf, rng):
    def ok(e):
        return e[0] == 'idx' or e[0] == 'un' and e[1] == '*' and e[2][0] == 'bin' and e[2][1] == '+' or \
            e[0] == 'un' and e[1] == '&' and e[2][0] == 'idx' or e[0] == 'mem' and e[1] == '->' and e[2][0] != 'raw' or \
            e[0] == 'mem' and e[1] == '.' and e[2][0] == 'idx'
    p = pick(root, rng, ok)
    if not p:
        return False
    h, j = p
    e = h[j]
    if e[0] == 'idx':
        h[j] = ['un', '*', ['bin', '+', e[1], e[2]]]
    elif e[0] == 'mem' and e[1] == '.':
        h[j] = ['mem', '->', ['bin', '+', e[2][1], e[2][2]], e[3]]
    elif e[0] == 'mem':
        b = e[2]
        if b[0] == 'bin' and b[1] == '+':
            h[j] = ['mem', '.', ['idx', b[2], b[3]], e[3]]
        else:
            return False
    elif e[1] == '&':
        h[j] = ['bin', '+', e[2][1], e[2][2]]
    else:
        h[j] = ['idx', e[2][2], e[2][3]]
    return True


def negate(c):
    if c[0] == 'un' and c[1] == '!':
        return c[2]
    if c[0] == 'bin' and c[1] in NEG:
        return ['bin', NEG[c[1]], c[2], c[3]]
    if c[0] == 'bin' and c[1] in ('&&', '||'):
        return ['bin', '||' if c[1] == '&&' else '&&', negate(c[2]), negate(c[3])]
    return ['un', '!', c]


def r_zero(root, inf, rng):
    def ok(e):
        return e[0] == 'un' and e[1] == '!' or e[0] == 'bin' and e[1] in ('==', '!=') and num(e[3]) == 0
    c = [(h, j) for h, j in every(root) if ok(h[j]) and h[0] != 'asg']
    cond = [(s, 1 if s[0] != 'do' else 2) for s in allst(root) if s[0] in ('if', 'while', 'do')]
    c += [(h, j) for h, j in cond if h[j][0] in ('id', 'mem', 'idx', 'call')]
    if not c:
        return False
    h, j = rng.choice(c)
    e = h[j]
    if e[0] == 'un':
        h[j] = ['bin', '==', e[2], ['num', '0']]
    elif e[0] == 'bin':
        h[j] = ['un', '!', e[2]] if e[1] == '==' else ['bin', '!=', ['num', '0'], e[2]] if h[0] not in ('if', 'while', 'do') else e[2]
    else:
        h[j] = ['bin', '!=', e, ['num', '0']]
    return True


JUMPS = ('ret', 'jump')


def r_if(root, inf, rng):
    """swap the branches of an if or a ?:, or split && into nested ifs, || before a jump into two ifs, and back"""
    c = [('swap', s, 0) for s in allst(root) if s[0] == 'if' and s[3] is not None]
    c += [('tern', h, j) for h, j in every(root) if h[j][0] == 'tern']
    c += [('nest', s, 0) for s in allst(root) if s[0] == 'if' and s[3] is None and s[1][0] == 'bin' and s[1][1] == '&&']
    away = lambda s: s[0] == 'if' and s[3] is None and (inner(s[2]) or s[2])[0] in JUMPS
    c += [('or', l, k) for l in lists(root) for k, s in enumerate(l) if away(s) and s[1][0] == 'bin' and s[1][1] == '||']
    c += [('unor', l, k) for l in lists(root) for k in range(len(l) - 1) if away(l[k]) and away(l[k + 1]) and l[k][2] == l[k + 1][2]]
    c += [('join', s, 0) for s in allst(root) if s[0] == 'if' and s[3] is None and inner(s[2]) and inner(s[2])[0] == 'if' and inner(s[2])[3] is None]
    if not c:
        return False
    w, h, j = rng.choice(c)
    if w == 'swap':
        h[1], h[2], h[3] = negate(h[1]), h[3], h[2]
    elif w == 'tern':
        e = h[j]
        e[1], e[2], e[3] = negate(e[1]), e[3], e[2]
    elif w == 'or':  # if (a || b) return;  ->  if (a) return; if (b) return;
        s = h[j]
        h[j:j + 1] = [['if', s[1][2], s[2], None], ['if', s[1][3], copy.deepcopy(s[2]), None]]
    elif w == 'unor':
        h[j:j + 2] = [['if', ['bin', '||', h[j][1], h[j + 1][1]], h[j][2], None]]
    elif w == 'nest':
        h[1], h[2] = h[1][2], ['if', h[1][3], h[2], None]
    else:
        i = inner(h[2])
        h[1], h[2] = ['bin', '&&', h[1], i[1]], i[2]
    return True


def inner(s):
    if s[0] == 'if':
        return s
    if s[0] == 'block':
        b = [x for x in s[1] if x[0] not in ('blank', 'note')]
        return b[0] if len(b) == 1 else None
    return None


def r_ternif(root, inf, rng):
    """x = c ? a : b;  <->  if (c) x = a; else x = b;"""
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            if s[0] == 'expr' and s[1][0] == 'asg' and s[1][3][0] == 'tern' and not effects(s[1][2]):
                c.append((l, i))
            if s[0] == 'if' and s[3] is not None:
                a, b = (x if x[0] == 'expr' else inner(x) for x in s[2:4])
                if a and b and a[0] == b[0] == 'expr' and a[1][0] == b[1][0] == 'asg' and a[1][:3] == b[1][:3] and not effects(a[1][2]):
                    c.append((l, i))
    if not c:
        return False
    l, i = rng.choice(c)
    s = l[i]
    if s[0] == 'expr':
        _, op, x, t = s[1]
        l[i] = ['if', t[1], ['expr', ['asg', op, x, t[2]]], ['expr', ['asg', op, copy.deepcopy(x), t[3]]]]
    else:
        a, b = (x if x[0] == 'expr' else inner(x) for x in s[2:4])
        l[i] = ['expr', ['asg', a[1][1], a[1][2], ['tern', s[1], a[1][3], b[1][3]]]]
    return True


def r_return(root, inf, rng):
    """if (c) return; rest  <->  if (!c) { rest }  at the end of a void function or, with continue, of a loop"""
    c = []
    ends = [(root[1], 'ret')] if inf.void else []
    for s in allst(root):
        if s[0] in ('while', 'for', 'do'):
            b = s[{'while': 2, 'for': 4, 'do': 1}[s[0]]]
            if b[0] == 'block':
                ends.append((b[1], 'jump'))
    for l, kind in ends:
        for i, s in enumerate(l):
            if s[0] == 'if' and s[3] is None:
                x = s[2] if s[2][0] != 'block' else inner(s[2])
                rest = l[i + 1:]
                if x and (x == ['ret', None] and kind == 'ret' or x == ['jump', 'continue'] and kind == 'jump') and rest and \
                        not any(y[0] in ('decl', 'label', 'case') for y in rest):
                    c.append((l, i, 'in', kind))
                if i == len(l) - 1 and s[2][0] == 'block' and not any(y[0] == 'decl' for y in s[2][1]):
                    c.append((l, i, 'out', kind))
    if not c:
        return False
    l, i, w, kind = rng.choice(c)
    if w == 'in':
        l[i:] = [['if', negate(l[i][1]), ['block', [y for y in l[i + 1:]]], None]]
    else:
        b = l[i][2][1]
        l[i:] = [['if', negate(l[i][1]), ['ret', None] if kind == 'ret' else ['jump', 'continue'], None]] + b
    return True


def r_swapst(root, inf, rng):
    c = []
    for l in lists(root):
        for i in range(len(l) - 1):
            if indep(l[i], l[i + 1], inf.loc, inf.taken) and (l[i][0] == 'decl') == (l[i + 1][0] == 'decl'):
                c.append((l, i))
    if not c:
        return False
    l, i = rng.choice(c)
    x = l.pop(i)
    j = i + 1
    while j < len(l) and rng.random() < .4 and indep(x, l[j], inf.loc, inf.taken) and (x[0] == 'decl') == (l[j][0] == 'decl'):
        j += 1
    l.insert(j, x)
    return True


def r_decls(root, inf, rng):
    """order of plain declarations, and joined or split ones"""
    c = []
    for l in lists(root):
        d = [i for i, s in enumerate(l) if s[0] == 'decl' and all(x[2] is None for x in s[2])]
        if d:
            c.append((l, d))
    if not c:
        return False
    l, d = rng.choice(c)
    w = rng.random()
    if w < .4:
        s = l[rng.choice(d)]
        if len(s[2]) > 1:
            i = rng.randrange(len(s[2]))
            s[2].insert(rng.randrange(len(s[2])), s[2].pop(i))
            return True
    if w < .7 and len(d) > 1:
        a, b = rng.sample(d, 2)
        l[a], l[b] = l[b], l[a]
        return True
    i = rng.choice(d)
    if len(l[i][2]) > 1:
        x = l[i][2].pop(rng.randrange(len(l[i][2])))
        l.insert(rng.choice(d), ['decl', l[i][1], [x]])
        return True
    return False


def r_shuffle(root, inf, rng):
    """every plain declaration of a block on its own line, in a random order (which operand of + and *
    comes first follows the order the locals were declared in)"""
    c = [l for l in lists(root) if sum(len(s[2]) for s in l if s[0] == 'decl' and all(d[2] is None for d in s[2])) > 1]
    if not c:
        return False
    l = rng.choice(c)
    d = [['decl', s[1], [x]] for s in l if s[0] == 'decl' and all(q[2] is None for q in s[2]) for x in s[2]]
    at = next(i for i, s in enumerate(l) if s[0] == 'decl' and all(q[2] is None for q in s[2]))
    rng.shuffle(d)
    l[:] = [s for s in l if not (s[0] == 'decl' and all(q[2] is None for q in s[2]))]
    l[at:at] = d
    return True


def r_hoist(root, inf, rng):
    """move an inner block's plain declaration to the top of the function when the name is used once as a local"""
    c = []
    for l in lists(root):
        if l is root[1]:
            continue
        for s in l:
            if s[0] == 'decl' and 'static' not in s[1] and 'extern' not in s[1]:
                for k, d in enumerate(s[2]):
                    if '[' not in d[0] and '(' not in d[0] and d[2] is None and \
                            sum(1 for q in allst(root) if q[0] == 'decl' for x in q[2] if x[1] == d[1]) == 1 and d[1] not in inf.params:
                        c.append((l, s, k))
    if not c:
        return False
    l, s, k = rng.choice(c)
    d = s[2].pop(k)
    if not s[2]:
        l[:] = [x for x in l if x is not s]
    root[1].insert(0, ['decl', s[1], [d]])
    return True


def r_declinit(root, inf, rng):
    """int x = e;  ->  int x; ... x = e;  after the declarations, and back"""
    c = []
    for l in lists(root):
        n = sum(1 for s in l if s[0] == 'decl')
        head = 0
        while head < len(l) and l[head][0] in ('decl', 'blank', 'note'):
            head += 1
        for i in range(head):
            if l[i][0] == 'decl' and len(l[i][2]) == 1 and l[i][2][0][2] is not None and l[i][2][0][2][0] != 'raw' and 'static' not in l[i][1] and \
                    'const' not in l[i][1] and '[' not in l[i][2][0][0]:
                later = [d for s in l[i + 1:head] if s[0] == 'decl' for d in s[2] if d[2] is not None]
                if not later:
                    c.append((l, i, head, 'split'))
        if head < len(l) and l[head][0] == 'expr' and l[head][1][0] == 'asg' and l[head][1][1] == '=' and l[head][1][2][0] == 'id':
            v = l[head][1][2][1]
            for i in range(head):
                if l[i][0] == 'decl' and any(d[1] == v and d[2] is None and '[' not in d[0] for d in l[i][2]):
                    c.append((l, i, head, 'join'))
    if not c:
        return False
    l, i, head, w = rng.choice(c)
    if w == 'split':
        d = l[i][2][0]
        l.insert(head, ['expr', ['asg', '=', ['id', d[1]], d[2]]])
        d[2] = None
    else:
        s = l.pop(head)
        v = s[1][2][1]
        k = next(k for k, d in enumerate(l[i][2]) if d[1] == v)
        d = l[i][2].pop(k)
        d[2] = s[1][3]
        t = l[i][1]
        at = max([k for k in range(head) if l[k][0] == 'decl']) + 1
        l.insert(at, ['decl', t, [d]])
        if not l[i][2]:
            l.pop(i)
    return True


def r_long(root, inf, rng):
    c = [s for s in allst(root) if s[0] == 'decl' and s[1] in ('int', 'long', 'unsigned int', 'unsigned long')]
    if not c:
        return False
    s = rng.choice(c)
    if len(s[2]) > 1 and rng.random() < .7:  # one variable only
        d = s[2].pop(rng.randrange(len(s[2])))
        for l in lists(root):
            for i, x in enumerate(l):
                if x is s:
                    l.insert(i + 1, ['decl', s[1].replace('int', '#').replace('long', 'int').replace('#', 'long'), [d]])
                    return True
    s[1] = s[1].replace('int', '#').replace('long', 'int').replace('#', 'long')
    return True


def fresh(root, inf, base):
    have = ids_st(root) | set(inf.loc) | set(inf.T.glob)
    k = 1
    while f'{base}{k}' in have:
        k += 1
    return f'{base}{k}'


def top_decl(root, decl):
    l = root[1]
    i = 0
    while i < len(l) and l[i][0] == 'decl':
        i += 1
    l.insert(i, decl)


def r_temp(root, inf, rng, loc=False):
    """compute a part of a statement into a new variable just before it (loc: locals count as a part too)"""
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            hs = [(h, j) for h, j in holders(s)] if s[0] in ('expr', 'if', 'switch', 'ret') else []
            for h, j in hs:
                e = h[j]
                pre = e
                if s[0] == 'expr' and e[0] == 'asg':
                    if effects(e[2]):
                        continue
                calls = [x for a, b in exprs(e, h, j) for x in [a[b]] if x[0] in ('call', 'asg', 'post') or x[0] == 'un' and x[1] in ('++', '--')]
                if s[0] == 'expr' and e[0] == 'asg':
                    calls = [x for x in calls if x is not e]
                if len(calls) > 1:
                    continue
                for a, b in always(e, h, j):
                    x = a[b]
                    if x[0] not in ('bin', 'mem', 'idx', 'tern', 'id', 'un', 'cast') or a is e and b == 2 and e[0] == 'asg' or effects(x):
                        continue
                    if calls and not (calls[0][0] == 'call' and any(y[t] is x for z in calls[0][2] for y, t in exprs(z, calls[0][2], [q is z for q in calls[0][2]].index(True)))):
                        continue
                    if x[0] == 'id' and x[1] not in inf.T.glob and not (loc and x[1] in inf.loc) or x[0] == 'un' and x[1] == '&' or a[0] == 'un' and a[1] == '&' or lhs_part(e, x):
                        continue
                    t = inf.T.of(x, inf.loc)
                    t = 'int' if t in ('short', 'char', 'unsigned short', 'unsigned char') and rng.random() < .5 else t
                    if t in INTS or t and t.endswith('*') and not t.endswith('**') and '(' not in t:
                        c.append((l, i, a, b, t))
    if not c:
        return False
    l, i, a, b, t = rng.choice(c)
    v = fresh(root, inf, 't')
    base, stars = re.match(r'(.*?)\s*(\**)$', t).groups()
    s = ['expr', ['asg', '=', ['id', v], a[b]]]
    a[b] = ['id', v]
    l.insert(i, s)
    top_decl(root, ['decl', base, [[stars + v, v, None]]])
    inf.loc[v] = t
    return l, next(k for k, z in enumerate(l) if z is s)  # the declaration may have moved it


def lhs_part(e, x):
    return e[0] == 'asg' and any(h[j] is x for h, j in exprs(e[2], [e[2]], 0)) and x is e[2]


def always(e, h, j):
    """subexpressions evaluated whenever e is"""
    yield h, j
    k = e[0]
    if k == 'bin' and e[1] in ('&&', '||', ','):
        yield from always(e[2], e, 2)
        return
    if k == 'tern':
        yield from always(e[1], e, 1)
        return
    for q in {'bin': (2, 3), 'un': (2,), 'post': (2,), 'cast': (2,), 'idx': (1, 2), 'mem': (2,), 'asg': (2, 3)}.get(k, ()):
        yield from always(e[q], e, q)
    if k == 'call':
        for q in range(len(e[2])):
            yield from always(e[2][q], e[2], q)


def r_untemp(root, inf, rng):
    """v = e; use(v);  ->  use(e);  when v is used nowhere else"""
    n = {}
    for h, j in every(root):
        if h[j][0] == 'id':
            n[h[j][1]] = n.get(h[j][1], 0) + 1
    c = []
    for l in lists(root):
        for i in range(len(l) - 1):
            s, t = l[i], l[i + 1]
            if s[0] == 'expr' and s[1][0] == 'asg' and s[1][1] == '=' and s[1][2][0] == 'id' and s[1][2][1] in inf.loc and \
                    n.get(s[1][2][1]) == 2 and s[1][2][1] not in inf.params and s[1][2][1] not in inf.taken and not effects(s[1][3]) and \
                    t[0] in ('expr', 'if', 'switch', 'ret'):
                for h, j in holders(t):
                    for a, b in always(h[j], h, j):
                        if a[b] == s[1][2] and not (a[0] == 'asg' and b == 2) and sum(1 for p, q in exprs(h[j], h, j) if p[q][0] in ('call', 'post')) <= (1 if h[j][0] == 'call' else 0):
                            c.append((l, i, a, b))
    if not c:
        return False
    l, i, a, b = rng.choice(c)
    v = l[i][1][2][1]
    if inf.T.wide(inf.loc[v]) and inf.T.wide(inf.T.of(l[i][1][3], inf.loc)) != inf.T.wide(inf.loc[v]):
        return False  # the variable's type did something
    if inf.loc[v] in ('char', 'short', 'unsigned char', 'unsigned short') and inf.T.of(l[i][1][3], inf.loc) != inf.loc[v]:
        return False
    a[b] = l[i][1][3]
    l.pop(i)
    for k in lists(root):
        for q, s in enumerate(k):
            if s[0] == 'decl':
                s[2] = [d for d in s[2] if d[1] != v]
        k[:] = [s for s in k if s[0] != 'decl' or s[2]]
    return True


def r_loopvar(root, inf, rng):
    """give a for loop its own counter when every use of the counter is in for loops that set it"""
    loops = [s for s in allst(root) if s[0] == 'for' and s[1] and s[1][0] == 'asg' and s[1][2][0] == 'id' and s[1][2][1] in inf.loc]
    c = []
    for s in loops:
        v = s[1][2][1]
        same = [x for x in loops if x[1][2][1] == v]
        if len(same) < 2 or v in inf.taken or v in inf.params or any(y is not x and any(z is y for z in allst(x)) for x in same for y in same):
            continue
        inside = sum(count(x, v) for x in same)
        if inside == sum(1 for h, j in every(root) if h[j] == ['id', v]):
            c.append((s, v))
    if not c:
        return False
    s, v = rng.choice(c)
    w = fresh(root, inf, v)
    for x in allst(s):
        for h, j in holders(x):
            for a, b in exprs(h[j], h, j):
                if a[b] == ['id', v]:
                    a[b] = ['id', w]
    inf.loc[w] = inf.loc[v]
    base, stars = re.match(r'(.*?)\s*(\**)$', inf.loc[v]).groups()
    top_decl(root, ['decl', base, [[stars + w, w, None]]])
    return True


def count(s, v):
    return sum(1 for x in allst(s) for h, j in holders(x) for a, b in exprs(h[j], h, j) if a[b] == ['id', v])


def r_for(root, inf, rng):
    """for <-> while, and the order in a for's header"""
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            if s[0] == 'for':
                for q in (1, 3):
                    if s[q] and s[q][0] == 'bin' and s[q][1] == ',' and indep(['expr', s[q][2]], ['expr', s[q][3]], inf.loc, inf.taken):
                        c.append(('head', l, i, q))
                if s[2] and not any(x == ['jump', 'continue'] for x in allst(s[4])) and not any(x[0] == 'decl' for x in (s[4][1] if s[4][0] == 'block' else [])):
                    c.append(('while', l, i, 0))
                if s[1]:
                    c.append(('init', l, i, 0))
    if not c:
        return False
    w, l, i, q = rng.choice(c)
    s = l[i]
    if w == 'head':
        s[q][2], s[q][3] = s[q][3], s[q][2]
    elif w == 'init':
        l.insert(i, ['expr', s[1]])
        s[1] = None
    else:
        b = s[4][1] if s[4][0] == 'block' else [s[4]]
        l[i:i + 1] = ([['expr', s[1]]] if s[1] else []) + [['while', s[2], ['block', b + ([['expr', s[3]]] if s[3] else [])]]]
    return True


def writes(sts, names):
    """does any of the statements set one of the names?"""
    for q in sts:
        for h, j in ((h, j) for x in allst(q) for a, b in holders(x) for h, j in exprs(a[b], a, b)):
            e = h[j]
            t = e[2] if e[0] in ('asg', 'post') or e[0] == 'un' and e[1] in ('++', '--', '&') else None
            if t is not None and t[0] == 'id' and t[1] in names:
                return True
    return False


def set_once(root, v):
    """how often v is assigned (declarations with a value count)"""
    n = sum(1 for x in allst(root) if x[0] == 'decl' for d in x[2] if d[1] == v and d[2] is not None)
    return n + sum(1 for h, j in every(root) if h[j][0] in ('asg', 'post') and h[j][2] == ['id', v] or
                   h[j][0] == 'un' and h[j][1] in ('++', '--', '&') and h[j][2] == ['id', v])


def r_ptr(root, inf, rng):
    """q = &a[i]; q->f  ->  a[i].f, for some or all of the uses; or the other way round"""
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            for v, e in ([(d[1], d[2]) for d in s[2] if d[2]] if s[0] == 'decl' else
                         [(s[1][2][1], s[1][3])] if s[0] == 'expr' and s[1][0] == 'asg' and s[1][1] == '=' and s[1][2][0] == 'id' else []):
                x = e[2] if e[0] == 'un' and e[1] == '&' and e[2][0] == 'idx' else ['idx', e[2], e[3]] if e[0] == 'bin' and e[1] == '+' else None
                if x is None or effects(x) or v not in inf.loc or not str(inf.loc[v]).endswith('*') or set_once(root, v) != 1 or \
                        writes(l[k + 1:], ids(x)):
                    continue
                uses = [(h, j) for t in l[k + 1:] for y in allst(t) for a, b in holders(y) for h, j in exprs(a[b], a, b)
                        if h[j][0] == 'mem' and h[j][1] == '->' and h[j][2] == ['id', v]]
                if uses:
                    c.append((x, uses))
    if c and rng.random() < .6:
        x, uses = rng.choice(c)
        pr = rng.choice((1, 1, .5, .15))
        n = 0
        for h, j in uses:
            if rng.random() < pr:
                h[j] = ['mem', '.', copy.deepcopy(x), h[j][3]]
                n += 1
        return n > 0
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            for a, b in holders(s):
                for h, j in always(a[b], a, b):
                    e = h[j]
                    if e[0] == 'mem' and e[1] == '.' and e[2][0] == 'idx' and not effects(e[2]) and s[0] != 'for' and s[0] != 'while' and s[0] != 'do':
                        t = inf.T.of(e[2], inf.loc)
                        if t and '*' not in t and '[' not in t and not writes(l[k:], ids(e[2])) and not (s[0] == 'decl'):
                            c.append((l, k, e[2], t))
    if not c:
        return False
    l, k, x, t = rng.choice(c)
    x = copy.deepcopy(x)
    v = fresh(root, inf, 'q')
    n = 0
    for q in l[k:]:
        for y in allst(q):
            for a, b in holders(y):
                for h, j in list(exprs(a[b], a, b)):
                    if h[j][0] == 'mem' and h[j][1] == '.' and h[j][2] == x and rng.random() < .9:
                        h[j] = ['mem', '->', ['id', v], h[j][3]]
                        n += 1
    if not n:
        return False
    l.insert(k, ['expr', ['asg', '=', ['id', v], ['un', '&', x]]])
    top_decl(root, ['decl', t, [['*' + v, v, None]]])
    return True


# ---- levers from the hand matches of 2026-12-26 (MATCHING.md section 5)
def hidden(root):
    """a macro call may use locals the tree does not show"""
    mine = {d[1] for s in allst(root) if s[0] == 'decl' for d in s[2]}
    return any(h[j][0] == 'raw' and mine & set(re.findall(r'\w+', h[j][1])) or
               h[j][0] == 'call' and h[j][1][0] == 'id' and h[j][1][1].isupper() for h, j in every(root)) or \
        any(s[0] == 'label' for s in allst(root))


def sets(l, k):
    """(name, op, value) when statement k of l sets a plain variable"""
    s = l[k]
    if s[0] == 'decl' and len(s[2]) == 1 and s[2][0][2] is not None and s[2][0][2][0] != 'raw' and '[' not in s[2][0][0] and \
            'static' not in s[1] and 'extern' not in s[1]:
        return s[2][0][1], '=', s[2][0][2]
    if s[0] == 'expr' and s[1][0] == 'asg' and s[1][2][0] == 'id':
        return s[1][2][1], s[1][1], s[1][3]
    return None


def undeclare(root, v):
    for k in lists(root):
        for s in k:
            if s[0] == 'decl':
                s[2] = [d for d in s[2] if d[1] != v]
        k[:] = [s for s in k if s[0] != 'decl' or s[2]]


def rename(sts, v, w):
    for q in sts:
        for x in allst(q):
            for h, j in holders(x):
                for a, b in list(exprs(h[j], h, j)):
                    if a[b] == ['id', v]:
                        a[b] = ['id', w]


def path(root, l):
    """the statements round list l, outermost first: (list, index of the statement that holds l)"""
    def go(node, acc):
        if node[0] == 'block' and node[1] is l:
            return acc
        for h, j in subs(node):
            r = go(h[j], acc + [(h, j)])
            if r is not None:
                return r
        return None
    return go(root, [])


def in_loop(root, l):
    return any(h[0] in ('for', 'while', 'do') for h, j in path(root, l) or [] if isinstance(h[0], str))


def later(root, l, k):
    """statements that can run after statement k of l, when no loop is round l"""
    r = list(l[k + 1:])
    for h, j in path(root, l) or []:
        if not isinstance(h[0], str):  # an index into a statement list
            r += h[j + 1:]
    return r


def loads(e, inf):
    """does e read memory (not: take an address, name an array)?"""
    k = e[0]
    if k == 'id':
        return not str(inf.loc.get(e[1]) or inf.T.glob.get(e[1], '')).endswith(']') and (e[1] not in inf.loc or e[1] in inf.taken)
    if k == 'un' and e[1] == '&':
        x = e[2]
        while x[0] == 'mem' and x[1] == '.':
            x = x[2]
        return loads(x[1], inf) or loads(x[2], inf) if x[0] == 'idx' else loads(x[2], inf) if x[0] == 'mem' else False
    if k in ('mem', 'idx') or k == 'un' and e[1] == '*':
        return True
    return any(loads(e[j], inf) for j in {'bin': (2, 3), 'un': (2,), 'cast': (2,), 'tern': (1, 2, 3)}.get(k, ()))


def quiet(s):
    """no store and no call anywhere in s"""
    return not any(effects(h[j]) for x in allst(s) for h, j in holders(x))


def signed(e, v, a, b, inf):
    """e in the place of v at a[b]: with a cast when the sign differs, unless the other operand gives the same result without"""
    t = inf.loc[v]
    if not inf.T.wide(t) or inf.T.wide(inf.T.of(e, inf.loc)) == inf.T.wide(t):
        return e
    if inf.T.wide(t) == 'unsigned int' and a[0] == 'bin' and a[1] in ('+', '-', '*', '&', '|', '^', '==', '!=') and \
            inf.T.wide(inf.T.of(a[5 - b], inf.loc)) == 'unsigned int':
        return e
    return ['cast', 'unsigned int' if inf.T.wide(t) == 'unsigned int' else 'int', e]


def window(l, k, reads, inf):
    """indexes from k on of the plain statements that see what `reads` hold at k (the last may write one of them)"""
    for q in range(k, len(l)):
        z = simple(l[q], inf.loc)
        if not z:
            return
        yield q
        if any(clash(w, x, inf.loc, inf.taken) for w in z[0] for x in reads):
            return


def rhs(s):
    """(holder, index) of what a plain statement assigns"""
    if s[0] == 'decl':
        return s[2][0], 2
    e = s[1]
    if e[0] != 'asg':
        return None
    while e[3][0] == 'asg':
        e = e[3]
    return e, 3


def r_cache(root, inf, rng):
    """a = e; b = c + e;  ->  t = e; a = t; b = c + t;  one local for what several statements read (mem_init)"""
    c = []
    for l in lists(root):
        for k in range(len(l)):
            if l[k][0] != 'expr' or not simple(l[k], inf.loc) or not rhs(l[k]):
                continue
            h, j = rhs(l[k])
            for a, b in always(h[j], h, j):
                x = a[b]
                if x[0] not in ('id', 'mem', 'idx', 'bin', 'cast') or x[0] == 'id' and x[1] not in inf.T.glob or a[0] == 'un' and a[1] == '&':
                    continue
                t = inf.T.of(x, inf.loc)
                if t not in INTS and not (t and t.endswith('*') and not t.endswith('**') and '(' not in t):
                    continue
                reads = [g[i] for g, i in exprs(x, [x], 0) if g[i][0] in ('id', 'mem', 'idx', 'un')]
                use = [(g, i) for q in window(l, k, reads, inf) if rhs(l[q]) for r in [rhs(l[q])] for g, i in exprs(r[0][r[1]], *r)
                       if g[i] == x and not (g[0] == 'un' and g[1] == '&')]
                if len(use) > 1:
                    c.append((l, k, x, t, use))
    if not c:
        return False
    l, k, x, t, use = rng.choice(c)
    v = fresh(root, inf, 't')
    x = copy.deepcopy(x)
    for g, i in use:
        if g[i] == x:
            g[i] = ['id', v]
    l.insert(k, ['expr', ['asg', '=', ['id', v], x]])
    base, stars = re.match(r'(.*?)\s*(\**)$', t).groups()
    top_decl(root, ['decl', base, [[stars + v, v, None]]])
    inf.loc[v] = t
    return True


def r_callvar(root, inf, rng):
    """if (f(x))  ->  int hit = f(x); if (hit)   (bullet_collide), and back"""
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            if s[0] in ('if', 'switch', 'ret', 'expr') and s[1] is not None:
                h, j = s, 1
                if s[0] == 'expr':
                    if s[1][0] != 'asg' or effects(s[1][2]):
                        continue
                    h, j = s[1], 3
                e = h[j]
                while e[0] == 'bin' and e[1] in ('&&', '||'):  # what is on the right comes later (obj_umbrella)
                    h, j, e = e, 2, e[2]
                for a, b in always(h[j], h, j):
                    x = a[b]
                    if x[0] == 'call' and x[1][0] == 'id' and not x[1][1].isupper() and sum(effects([*g[i]]) and g[i][0] in ('call', 'asg', 'post') for g, i in exprs(h[j], h, j)) == 1 and \
                            not (s[0] == 'expr' and a is h):
                        t = {'if': 'int', 'switch': 'int'}.get(s[0]) or 'int'
                        if before(h[j], x, inf):
                            c.append(('out', l, k, a, b, t))
            z = sets(l, k)
            n = l[k + 1] if k + 1 < len(l) else None
            if z and z[1] == '=' and z[2][0] == 'call' and z[0] in inf.loc and z[0] not in inf.taken and set_once(root, z[0]) == 1 and n and n[0] in ('if', 'switch') and \
                    count(root, z[0]) == 1 + (s[0] == 'expr'):
                u = [(a, b) for a, b in always(n[1], n, 1) if a[b] == ['id', z[0]]]
                if u and before(n[1], u[0][0][u[0][1]], inf) and not hidden(root):
                    c.append(('in', l, k, *u[0], z))
    if not c:
        return False
    w, l, k, a, b, t = rng.choice(c)
    if w == 'in':
        a[b] = t[2]
        l.pop(k)
        undeclare(root, t[0])
        return True
    v = fresh(root, inf, 'c')
    x, a[b] = a[b], ['id', v]
    if rng.random() < .5:
        l.insert(k, ['expr', ['asg', '=', ['id', v], x]])
        top_decl(root, ['decl', t, [[v, v, None]]])
    else:
        l[k:k + 1] = [['block', [['decl', t, [[v, v, x]]], l[k]]]]
    inf.loc[v] = t
    return True


def before(e, x, inf):
    """is nothing that a call could change read in e besides x?"""
    if e is x:
        return True
    if any(y is x for h, j in exprs(e, [e], 0) for y in [h[j]]):
        part = {'bin': e[2:4], 'un': e[2:3], 'cast': e[2:3], 'tern': e[1:4]}.get(e[0])
        return part is not None and all(before(y, x, inf) for y in part)
    return e[0] != 'call' and not loads(e, inf) and not effects(e)


def r_alias(root, inf, rng):
    """x = y; f(x)  ->  x = y; f(y)  and back, while neither changes"""
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            z = sets(l, k)
            if not z or z[1] != '=' or not simple(s, inf.loc):
                continue
            x, y = ['id', z[0]], z[2]
            if y[0] == 'cast' or y[0] not in ('id', 'mem', 'idx') or y == x or inf.T.of(x, inf.loc) is None or inf.T.of(x, inf.loc) != inf.T.of(y, inf.loc):
                continue
            reads = [x] + [g[i] for g, i in exprs(y, [y], 0) if g[i][0] in ('id', 'mem', 'idx', 'un')]
            if any(clash(x, r, inf.loc, inf.taken) for r in reads[1:]):
                continue
            for old, new in ((x, y), (y, x)):
                use = [(g, i) for q in window(l, k + 1, reads, inf) if rhs(l[q]) for r in [rhs(l[q])] for g, i in exprs(r[0][r[1]], *r)
                       if g[i] == old and not (g[0] == 'un' and g[1] == '&')]
                if use:
                    c.append((use, new))
    if not c:
        return False
    use, new = rng.choice(c)
    for g, i in use if rng.random() < .5 else [rng.choice(use)]:
        g[i] = copy.deepcopy(new)
    return True


def r_chain(root, inf, rng):
    """x = y = e  ->  y = x = e, or y = e; x = y;  and the last one back"""
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            if s[0] != 'expr' or not simple(s, inf.loc) or s[1][0] != 'asg' or s[1][1] != '=':
                continue
            e = s[1]
            same = lambda a, b: inf.T.of(a, inf.loc) is not None and inf.T.of(a, inf.loc) == inf.T.of(b, inf.loc) and not clash(a, b, inf.loc, inf.taken)  # noqa: E731
            if e[3][0] == 'asg' and e[3][1] == '=' and same(e[2], e[3][2]):
                c += [('turn', l, k), ('cut', l, k)]
            n = l[k + 1] if k + 1 < len(l) else None
            if n and n[0] == 'expr' and n[1][0] == 'asg' and n[1][1] == '=' and n[1][3] == e[2] and simple(n, inf.loc) and same(n[1][2], e[2]):
                c.append(('join', l, k))
    if not c:
        return False
    w, l, k = rng.choice(c)
    e = l[k][1]
    if w == 'turn':
        e[2], e[3][2] = e[3][2], e[2]
    elif w == 'cut':
        l[k:k + 1] = [['expr', e[3]], ['expr', ['asg', '=', e[2], copy.deepcopy(e[3][2])]]]
    else:
        l[k:k + 2] = [['expr', ['asg', '=', l[k + 1][1][2], e]]]
    return True


def r_byte(root, inf, rng):
    """((unsigned char *)&c)[2]  <->  (c >> 16) & 0xff, for a 32-bit c"""
    def ok(e):
        if e[0] == 'idx' and num(e[2]) in (0, 1, 2, 3) and e[1][0] == 'cast' and e[1][1].replace(' ', '') == 'unsignedchar*' and e[1][2][0] == 'un' and e[1][2][1] == '&':
            return inf.T.of(e[1][2][2], inf.loc) in ('int', 'long', 'unsigned int', 'DWORD')
        if e[0] == 'bin' and e[1] == '&' and num(e[3]) == 0xff:
            x = e[2][2] if e[2][0] == 'bin' and e[2][1] == '>>' and num(e[2][3]) in (8, 16, 24) else e[2]
            return x[0] in ('id', 'mem', 'idx') and not effects(x) and inf.T.of(x, inf.loc) in ('int', 'long', 'unsigned int', 'DWORD') and \
                (x[0] != 'id' or x[1] not in inf.params)
        return False
    p = pick(root, rng, ok)
    if not p or p[0][0] == 'un' and p[0][1] == '&' or p[0][0] in ('asg', 'post') and p[1] == 2:
        return False
    h, j = p
    e = h[j]
    if e[0] == 'idx':
        k = num(e[2]) * 8
        x = e[1][2][2]
        h[j] = ['bin', '&', ['bin', '>>', x, ['num', str(k)]] if k else x, ['num', '0xff']]
    else:
        k = num(e[2][3]) if e[2][0] == 'bin' and e[2][1] == '>>' else 0
        x = e[2][2] if k else e[2]
        h[j] = ['idx', ['cast', 'unsigned char *', ['un', '&', x]], ['num', str(k // 8)]]
    return True


def r_inline(root, inf, rng):
    """v = e; f(v, v)  ->  f(e, e), for all uses or only some (what a listing seems to cache is often the compiler's work)"""
    if hidden(root):
        return False
    c = []
    for l in lists(root):
        for k in range(len(l)):
            z = sets(l, k)
            if not z or z[1] != '=' or z[0] not in inf.loc or z[0] in inf.taken or z[0] in inf.params or effects(z[2]) or set_once(root, z[0]) != 1:
                continue
            v, _, e = z
            t = inf.T.of(e, inf.loc)
            if t is None or t != inf.loc[v] and not (inf.T.wide(t) and inf.loc[v] in ('int', 'long', 'unsigned int')) and \
                    not (t.endswith('[]') and inf.loc[v].endswith('*')):
                continue
            use = [q for q in range(k + 1, len(l)) if count(l[q], v)]
            if not use or sum(count(l[q], v) for q in use) != count(root, v) - (l[k][0] == 'expr') or writes(l[k + 1:use[-1] + 1], ids(e) - {v}):
                continue
            if loads(e, inf):  # nothing may store or call in between; the last statement may store after its reads
                last = l[use[-1]]
                ok = all(quiet(q) for q in l[k + 1:use[-1]])
                ends = last[0] == 'expr' and last[1][0] == 'asg' and not effects(last[1][2]) and not effects(last[1][3])
                if not ok or not (quiet(last) or ends):
                    continue
            c.append((l, k, v, e, use))
    if not c:
        return False
    l, k, v, e, use = rng.choice(c)
    pr = rng.choice((1, 1, .5, .25))
    n = left = 0
    for q in use:
        for x in allst(l[q]):
            for h, j in holders(x):
                for a, b in list(exprs(h[j], h, j)):
                    if a[b] == ['id', v]:
                        if rng.random() < pr:
                            a[b] = signed(copy.deepcopy(e), v, a, b, inf)
                            n += 1
                        else:
                            left += 1
    if n and not left:
        l.pop(k)
        undeclare(root, v)
    return n > 0


def r_reuse(root, inf, rng):
    """v = u - e; ... v ...  ->  u -= e; ... u ...  when u is not used after that (two values in one stack slot)"""
    if hidden(root):
        return False
    c = []
    for v in inf.loc:
        if v in inf.params or v in inf.taken or inf.loc[v] not in ('int', 'unsigned int', 'long') and not inf.loc[v].endswith('*'):
            continue
        at = [(l, k) for l in lists(root) for k in range(len(l)) if (sets(l, k) or ('',))[0] == v and sets(l, k)[1] == '=']
        if not at:
            continue
        for u in {x for l, k in at for x in ids(sets(l, k)[2])}:
            if u == v or u not in inf.loc or inf.loc[u] != inf.loc[v] or u in inf.taken:
                continue
            own = 0
            for l, k in at:
                if in_loop(root, l) or effects(sets(l, k)[2]) or any(count(q, u) for q in later(root, l, k)):
                    break
                own += sum(count(q, v) for q in l[k:])
            else:
                if own == count(root, v):
                    c.append((u, v, at))
    if not c:
        return False
    u, v, at = rng.choice(c)
    for l, k in at:
        e = sets(l, k)[2]
        l[k] = ['expr', ['asg', '=', ['id', u], e]]
        rename(l[k:], v, u)
        a = l[k][1]
        if a[3][0] == 'bin' and a[3][2] == ['id', u] and a[3][1] in ('+', '-', '*', '/', '<<', '>>', '&', '|', '^'):
            a[1], a[3] = a[3][1] + '=', a[3][3]
    undeclare(root, v)
    return True


def r_split(root, inf, rng):
    """u = f(u); ... u ...  ->  v = f(u); ... v ...  a value with a register of its own is a variable of its own"""
    if hidden(root):
        return False
    c = []
    l = root[1]
    for k in range(len(l)):
        z = sets(l, k)
        if z and l[k][0] == 'expr' and z[0] in inf.loc and z[0] not in inf.taken and not effects(z[2]) and inf.loc[z[0]] != '?' and \
                '[' not in inf.loc[z[0]] and any(count(q, z[0]) for q in l[k + 1:]) and (z[0] in inf.params or any(count(q, z[0]) for q in l[:k]) or z[0] in ids(z[2])):
            c.append(k)
    if not c:
        return False
    k = rng.choice(c)
    u, op, e = sets(l, k)
    v = fresh(root, inf, u)
    rename(l[k + 1:], u, v)
    l[k] = ['expr', ['asg', '=', ['id', v], e if op == '=' else ['bin', op[:-1], ['id', u], e]]]
    base, stars = re.match(r'(.*?)\s*(\**)$', inf.loc[u]).groups()
    top_decl(root, ['decl', base, [[stars + v, v, None]]])
    return True


def r_oneblock(root, inf, rng):
    """a name declared alike in several inner blocks  ->  one variable of the function"""
    if hidden(root):
        return False
    d = {}
    for l in lists(root):
        for k, s in enumerate(l):
            if s[0] == 'decl' and 'static' not in s[1] and 'extern' not in s[1]:
                for x in s[2]:
                    d.setdefault(x[1], []).append((l, s, x))
    c = [v for v, q in d.items() if v not in inf.params and v not in inf.taken and all(l is not root[1] for l, _, _ in q) and
         len({(s[1], x[0]) for _, s, x in q}) == 1 and '[' not in q[0][2][0] and '(' not in q[0][2][0] and all(len(s[2]) == 1 or x[2] is None for _, s, x in q)]
    if not c:
        return False
    v = rng.choice(c)
    q = d[v]
    base, form = q[0][1][1], q[0][2][0]
    for l, s, x in q:
        k = next(i for i, y in enumerate(l) if y is s)
        if x[2] is not None:
            l[k] = ['expr', ['asg', '=', ['id', v], x[2]]]
        else:
            s[2] = [y for y in s[2] if y is not x]
            if not s[2]:
                l.pop(k)
    top_decl(root, ['decl', base, [[form, v, None]]])
    return True


def r_tofor(root, inf, rng):
    """steps at the end of a loop's body into the for header and back out; while -> for; the statement before it as its start"""
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            if s[0] not in ('for', 'while'):
                continue
            b = s[4] if s[0] == 'for' else s[2]
            if any(x == ['jump', 'continue'] for x in allst(b)):
                continue
            if b[0] == 'block' and len(b[1]) > 1 and simple(b[1][-1], inf.loc) and b[1][-1][0] == 'expr' and \
                    not ids(b[1][-1][1]) & {d[1] for x in b[1] if x[0] == 'decl' for d in x[2]}:
                c.append(('in', l, i))
            if s[0] == 'while':
                c.append(('for', l, i))
            elif s[3] and b[0] == 'block' and not ids(s[3]) & {d[1] for x in b[1] if x[0] == 'decl' for d in x[2]}:
                c.append(('out', l, i))
            if s[0] == 'for' and s[1] is None and i and l[i - 1][0] == 'expr' and simple(l[i - 1], inf.loc):
                c.append(('start', l, i))
    if not c:
        return False
    w, l, i = rng.choice(c)
    s = l[i]
    if w == 'start':
        s[1] = l.pop(i - 1)[1]
        return True
    if s[0] == 'while':
        s = l[i] = ['for', None, s[1], None, s[2]]
    b = s[4]
    if w == 'in':
        e = b[1].pop()[1]
        s[3] = ['bin', ',', e, s[3]] if s[3] else e
    elif w == 'out':
        e = s[3]
        if e[0] == 'bin' and e[1] == ',':
            s[3] = e[3]
            b[1].append(['expr', e[2]])
        else:
            s[3] = None
            b[1].append(['expr', e])
    return True


def r_countdown(root, inf, rng):
    """for (; n > 0; n--)  <->  while (n-- > 0), when n is used nowhere else after it"""
    if hidden(root):
        return False
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            if s[0] == 'for' and s[2] and s[3] and s[2][0] == 'bin' and s[2][1] in ('>', '!=') and num(s[2][3]) == 0 and s[2][2][0] == 'id':
                n = s[2][2][1]
                if s[2][1] == '>' and s[3] in (['post', '--', ['id', n]], ['un', '--', ['id', n]]):
                    c.append((l, i, n, 'while'))
            if s[0] == 'while' and s[1][0] == 'bin' and s[1][1] == '>' and num(s[1][3]) == 0 and s[1][2][0] == 'post' and s[1][2][1] == '--' and s[1][2][2][0] == 'id':
                c.append((l, i, s[1][2][2][1], 'for'))
    c = [(l, i, n, w) for l, i, n, w in c if n in inf.loc and n not in inf.taken and inf.loc[n] in ('int', 'long') and not in_loop(root, l) and
         not count(l[i][4] if l[i][0] == 'for' else l[i][2], n) and not any(count(q, n) for q in later(root, l, i))]
    if not c:
        return False
    l, i, n, w = rng.choice(c)
    s = l[i]
    if w == 'while':
        l[i:i + 1] = ([['expr', s[1]]] if s[1] else []) + [['while', ['bin', '>', ['post', '--', ['id', n]], ['num', '0']], s[4]]]
    else:
        l[i] = ['for', None, ['bin', '>', ['id', n], ['num', '0']], ['post', '--', ['id', n]], s[2]]
    return True


def r_unstep(root, inf, rng):
    """p = a; for (i = 0; ...; i++) { ... *p ...; p += n; }  ->  *(a + i * n): the compiler makes the stepped pointer itself"""
    if hidden(root):
        return False
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            if s[0] != 'for' or not s[1] or not s[3] or s[1][0] != 'asg' or s[1][1] != '=' or num(s[1][3]) != 0 or s[1][2][0] != 'id' or s[4][0] != 'block':
                continue
            n = s[1][2][1]
            if s[3] not in (['post', '++', ['id', n]], ['un', '++', ['id', n]]) or n not in inf.loc or n in inf.taken or writes([s[4]], {n}) or \
                    any(x[0] == 'jump' or x[0] == 'ret' for x in allst(s[4])):
                continue
            x = s[4][1][-1] if s[4][1] else None
            if not x or x[0] != 'expr':
                continue
            x = x[1]
            p, by = (x[2], ['num', '1']) if x[0] in ('post', 'un') and x[1] == '++' else (x[2], x[3]) if x[0] == 'asg' and x[1] == '+=' else (None, None)
            if not p or p[0] != 'id' or p[1] not in inf.loc or p[1] in inf.taken or effects(by) or loads(by, inf) or writes([s[4]], ids(by)):
                continue
            for k in range(i):
                z = sets(l, k)
                if z and z[0] == p[1] and z[1] == '=' and not effects(z[2]) and not loads(z[2], inf) and not writes(l[k + 1:i + 1], ids(z[2])) and set_once(root, p[1]) == 2 and \
                        not any(count(q, p[1]) for q in l[k + 1:i]) and count(root, p[1]) == count(s, p[1]) + (l[k][0] == 'expr'):
                    c.append((l, i, k, p[1], n, z[2], by))
    if not c:
        return False
    l, i, k, p, n, e, by = rng.choice(c)
    b = l[i][4][1]
    b.pop()
    at = ['bin', '+', e, ['id', n] if by == ['num', '1'] else ['bin', '*', ['id', n], by]]
    for x in allst(l[i]):
        for h, j in holders(x):
            for a, q in list(exprs(h[j], h, j)):
                if a[q] == ['id', p]:
                    a[q] = copy.deepcopy(at)
    l.pop(k)
    undeclare(root, p)
    return True


def ready(root, l, k, inf):
    """the variables that surely have a value before statement k of l"""
    r = set(inf.params)
    def add(sts):
        for s in sts:
            if s[0] == 'decl':
                r.update(d[1] for d in s[2] if d[2] is not None)
            elif s[0] == 'expr' and s[1] and s[1][0] == 'asg' and s[1][2][0] == 'id':
                r.add(s[1][2][1])
    add(l[:k])
    for h, j in path(root, l) or []:
        if not isinstance(h[0], str):
            add(h[:j])
        elif h[0] == 'for' and h[1]:
            add([['expr', h[1]]] if isinstance(h[1][0], str) and h[1][0] == 'asg' else [])
    return r


def r_ghost(root, inf, rng):
    """s;  ->  if (a > b) s; else s;   VC5 folds the branches and keeps a load, as after a value that the
    original computed and never used (obj_suction_tube), and back"""
    c = [(l, k) for l in lists(root) for k, s in enumerate(l) if s[0] == 'if' and s[3] and s[2] == s[3] and not effects(s[1])]
    if c and rng.random() < .3:
        l, k = rng.choice(c)
        l[k] = l[k][2]
        return True
    c = [(l, k) for l in lists(root) for k, s in enumerate(l) if s[0] == 'if' and not s[3] and not effects(s[1]) and s[2][0] == 'expr' and s[2][1] and
         s[2][1][:2] == ['asg', '='] and s[2][1][2][0] == 'id' and s[2][1][2][1].startswith('unused') and count(root, s[2][1][2][1]) == 1]
    if c and rng.random() < .3:
        l, k = rng.choice(c)
        undeclare(root, l.pop(k)[2][1][2][1])
        return True
    top = {d[1] for s in root[1] if s[0] == 'decl' for d in s[2]} | inf.params
    e = []
    for h, j in every(root):
        x = h[j]
        if x[0] in ('id', 'mem', 'idx') and not (h[0] == 'un' and h[1] == '&') and not (h[0] == 'asg' and h[2] is x) and x not in e and \
                not effects(x) and inf.T.of(x, inf.loc) in INTS and all(v in top or v not in inf.loc for v in ids(x)):
            e.append(x)
    at = [(l, k) for l in lists(root) for k, s in enumerate(l) if s[0] == 'expr' and s[1] is not None]
    a = [x for x in e if x[0] != 'id' or x[1] not in inf.loc]
    if len(e) < 2 or not a or not at:
        return False
    l, k = rng.choice(at)
    have = ready(root, l, k, inf)  # a local without a value would make it read just anywhere
    e = [x for x in e if all(v in have or v not in inf.loc for v in ids(x))]
    a = [x for x in a if x in e]
    if len(e) < 2 or not a:
        return False
    x = rng.choice(a)
    y = rng.choice([z for z in e if z != x])
    if rng.random() < .5:  # a value set on a condition and never used: gone, but it splits the block (obj_battery_holder)
        v = fresh(root, inf, 'unused')
        top_decl(root, ['decl', 'int', [[v, v, None]]])
        inf.loc[v] = 'int'
        l.insert(k + rng.randrange(2), ['if', ['bin', rng.choice(('<', '>')), copy.deepcopy(x), rng.choice((['num', '0'], copy.deepcopy(y)))], ['expr', ['asg', '=', ['id', v], ['num', '1']]], None])
        return True
    l[k] = ['if', ['bin', rng.choice(('<', '>')), copy.deepcopy(x), copy.deepcopy(y)], l[k], copy.deepcopy(l[k])]
    return True


def r_same(root, inf, rng):
    """v = x;  ->  if (x) v = x; else v = 0;   and back. VC5 merges the two late: no code is left, but x is no
    longer folded into its use and counts one use more (object_pre_update, sprite_draw_rotated)"""
    def isasg(s, v=None):
        return s and s[0] == 'expr' and s[1] and s[1][:2] == ['asg', '='] and s[1][2][0] == 'id' and (v is None or s[1][2][1] == v)
    c = [(l, k) for l in lists(root) for k, s in enumerate(l) if s[0] == 'if' and isasg(s[2]) and isasg(s[3], s[2][1][2][1]) and
         s[2][1][3] == s[1] and num(s[3][1][3]) == 0]
    if c and rng.random() < .4:
        l, k = rng.choice(c)
        l[k] = l[k][2]
        return True
    q = rng.random()
    if q < .25:  # a parameter that is never set, everywhere
        c = [v for v in sorted(inf.params) if inf.loc.get(v) in INTS and not any(
            h[j][0] in ('asg', 'post', 'un') and ['id', v] in h[j][2:] and (h[j][0] != 'asg' or h[j][2] == ['id', v]) and h[j][1] not in ('-', '~', '!', '*')
            for h, j in every(root))]
        if not c:
            return False
        x = rng.choice(c)
        v = fresh(root, inf, 't')
        for h, j in list(every(root)):
            if h[j] == ['id', x]:
                h[j] = ['id', v]
        n = next((i for i, s in enumerate(root[1]) if s[0] != 'decl'), len(root[1]))
        if any(d[2] is not None and v in ids(d[2]) for s in root[1][:n] for d in s[2]):  # used by an initialiser: too early for a statement
            for h, j in list(every(root)):
                if h[j] == ['id', v]:
                    h[j] = ['id', x]
            return False
        top_decl(root, ['decl', inf.loc[x], [[v, v, None]]])
        inf.loc[v] = inf.loc[x]
        n = next((i for i, s in enumerate(root[1]) if s[0] != 'decl'), len(root[1]))
        root[1].insert(n, ['expr', ['asg', '=', ['id', v], ['id', x]]])
        l, k = root[1], n
    elif q < .8:
        r = r_temp(root, inf, rng, True)
        if not r:
            return False
        l, k = r
    else:
        c = [(l, k) for l in lists(root) for k, s in enumerate(l) if isasg(s) and s[1][2][1] in inf.loc and not effects(s[1][3]) and s[1][3][0] != 'num' and
             (inf.loc[s[1][2][1]] in INTS or inf.loc[s[1][2][1]].endswith('*'))]
        if not c:
            return False
        l, k = rng.choice(c)
    s = l[k]
    x = s[1][3]
    l[k] = ['if', copy.deepcopy(x), s, ['expr', ['asg', '=', copy.deepcopy(s[1][2]), ['num', '0']]]]
    return True


def r_tail(root, inf, rng):
    """if (c) a; else b; s;  ->  if (c) { a; s; } else { b; s; }   and back. VC5 merges the two copies again, but
    late: the instructions of s are not moved past what follows (net_window_proc)"""
    def body(s):
        return s[1] if s[0] == 'block' else [s]

    def last(s):
        b = body(s)
        return b[-1] if b and b[-1][0] == 'expr' else None
    c = [('in', l, k) for l in lists(root) for k in range(len(l) - 1) if l[k][0] == 'if' and l[k + 1][0] == 'expr' and l[k + 1][1]]
    c += [('out', l, k) for l in lists(root) for k, s in enumerate(l) if s[0] == 'if' and s[3] and last(s[2]) and last(s[2]) == last(s[3]) and
          len(body(s[2])) > 1 and not any(x[0] == 'decl' for b in s[2:4] for x in body(b))]
    if not c:
        return False
    w, l, k = rng.choice(c)
    s = l[k]
    if w == 'in':
        x = l.pop(k + 1)
        s[2] = ['block', [*body(s[2]), x]]
        s[3] = ['block', [*body(s[3]), copy.deepcopy(x)]] if s[3] else copy.deepcopy(x)
    else:
        x = last(s[2])
        s[2], b = ['block', body(s[2])[:-1]], body(s[3])[:-1]
        s[3] = ['block', b] if b else None
        l.insert(k + 1, x)
    return True


def r_again(root, inf, rng):
    """v = x;  set a second time further down, to the same value: VC5 then keeps v in a register and no longer
    folds x into each use (display_close)"""
    if hidden(root):
        return False

    def table(x):  # &objects[n]: AGAIN_TABLES=1 takes it that no call moves the table
        return os.environ.get('AGAIN_TABLES') and x[:2] == ['un', '&'] and x[2][0] == 'idx' and x[2][1][0] == 'id' and not writes(root[1], {x[2][1][1]}) and not loads(x[2][2], inf)
    c = []
    for l in lists(root):
        if any(s[0] == 'case' for s in l):  # a jump to a later case would pass the first assignment
            continue
        for k, s in enumerate(l):
            d = [(z[1], z[2]) for z in s[2] if z[2] is not None] if s[0] == 'decl' and 'static' not in s[1] else \
                [(s[1][2][1], s[1][3])] if s[0] == 'expr' and s[1] and s[1][:2] == ['asg', '='] and s[1][2][0] == 'id' else []
            for v, x in d:
                if v not in inf.loc or inf.loc[v].endswith('[]') or x[0] in ('num', 'raw') or effects(x) or loads(x, inf) and not table(x) or v in ids(x) or set_once(root, v) != 1:
                    continue
                if writes(l[k + 1:], ids(x)) or in_loop(root, l) and any(writes(root[1], {i}) for i in ids(x)):
                    continue
                at = [(q, i) for q in lists(['block', l[k + 1:]])[1:] for i in range(len(q) + 1) if not any(z[0] == 'decl' for z in q[i:])]
                c += [(h, j, v, x) for z in allst(['block', l[k + 1:]]) if z[0] in ('if', 'while', 'do', 'for')
                      for h, j in subs(z) if h[j][0] == 'expr' and h[j][1] is not None]  # a body without braces
                c += [(q, i, v, x) for q, i in at] + [(l, i, v, x) for i in range(k + 2, len(l) + 1) if not any(z[0] == 'decl' for z in l[i:])]
    if not c:
        return False
    q, i, v, x = rng.choice(c)
    s = ['expr', ['asg', '=', ['id', v], copy.deepcopy(x)]]
    if isinstance(q[0], str):
        q[i] = ['block', [q[i], s] if rng.random() < .7 else [s, q[i]]]
    else:
        q.insert(i, s)
    return True


def r_direct(root, inf, rng):
    """one use of v, set to x and only to x, becomes x: *kind -> s->kind, while the other uses keep the pointer (display_close)"""
    if hidden(root):
        return False
    vals = {}
    for s in allst(root):
        if s[0] == 'decl':
            for d in s[2]:
                if d[2] is not None:
                    vals.setdefault(d[1], []).append(d[2])
    for h, j in every(root):
        e = h[j]
        if e[0] == 'asg' and e[2][0] == 'id':
            vals.setdefault(e[2][1], []).append(e[3] if e[1] == '=' else None)
        elif (e[0] == 'post' or e[0] == 'un' and e[1] in ('++', '--', '&')) and e[2][0] == 'id':
            vals.setdefault(e[2][1], []).append(None)
    c = []
    for l in lists(root):
        if any(s[0] == 'case' for s in l):
            continue
        for k in range(len(l)):
            for v, x in [(d[1], d[2]) for d in l[k][2]] if l[k][0] == 'decl' else [(l[k][1][2][1], l[k][1][3])] if isasg(l[k]) else []:
                if x is None or v not in inf.loc or inf.loc[v].endswith('[]') or v in inf.params or x[0] == 'raw' or effects(x) or loads(x, inf) or v in ids(x) or \
                        (inf.T.of(x, inf.loc) or '').replace(' ', '') != inf.loc[v].replace(' ', ''):  # an int read as unsigned is another value
                    continue
                if any(y != x for y in vals.get(v, [None])) or writes(l[k + 1:], ids(x)) or in_loop(root, l) and any(writes(root[1], {i}) for i in ids(x)):
                    continue
                for h, j in every(['block', l[k + 1:]]):
                    if h[j] == ['id', v] and not (h[0] == 'asg' and j == 2):
                        c.append((h, j, x))
    if not c:
        return False
    h, j, x = rng.choice(c)
    if x[0] == 'un' and x[1] == '&' and h[0] == 'mem' and h[1] == '->':
        h[1], h[j] = '.', copy.deepcopy(x[2])
    elif x[0] == 'un' and x[1] == '&' and h[0] == 'un' and h[1] == '*':
        h[:] = copy.deepcopy(x[2])
    else:
        h[j] = copy.deepcopy(x)
    return True


def isasg(s):
    return s[0] == 'expr' and s[1] and s[1][:2] == ['asg', '='] and s[1][2][0] == 'id'


def r_guard(root, inf, rng):
    """v = x; if (c) return;  <->  if (c) return; v = x;   for an x without loads or calls"""
    if hidden(root):
        return False
    c = []
    for l in lists(root):
        for k in range(len(l) - 1):
            for i, j in ((k, k + 1), (k + 1, k)):
                s, g = l[i], l[j]
                if not (isasg(s) and g[0] == 'if' and g[3] is None and (inner(g[2]) or g[2])[0] == 'ret' and not effects(g[1])):
                    continue
                v, x = s[1][2][1], s[1][3]
                if v not in inf.loc or v in inf.taken or v in ids_st(g) or effects(x) or loads(x, inf) or any(
                        y[0] == 'bin' and y[1] in ('/', '%') for a, b in exprs(x, [x], 0) for y in [a[b]]):
                    continue
                c.append((l, k))
    if not c:
        return False
    l, k = rng.choice(c)
    l[k], l[k + 1] = l[k + 1], l[k]
    return True


def r_select(root, inf, rng):
    """if (v < a) v = a; else if (v > b) v = b;  <->  v = v < a ? a : v > b ? b : v;  and into the next statement when that
    only stores v (persp_shade_build)"""
    def value(s, v):
        """the value v has after s, or None"""
        s = s and (s[1][0] if s[0] == 'block' and len(s[1]) == 1 else s)
        if s is None:
            return ['id', v]
        if isasg(s) and s[1][2][1] == v and not effects(s[1][3]):
            return copy.deepcopy(s[1][3])
        if s[0] == 'if' and not effects(s[1]):
            a, b = value(s[2], v), value(s[3], v)
            return a and b and ['tern', copy.deepcopy(s[1]), a, b]
        return None

    def first(s):
        s = s[1][0] if s[0] == 'block' and len(s[1]) == 1 else s
        return s[1][2][1] if isasg(s) else first(s[2]) if s[0] == 'if' else None
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            if s[0] == 'if':
                v = first(s)
                x = v in inf.loc and value(s, v)
                if x:
                    c.append(('to', l, k, x, v))
            elif isasg(s) and s[1][3][0] == 'tern' and s[1][2][1] in inf.loc and not effects(s[1][3]):
                c.append(('back', l, k, s[1][3], s[1][2][1]))
    if not c:
        return False
    w, l, k, x, v = rng.choice(c)
    if w == 'to':
        l[k] = ['expr', ['asg', '=', ['id', v], x]]
        n = l[k + 1] if k + 1 < len(l) else None
        if n and n[0] == 'expr' and n[1] and n[1][:2] == ['asg', '='] and n[1][3] == ['id', v] and v not in ids(n[1][2]) and not effects(n[1][2]) and \
                not in_loop(root, l) and not any(v in ids_st(z) for z in later(root, l, k + 1)) and rng.random() < .5:
            n[1][3] = x
            l.pop(k)
        elif n and n[0] == 'expr' and n[1] and n[1][:2] == ['asg', '='] and n[1][3] == ['id', v] and v not in ids(n[1][2]) and not effects(n[1][2]) and \
                any(z[0] == 'decl' and any(d[1] == v for d in z[2]) for z in l) and not any(v in ids_st(z) for z in l[k + 2:]) and rng.random() < .5:
            n[1][3] = x  # v lives in this block only, and ends here
            l.pop(k)
        return True

    def back(x):
        if x == ['id', v]:
            return None
        if x[0] == 'tern':
            return ['if', x[1], back(x[2]) or ['block', []], back(x[3])]
        return ['expr', ['asg', '=', ['id', v], x]]
    l[k] = back(x)
    return True


def r_member(root, inf, rng):
    """a[i].f[j] .. a[i].f[k]  ->  t = a[i].f; t[j] .. t[k];  one pointer to an array inside a struct, for the rest of the block
    (level_load)"""
    def fixed(x):
        """is the address x the same as long as the locals in it are?"""
        if x[0] == 'id':
            t = inf.T.of(x, inf.loc)
            return x[1] in inf.loc or bool(t) and (t.endswith('[]') or '*' not in t and t not in INTS)
        if x[0] == 'num':
            return True
        if x[0] == 'mem':
            return fixed(x[2]) and (x[1] == '.' or x[2][0] == 'id' and x[2][1] in inf.loc)
        if x[0] == 'idx':
            t = inf.T.of(x[1], inf.loc)
            return bool(t) and (t.endswith('[]') or x[1][0] == 'id' and x[1][1] in inf.loc) and fixed(x[1]) and fixed(x[2])
        return x[0] == 'bin' and fixed(x[2]) and fixed(x[3])

    def uses(l, k, x):
        return [(h, j) for t in l[k:] for y in allst(t) for a, b in holders(y) for h, j in exprs(a[b], a, b) if h[0] == 'idx' and j == 1 and h[1] == x]
    c = []
    for l in lists(root):
        for k, s in enumerate(l):
            if s[0] not in ('expr', 'if', 'for', 'while', 'do') or any(y[0] not in ('expr', 'if', 'for', 'while', 'do', 'block', 'ret', 'jump', 'blank')
                                                                     and not (y[0] == 'decl' and y not in l) for q in l[k:] for y in allst(q)):
                continue
            seen = []
            for y in allst(s):
                for a, b in holders(y):
                    for h, j in exprs(a[b], a, b):
                        x = h[1] if h[0] == 'idx' and j == 1 else None
                        if x is None or x[0] != 'mem' or x in seen or effects(x) or not fixed(x):
                            continue
                        seen.append(x)
                        t = inf.T.of(x, inf.loc)
                        inner = {d[1] for q in l[k:] for z in allst(q) if z[0] == 'decl' for d in z[2]}
                        if t and t.endswith('[]') and '[' not in t[:-2] and '(' not in t and not ids(x) & inner and not writes(l[k:], ids(x) & set(inf.loc)):
                            c.append((l, k, x, t[:-2].strip()))
    if not c:
        return False
    l, k, x, t = rng.choice(c)
    x = copy.deepcopy(x)
    v = fresh(root, inf, 'q')
    for h, j in uses(l, k, x):
        h[1] = ['id', v]
    l.insert(k, ['expr', ['asg', '=', ['id', v], x]])
    base, stars = re.match(r'(.*?)\s*(\**)$', t).groups()
    top_decl(root, ['decl', base, [[stars + '*' + v, v, None]]])
    inf.loc[v] = t + ('*' if t.endswith('*') else ' *')
    return True


def first(sts, x):
    """what the statements do with the local x first: 'set' (or they never go on), 'read' (or not known), None (nothing for sure)"""
    for s in sts:
        k = s[0]
        if k in ('jump', 'label', 'case', 'switch'):
            return 'read'
        if x not in ids_st(s) and not any(y[0] in ('jump', 'label', 'case', 'ret') for y in allst(s)):
            continue
        if k == 'expr':
            r = 'read' if not (isasg(s) and s[1][2] == ['id', x]) or x in ids(s[1][3]) else 'set'
        elif k == 'ret':
            r = 'read' if s[1] is not None and x in ids(s[1]) else 'set'
        elif k == 'block':
            r = first(s[1], x)
        elif k == 'if':
            a, b = first([s[2]], x), first([s[3]] if s[3] else [], x)
            r = 'read' if x in ids(s[1]) or 'read' in (a, b) else 'set' if a == b == 'set' else None
        else:
            r = 'read'
        if r:
            return r
    return None


def r_part(root, inf, rng):
    """if (a) u = 1; else u = 0; f(u); .. if (b) u = 1; else u = 0; g(u);  ->  the last part gets a variable of its own (directdraw_detect)"""
    if hidden(root):
        return False
    c = []
    for l in lists(root):
        if in_loop(root, l):
            continue
        for v in sorted(inf.loc):
            if v in inf.taken or inf.loc[v] == '?' or '[' in inf.loc[v] or '(' in inf.loc[v]:
                continue
            has = [k for k, s in enumerate(l) if v in ids_st(s)]
            if len(has) < 2 or any(d[1] == v for k in has if l[k][0] == 'decl' for d in l[k][2]):
                has = [k for k in has if l[k][0] != 'decl']
            for i, a in enumerate(has):
                if first(l[a:], v) != 'set':
                    continue
                for b in has[i:]:
                    q = l[a:b + 1]
                    if any(y[0] in ('jump', 'label', 'case') for z in q for y in allst(z)):
                        break
                    if first(later(root, l, b), v) != 'read' and sum(count(z, v) for z in q) < count(root, v):
                        c.append((l, a, b, v))
    if not c:
        return False
    l, a, b, u = rng.choice(c)
    v = fresh(root, inf, u)
    rename(l[a:b + 1], u, v)
    base, stars = re.match(r'(.*?)\s*(\**)$', inf.loc[u]).groups()
    top_decl(root, ['decl', base, [[stars + v, v, None]]])
    return True


def r_scope(root, inf, rng):
    """a declaration without a value moves into an inner block that has all the uses, or out to the top of the function: which
    variables share a stack slot depends on it (directdraw_detect)"""
    if hidden(root) or any(s[0] in ('switch', 'case') for s in allst(root)):
        return False
    ls = [l for l in lists(root)]
    names = [d[1] for s in allst(root) if s[0] == 'decl' for d in s[2]]
    c = []
    for l in ls:
        for s in l:
            if s[0] != 'decl' or 'static' in s[1] or 'extern' in s[1]:
                continue
            for d in s[2]:
                if d[2] is not None or names.count(d[1]) > 1 or d[1] in inf.params:
                    continue
                if l is not root[1]:
                    c.append((l, s, d, root[1]))
                n = count(root, d[1])
                for m in ls:
                    if m is l or not any(x[0] != 'decl' for x in m) or not n or sum(count(x, d[1]) for x in m) != n:
                        continue
                    if any(x is s for x in m) or in_loop(root, m) and first([x for x in m if x[0] != 'decl'], d[1]) != 'set':
                        continue
                    c.append((l, s, d, m))
    if not c:
        return False
    l, s, d, m = rng.choice(c)
    s[2] = [x for x in s[2] if x is not d]
    if not s[2]:
        l[:] = [x for x in l if x is not s]
    i = 0
    while i < len(m) and m[i][0] == 'decl':
        i += 1
    m.insert(rng.choice((0, i)), ['decl', s[1], [d]])
    return True


def r_wrap(root, inf, rng):
    """a + b  ->  num_in(a) + b, and back. num_in(n) returns n, and 0 for 0: no code is left, but the compiler no longer regroups
    a sum through it and treats the value as one that it has to keep (obj_rain, object_pre_update, sprite_draw_rotated)"""
    f = inf.T.wrap
    if not f:
        return False
    all_ = [(h, j) for s in allst(root) if s[0] != 'decl' or 'static' not in s[1] for a, b in holders(s) for h, j in exprs(a[b], a, b)]
    c = [(h, j) for h, j in all_ if h[j][0] == 'call' and h[j][1] == ['id', f]]
    if c and rng.random() < .4:
        h, j = rng.choice(c)
        h[j] = h[j][2][0]
        return True
    c = []
    for h, j in all_:
        e = h[j]
        if e[0] in ('num', 'str', 'raw', 'asg', 'call') or h[0] == 'asg' and j == 2 or h[0] == 'post' or h[0] == 'un' and h[1] not in ('-', '~', '!', '*'):
            continue
        if inf.T.of(e, inf.loc) in ('int', 'short', 'unsigned short', 'char', 'unsigned char', 'const int', 'long'):
            c.append((h, j))
    if not c:
        return False
    h, j = rng.choice(c)
    h[j] = ['call', ['id', f], [h[j]]]
    return True


def r_offset(root, inf, rng):
    """a[k].x ... a[k].y in one statement  ->  o = k * sizeof(T); and *(T *)((char *)a + o) in that statement. A variable comes first in the
    address, an index that the compiler keeps by itself comes last (player_input_anim). With if (c && d) the sum can also go behind c"""
    if hidden(root):
        return False

    def uses(s):
        r = {}
        for x in allst(s):
            for a, b in holders(x):
                for h, j in exprs(a[b], a, b):
                    e = h[j]
                    if e[0] == 'idx' and e[1][0] == 'id' and e[2][0] == 'id' and inf.loc.get(e[2][1]) == 'int' and e[2][1] not in inf.taken:
                        m = re.fullmatch(r'(?:const )?([A-Z]\w*)(?: \*|\[\])', inf.T.of(e[1], inf.loc) or '')
                        if m:
                            r.setdefault((e[1][1], e[2][1], m[1]), []).append((h, j))
        return r
    c = []
    for l in lists(root):
        for i, s in enumerate(l):
            if s[0] in ('decl', 'case', 'label'):
                continue
            c += [(l, i, q, u) for q, u in uses(s).items() if len(u) > 1 and not writes([s], {q[1]})]
    if not c:
        return False
    l, i, (a, k, typ), u = rng.choice(c)
    s = l[i]
    v = fresh(root, inf, 'off')
    calc = ['expr', ['asg', '=', ['id', v], ['bin', '*', ['id', k], ['raw', f'sizeof({typ})']]]]
    behind = []
    if s[0] == 'if' and s[3] is None:
        q = s[1]
        while q[0] == 'bin' and q[1] == '&&':
            q = q[2]
            behind.append(q)
        behind = [q for q in behind if (a, k, typ) not in uses(['expr', q])]
    q = rng.choice(behind) if behind and rng.random() < .7 else None
    for h, j in u:
        h[j] = ['un', '*', ['cast', typ + ' *', ['bin', '+', ['cast', 'char *', ['id', a]], ['id', v]]]]
    if q is None:
        l.insert(i, calc)
    else:
        def rest(e):
            return e[3] if e[2] is q else ['bin', '&&', rest(e[2]), e[3]]
        l[i] = ['if', q, ['block', [calc, ['if', rest(s[1]), s[2], None]]], None]
    top_decl(root, ['decl', 'int', [[v, v, None]]])
    inf.loc[v] = 'int'
    return True


RULES = [(r_commute, 10), (r_assoc, 7), (r_const, 4), (r_asgop, 5), (r_index, 4), (r_zero, 2), (r_if, 5), (r_ternif, 2),
         (r_return, 1), (r_swapst, 12), (r_decls, 6), (r_shuffle, 5), (r_hoist, 4), (r_declinit, 4), (r_long, 3), (r_temp, 9), (r_untemp, 5), (r_loopvar, 2), (r_for, 2), (r_ptr, 7),
         (r_inline, 9), (r_reuse, 4), (r_split, 4), (r_oneblock, 2), (r_tofor, 4), (r_countdown, 2), (r_unstep, 3), (r_byte, 2),
         (r_cache, 5), (r_alias, 4), (r_chain, 2), (r_callvar, 5), (r_ghost, 4), (r_same, 6), (r_tail, 3), (r_again, 5), (r_direct, 4), (r_guard, 3), (r_select, 6), (r_member, 5), (r_part, 5), (r_scope, 5), (r_wrap, 6), (r_offset, 5)]


class Info:
    def __init__(self, T, head, root):
        self.T, self.loc, self.params = T, {}, set()
        sig = head[head.rindex('*/') + 2:] if '*/' in head else head
        self.void = re.match(r'\s*(static )?(__inline )?void\b', sig) is not None
        m = re.search(r'\((.*)\)\s*\n\{', sig, re.S)
        for p in m[1].split(','):
            q = re.match(r'\s*((?:const |unsigned |struct )*\w+)\s*(\**)\s*(\w+)\s*$', p)
            if q:
                self.loc[q[3]] = q[1] + (' ' + q[2] if q[2] else '')
                self.params.add(q[3])
        self.taken = set()
        for s in allst(root):
            if s[0] == 'decl':
                for d, n, _ in s[2]:
                    if 'extern' in s[1]:
                        continue
                    stars = d[:len(d) - len(d.lstrip('*'))]
                    self.loc[n] = s[1].replace('static ', '').replace('register ', '') + (' ' + stars if stars else '') + '[]' * d.count('[')
                    if '(' in d:
                        self.loc[n] = '?'
        for h, j in every(root):
            e = h[j]
            if e[0] == 'un' and e[1] == '&':
                x = e[2]
                while x[0] in ('idx', 'mem') and (x[0] == 'idx' or x[1] == '.'):
                    x = x[1] if x[0] == 'idx' else x[2]
                if x[0] == 'id':
                    self.taken.add(x[1])


# ---- scoring
REG = re.compile(r'\b(e?[abcd]x|e?[sd]i|e?bp|[abcd][lh])\b')
_game = {}
_known = {}


def score(obj, name, va, exe):
    f = obj.func(name)
    if not f:
        return None
    code, mask, rels = obj.body(f)
    if objmatch.compare(code, mask, exe.read(va, len(code))) is None:
        if not _known:
            _known.update(objmatch.names())
        bad = objmatch.refcheck(exe, va, f, obj, _known)  # the bytes can match with two globals swapped (mem_init)
        return (0, 0.0) if not bad else (bad.count('; ') + 1, .7 * (bad.count('; ') + 1))
    c = bytearray(code)
    for off, _n, typ in rels:
        if typ != objmatch.IMAGE_REL_I386_REL32 and off + 4 <= len(c):
            v = int.from_bytes(c[off:off + 4], 'little') + 0x10000000
            c[off:off + 4] = (v & 0xFFFFFFFF).to_bytes(4, 'little')
    t = objmatch.table_start(c, mask, rels)
    ours = objmatch.norm(objmatch.disasm(c[:t or len(c)], va, mask))
    key = (va, len(code) + 8 if not t else t)
    if key not in _game:
        g = exe.read(va, len(code) + 32)
        tg = t and objmatch.table_start_game(g[:len(code)], va)
        n = tg or size_of(va, len(code) + 32)
        _game[key] = objmatch.norm(objmatch.disasm(g[:n], va, [False] * n)), g[:n]
    theirs, game = _game[key]
    sm = difflib.SequenceMatcher(None, ours, theirs, autojunk=False)
    rows, cost = 0, 0.0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        n, m = i2 - i1, j2 - j1
        rows += max(n, m)
        cost += abs(n - m) * 1.0
        for k in range(min(n, m)):
            a, b = ours[i1 + k], theirs[j1 + k]
            cost += .6 if REG.sub('r', a) == REG.sub('r', b) else .8 if a.split(' ')[0] == b.split(' ')[0] else 1.0
    if rows == 0:  # a jump goes elsewhere
        return 1, .5
    if not _known:
        _known.update(objmatch.names())
    bad = len(objmatch.ref_rows(code[:t or len(code)], rels, game, va, sm.get_opcodes(), _known))  # equal rows with another global (window_proc)
    rows, cost = rows + bad, cost + .6 * bad
    return rows, cost


SIZES = {}


def size_of(va, most):
    """bytes of the game's function: up to the next known start, without the padding"""
    if va not in SIZES:
        exe = objmatch.Exe(R / 'original/game/Battery.exe')
        known = {int(x, 16) for f in (R / 'src').rglob('*.c') for x in re.findall(r'^/\* (0x4[0-9a-f]{5})[: ]', f.read_text(), re.M)}
        nxt = min((x for x in known | set(objmatch.ghidra_starts()) if x > va), default=va + 9000)
        t = exe.read(va, nxt - va)
        n = len(t)
        while t[n - 1] == 0x90:
            n -= 1
        SIZES[va] = n
    return min(SIZES[va], most)


def helper_span(src, name):
    m = list(re.finditer(rf'^static __inline [^;{{}}]*?\b{name}\([^;{{}}]*\)\n\{{\n.*?^\}}\n', src, re.M | re.S))
    if not m:
        raise RuntimeError(f'no inline helper {name}')
    return m[-1].span()


def helpers(src, a):
    """the inline helpers that the function at a calls itself"""
    i, j = span(src, a)
    f = src[i:j]
    called = set(re.findall(r'\b(\w+)\(', f[f.index('*/'):]))
    names = re.findall(r'^static __inline [^;{}()]*?\b(\w+)\([^;{}]*\)\n\{', src[:i], re.M)
    return [x for x in dict.fromkeys(names) if x in called]


def callers(src, helper):
    """(address, name) of the functions that call the helper, through another helper too"""
    seen, todo = {helper}, [helper]
    text = [(m[1], src[slice(*helper_span(src, m[1]))]) for m in re.finditer(r'^static __inline [^;{}()]*?\b(\w+)\([^;{}]*\)\n\{', src, re.M)]
    while todo:
        h = todo.pop()
        for n, b in text:
            if n not in seen and re.search(rf'\b{h}\(', b):
                seen.add(n)
                todo.append(n)
    use = re.compile(r'\b(?:%s)\(' % '|'.join(sorted(seen)))
    r = []
    for m in re.finditer(r'^/\* (0x4[0-9a-f]{5})[: ]', src, re.M):
        f = src[slice(*span(src, m[1]))]
        f = f[f.index('*/'):]
        if use.search(f):
            r.append((m[1], re.search(r'(\w+)\(', f)[1]))
    return r


def shift(pre, n):
    """n declarations at the top: they move the numbers of all later symbols, which VC5's operand order follows"""
    at = pre.index('\nextern ') + 1 if '\nextern ' in pre else pre.index('\n', pre.rindex('#include')) + 1
    return pre[:at] + ''.join(f'extern int zz_{k};\n' for k in range(n)) + pre[at:]


# ---- the search
BANDS = (64, 128, 192, 320, 448)  # extra symbols that a quarter of the batches are tried with
SCAN = range(25, 551, 25)  # tried once, before the search: the effect repeats about every 512


class Search:
    helper = ''

    def __init__(self, a, src):
        self.a, _, n = a.partition('+')
        self.a, _, self.helper = self.a.partition('@')
        i, j = span(src, self.a)
        self.pre, self.src0, self.post = shift(src[:i], int(n or 0)), src[i:j], src[j:]  # what follows can change the code too (quad_draw)
        if self.helper:
            self.main = self.src0
            b = OUT / self.a / 'base.c'
            if b.exists() and b.read_text() == self.main:
                self.main = (OUT / self.a / 'best.c').read_text()
            self.main = self.main[self.main.index('*/') + 3:]
            self.hspan = helper_span(self.pre, self.helper)
            self.src0 = f'/* {self.a}@{self.helper}: */\n' + self.pre[slice(*self.hspan)]
            if not re.search(rf'\b{self.helper}\(', self.main):
                raise RuntimeError(f'{self.a} does not call {self.helper} itself')
        self.opt = options(src)
        self.T = Types(src + ''.join(h.read_text() for h in headers()))
        self.T.wrap = 'num_in' if re.search(r'^static __inline int num_in\(int n\)', self.pre[:self.hspan[0]] if self.helper else self.pre, re.M) else ''
        self.d = OUT / a
        self.d.mkdir(parents=True, exist_ok=True)
        for h in headers():
            shutil.copy(h, self.d)
        self.exe = objmatch.Exe(R / 'original/game/Battery.exe')
        self.name = re.search(r'(\w+)\(', self.main if self.helper else self.src0[self.src0.index('*/'):])[1]
        base = self.d / 'base.c'
        best = self.d / 'best.c'
        if not base.exists() or base.read_text() != self.src0 or not best.exists():
            base.write_text(self.src0)
            best.write_text(self.src0)
        self.text = best.read_text()
        self.head, b = cparse.split(self.text)
        self.root = self.parse(b)
        self.seen = set()

    def parse(self, b):
        p = cparse.P(b, self.T.names)
        s = p.stmts()
        if p.pk() != '':
            raise cparse.Bad('trailing ' + p.pk())
        return ['block', s]

    def show(self, root):
        return ''.join(st(s) for s in root[1])

    def place(self, body):
        """the score with the function's own name at its own place"""
        return self.build([body], True)[0]

    def build(self, bodies, real=False, band=0):
        """scores of the bodies; None for one that does not compile"""
        call = lambda k: self.name if real else f'{self.name}_v{k}'
        res = [None] * len(bodies)
        live = list(range(len(bodies)))
        hd = self.head[self.head.index('*/') + 3:]
        for _ in range(8):
            if not live:
                return res
            pre = shift(self.pre, band) if band else self.pre
            t, line, where = [pre], pre.count('\n') + 1, []
            for k in live:
                x = re.sub(rf'\b{self.name}\b', call(k), hd) + bodies[k] + '}\n\n'
                if self.helper and real:  # in the helper's own place
                    a, b = (q + len(pre) - len(self.pre) for q in self.hspan)
                    t, x = [pre[:a] + x + pre[b:]], self.main
                elif self.helper:
                    x += self.main
                    for q in (self.name, self.helper):
                        x = re.sub(rf'\b{q}\b', f'{q}_v{k}', x)
                where.append((line, k))
                line += x.count('\n')
                t.append(x)
            (self.d / 'u.c').write_text(''.join(t) + self.post)
            o = self.d / 'u.obj'
            o.unlink(missing_ok=True)
            r = subprocess.run([str(R / 'tools/vc5/cl.sh'), '/nologo', '/c', '/W3', *self.opt, 'u.c'], cwd=self.d, capture_output=True)
            if o.exists():
                obj = objmatch.Obj(str(o))
                for k in live:
                    res[k] = score(obj, call(k), int(self.a, 16), self.exe)
                return res
            errs = [int(x) for x in re.findall(r'u\.c\((\d+)\) : (?:fatal )?error', r.stdout.decode(errors='replace'))]
            if not errs:
                return res
            bad = {max((w for w in where if w[0] <= e), default=(0, None))[1] for e in errs}
            if None in bad:
                raise RuntimeError(f'{self.a}: the file before the function does not compile')
            live = [k for k in live if k not in bad]
        return res

    def lost(self, body):
        """callers of the helper that match in the source and no longer do with this helper"""
        src = source(self.a).read_text()
        i, j = helper_span(src, self.helper)
        new = src[:i] + self.head[self.head.index('*/') + 3:] + body + '}\n' + src[j:]
        got = []
        for t in (src, new):
            (self.d / 'all.c').write_text(t)
            o = self.d / 'all.obj'
            o.unlink(missing_ok=True)
            subprocess.run([str(R / 'tools/vc5/cl.sh'), '/nologo', '/c', '/W3', *self.opt, 'all.c'], cwd=self.d, capture_output=True)
            if not o.exists():
                raise RuntimeError(f'{self.a}@{self.helper}: the whole file does not compile')
            obj = objmatch.Obj(str(o))
            got.append({a for a, n in callers(src, self.helper) if (score(obj, n, int(a, 16), self.exe) or (1,))[0] == 0})
        return sorted(got[0] - got[1])

    def matched(self, text, body):
        """write MATCH; with a helper, say which other callers it would cost"""
        bad = self.lost(body) if self.helper else []
        (self.d / 'MATCH').write_text(text)
        (self.d / 'lost.txt').write_text(''.join(x + '\n' for x in bad))
        if bad:
            print(f'{self.a}@{self.helper} matches, but loses {" ".join(bad)}: give {self.a} a helper of its own', flush=True)

    def mutate(self, root, rng):
        t = copy.deepcopy(root)
        inf = Info(self.T, self.head, t)
        done = []
        for _ in range(rng.choice((1, 1, 1, 2, 2, 3, 4))):
            f = rng.choices([r for r, _ in RULES], [w for _, w in RULES])[0]
            if f(t, inf, rng):
                done.append(f.__name__[2:])
                inf = Info(self.T, self.head, t)
        return t, done

    def convention(self, s0):
        """without arguments __cdecl, __stdcall and __fastcall differ only in where a stack load goes after a call (directdraw_detect): try all three"""
        old = self.head
        m = re.search(rf'\n((?:static )?[\w \t*]*?)(?:__(?:cdecl|stdcall|fastcall) )?\b{self.name}\(void\)', old)
        if self.helper or not m or s0[0] == 0:
            return s0
        for c in ('', '__stdcall ', '__fastcall '):
            h = f'{old[:m.start()]}\n{m[1]}{c}{self.name}(void){old[m.end():]}'
            keep, self.head = self.head, h
            s = self.place(self.show(self.root))
            if s and s[1] < s0[1]:
                s0, self.text = s, h + self.show(self.root) + '}\n'
                (self.d / 'best.c').write_text(self.text)
            else:
                self.head = keep
        return s0

    def run(self, until):
        rng = random.Random()
        s0 = self.place(self.show(self.root))
        if s0 is None:
            raise RuntimeError('the start does not compile')
        root0 = self.parse(cparse.split(self.src0)[1])
        b0 = self.place(self.show(root0))
        if b0 and b0[1] <= s0[1]:  # best.c is no gain at the function's own place
            s0, self.root = b0, root0
            (self.d / 'best.c').write_text(self.src0)
        s0 = self.convention(s0)
        best = cur = (s0, self.root)
        if s0[0] == 0:
            self.matched(self.text, self.show(self.root))
            return s0, 0
        log = open(self.d / 'log.txt', 'a')
        print(time.strftime('%H:%M:%S'), 'start', s0, file=log, flush=True)
        if not (self.d / 'scan.txt').exists():
            body = self.show(self.root)
            found = {k: x for k in SCAN if (x := self.build([body], True, k)[0])}
            (self.d / 'scan.txt').write_text(''.join(f'{k} {x[0]} {x[1]:.1f}\n' for k, x in found.items()))
            k = min(found, key=lambda k: found[k][0], default=0)
            if k and found[k][0] < s0[0]:
                text = f'HEADERS {self.a}: {found[k][0]} rows with {k} more symbols, {s0[0]} as it is: look for a missing #include'
                print(text, flush=True)
                print(time.strftime('%H:%M:%S'), text, file=log, flush=True)
        n = stale = 0
        far = {b: s0[1] for b in BANDS}
        while time.time() < until and best[0][0]:
            c = []
            for _ in range(K * 6):
                if len(c) == K:
                    break
                m, d = self.mutate(cur[1], rng)
                b = self.show(m)
                if d and b not in self.seen:
                    self.seen.add(b)
                    c.append((m, d, b))
            if not c:
                cur = best
                stale += 1
                if stale > 400:
                    break
                continue
            band = rng.choice(BANDS) if rng.random() < .25 else 0
            res = [(s, m, d) for s, (m, d, _) in zip(self.build([b for *_, b in c], band=band), c) if s is not None]
            n += len(res)  # scored, not generated: a run that cannot score must show it
            stale += 1
            if not res:
                continue
            if band:  # the right spelling may match only with more symbols before it (player_object_overlap): keep it, go on from its score here
                s, m, d = min(res, key=lambda x: x[0][1])
                if s[1] < far[band] and s[1] < best[0][1]:
                    s = self.build([self.show(m)], True, band)[0] or s
                    if s[1] < far[band] and s[1] < best[0][1]:
                        far[band] = s[1]
                        (self.d / f'band{band}.c').write_text(self.head + self.show(m) + '}\n')
                        print(time.strftime('%H:%M:%S'), n, s, d, f'with {band} more symbols (band{band}.c)', file=log, flush=True)
                here = self.place(self.show(m))
                if here is None:
                    continue
                res = [(here, m, d)]
            s, m, d = min(res, key=lambda x: (x[0][1], len(self.show(x[1])) if x[0][1] == best[0][1] else 0))
            if s[0] == 0:  # a copy further down the file: does it also match where the function stands?
                hits = [x for x in res if x[0][0] == 0]
                one = [(self.place(self.show(x[1])), x[1], x[2]) for x in hits[:6]]
                one = [x for x in one if x[0]]
                if one and min(x[0][1] for x in one) > 0:
                    x = hits[0]
                    f = self.d / f'far{len(list(self.d.glob("far*.c")))}.c'
                    if len(list(self.d.glob('far*.c'))) < 8:
                        f.write_text(self.head + self.show(x[1]) + '}\n')
                    s, m, d = min(one, key=lambda x: x[0][1])
            if s[1] < best[0][1] and s[0]:  # the score of a copy further down the file can differ from the real place's
                s = self.place(self.show(m)) or best[0]
            if s[1] < best[0][1]:
                best = cur = (s, m)
                stale = 0
                (self.d / 'best.c').write_text(self.head + self.show(m) + '}\n')
                print(time.strftime('%H:%M:%S'), n, s, d, file=log, flush=True)
            elif s[1] <= cur[0][1] or rng.random() < .15 and s[1] <= best[0][1] + 3 + best[0][1] * .05:
                cur = (s, m)
            if stale and stale % 60 == 0:  # a third of the restarts from the source: a low score can be a dead end (bullet_collide)
                cur = (b0, root0) if b0 and rng.random() < .34 else best
        print(time.strftime('%H:%M:%S'), 'end', best[0], n, 'tried', file=log, flush=True)
        if best[0][0] == 0:
            self.matched(self.head + self.show(best[1]) + '}\n', self.show(best[1]))
        return best[0], n


def main():
    a = sys.argv[1:]
    opt = lambda n, d: float(a.pop(a.index(n) + 1)) if n in a else d
    minutes, slc = opt('--minutes', 60), opt('--slice', 10)
    a = [x for x in a if x not in ('--minutes', '--slice')]
    if '--helpers' in a:
        a.remove('--helpers')
        a = [y for x in a for src in [source(x).read_text()] for y in
             [x] + ([f'{x}@{h}' for h in helpers(src, x) if len(callers(src, h)) <= 10] if '@' not in x and '+' not in x else [])]
        print('searching', *a, flush=True)
    if '--apply' in a:
        a.remove('--apply')
        for x in a:
            src = source(x).read_text()
            h = x.partition('@')[2]
            bad = OUT / x / 'lost.txt'
            if h and bad.exists() and bad.read_text():
                raise SystemExit(f'{x} would lose {bad.read_text().split()}: give the function a helper of its own')
            i, j = helper_span(src, h) if h else span(src, x)
            b = (OUT / x / 'best.c').read_text()
            src = src[:i] + (b[b.index('*/') + 3:] if h else b) + src[j:]
            source(x).write_text(src)
        return
    if '--one' in a:
        a.remove('--one')
        os.nice(10)
        s = Search(a[0], source(a[0]).read_text())
        r, n = s.run(time.time() + minutes * 60)
        lost = s.d / 'lost.txt'
        bad = lost.read_text().split() if r[0] == 0 and lost.exists() else []
        print(a[0], s.name, r, n, 'tried', *(['LOSES', *bad] if bad else []), flush=True)
        return
    end = time.time() + minutes * 60
    todo, run, dead = list(a), {}, set()
    while (time.time() < end and todo) or run:
        while todo and len(run) < int(os.environ.get('JOBS', 5)) and time.time() < end - 20:
            x = todo.pop(0)
            t = min(slc, (end - time.time()) / 60)
            run[x] = subprocess.Popen([sys.executable, __file__, '--one', '--minutes', f'{t:.2f}', x], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        for x, p in list(run.items()):
            if p.poll() is not None:
                o = p.stdout.read().strip().split('\n')[-1]
                print(time.strftime('%H:%M:%S'), o[:200], flush=True)
                del run[x]
                if p.returncode == 0 and not (OUT / x / 'MATCH').exists():
                    todo.append(x)
        time.sleep(.5)


if __name__ == '__main__':
    main()
