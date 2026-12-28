#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Do permute.py's rewrites keep the meaning?

    tools/vc5/permute_test.py [ROUNDS [SEED]]

Applies every rule on its own, and random chains of rules, to the small functions below, compiles
original and copies with gcc and compares their results on many inputs. Prints how often each rule
found something to change (0: the rule was not tested) and fails on the first difference.
"""
import copy
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cparse  # noqa: E402
import permute as p  # noqa: E402

GLOBALS = """typedef struct Rec {
    int x;
    int y;
    unsigned char kind;
    int list[4];
} Rec;

extern int tab[256];
extern unsigned int buf[256];
extern Rec recs[16];
extern int size;

static __inline int num_in(int n)
{
    if (n == 0)
        return 0;
    return n;
}
"""
# each: int f(int a, int b, int n), n in 0..15; results are the return value and the globals
CASES = r"""
int f(int a, int b, int n)
{
    int i, s = a;

    for (i = 0; i < n; i++) {
        int v = tab[i] + b;

        s = (s + v) / 2;
        if (v < 0)
            v = 0;
        else if (v > 63)
            v = 63;
        tab[i] = v;
    }
    if (s > b)
        s = b;
    a = s < 0 ? -s : s;
    s = a > 9 ? a : s;
    return s + a;
}
int f(int a, int b, int n)
{
    int i, k, m, last, s = 0;

    last = a;
    for (i = 0; i < n; i++) {
        if (tab[i] > b) {
            k = tab[i] - b;
            m = k * 2;
            s += m ^ k;
        } else {
            int z;

            z = i;
            s += last + z;
            last = i;
        }
        s++;
    }
    if (s > a) {
        int q;

        q = s - a;
        tab[n] = q;
    }
    return s + last;
}
int f(int a, int b, int n)
{
    int k, s = 0;

    if (n > 3) {
        if (a > b)
            k = 1;
        else
            k = a;
        s = k * 3;
        tab[n] = k;
        if (b > 9)
            k = b;
        s += k;
        if (a & 1)
            k = s;
        else
            k = 0;
        tab[n + 1] = k;
    } else {
        k = n;
        s = k + b;
    }
    if (s > 40)
        k = 7;
    s += k;
    k = a - s;
    return s + k * 2;
}
int f(int a, int b, int n)
{
    Rec *r = &recs[n];
    int j, s = 0;

    for (j = 0; j < 4; j++)
        recs[n].list[j] = a * j + b;
    if (a > b)
        r->list[a & 3] += b;
    for (j = 3; j >= 0; j--)
        s = s * 3 + recs[n].list[j];
    r->x = r->list[1] - r->list[b & 3];
    return s;
}
int f(int a, int b, int n)
{
    Rec *r = &recs[n];
    int *y;

    y = &r->y;
    if (n > 13 || !r->x)
        return a;
    if (*y > b)
        return *y - 1;
    if (r->x > 3)
        r->kind = a;
    return *y + r->kind;
}
int f(int a, int b, int n)
{
    int k = n & 7;

    if (a > b && recs[k].x > a && (recs[k].y < 400 || recs[k].kind > 3)) {
        recs[k].x += b;
        recs[k].list[2] = -40;
    }
    if (recs[k].y > 100)
        recs[k].kind = 2;
    return recs[k].x + recs[k].y;
}
int f(int a, int b, int n)
{
    int w;
    int right = a > b ? a : b;
    int left = a > b ? b : a;

    if (n > 7) {
        w = right - left;
        tab[n] = w + left;
    } else {
        w = right - left * 2;
        tab[n] = w * w;
    }
    return left;
}
int f(int a, int b, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        unsigned int c = buf[i];
        buf[i] = ((c & 0xff) << 16) + (c & 0xff00) + ((c >> 16) & 0xff);
    }
    return i;
}
int f(int a, int b, int n)
{
    int i;
    int s = 0;
    int *q = &tab[n];

    for (i = 0; i < 9; i++) {
        s += *q * a;
        q[1] = s;
        q += 2;
    }
    return s;
}
int f(int a, int b, int n)
{
    int c = a & 0xff;
    int m;
    int k = size;

    c = (c << 8) / (n + 1);
    m = 1 << (b & 7);
    size = c + m;
    m = m >> 1;
    if ((c & m) == m)
        return c - m + k;
    c += k;
    return c;
}
int f(int a, int b, int n)
{
    int y;
    int s = 0;

    for (y = n; y > 0; y--) {
        s = s * 3 + b;
        tab[s & 0xff] = s;
    }
    while (n-- > 0)
        s += a;
    return s;
}
int f(int a, int b, int n)
{
    int i = 0;
    int j = n;

    while (i < j) {
        int t = tab[i];
        tab[i] = tab[j];
        tab[j] = t;
        i++;
        j--;
    }
    for (; i < 20; i += 2, j++)
        tab[i] += j;
    return i - j;
}
int f(int a, int b, int n)
{
    Rec *r = &recs[n];
    int i;

    r->x += a;
    if (r->kind > 3) {
        int hit = r->y & b;
        if (hit)
            r->y = hit + r->x;
    } else {
        int hit = r->x & b;
        recs[n].y = hit;
        if (hit > 5)
            r->x = 0;
    }
    for (i = 0; i < 16; i++) {
        if (recs[i].kind == 2)
            continue;
        recs[i].x ^= r->y;
    }
    return r->x - r->y;
}
int f(int a, int b, int n)
{
    int v = tab[n];
    int u;
    int t = size + a;

    tab[n] = b;
    size = v - t;
    u = v;
    if (n & 1)
        u = t - v;
    else if (n & 2)
        return u + v;
    tab[u & 0xff] = t;
    return t + size + u;
}
int f(int a, int b, int n)
{
    int i;
    int s = 0;

    for (i = 0; i < n; i++) {
        int w = a + i;
        int h;

        h = w * 2;
        if (h > b)
            s += h - w;
        a = a + s;
    }
    return s + a;
}
int f(int a, int b, int n)
{
    int i, s, t;
    int k;

    s = 0;
    for (i = 0; i < n; i++)
        s += tab[i];
    for (i = 3; i < 12; i++)
        s ^= tab[i] + i;
    t = s * 3 + a;
    tab[n] = t - b;
    if (s > b)
        k = s;
    else
        k = b;
    size = a > 0 ? k : t;
    if (k == 0)
        return a;
    return k + s;
}
int f(int a, int b, int n)
{
    unsigned int *d = &buf[n * 4];
    unsigned int *e = buf;
    int i;
    int s = b;

    for (i = 0; i < 10; i++) {
        *d = *d + s;
        s += e[2];
        d++;
    }
    for (i = 0; i < n; i++) {
        s ^= *e;
        e += 3;
    }
    return s;
}
int f(int a, int b, int n)
{
    unsigned int c = buf[n] * 77u;
    unsigned int m;
    unsigned int h;
    int g;
    int z = a;

    m = a << (n & 7);
    h = m >> 1;
    g = c >> 3;
    if (m > 1000)
        z = m / 3 - g / 5;
    if (g < b)
        z += g >> 2;
    buf[3] = ((unsigned char *)&c)[2] + ((c >> 8) & 0xff) * 3 + (c & 0xff00);
    if ((c & h) == h)
        return c - m;
    return z + (((unsigned char *)&c)[0] << 4) + ((unsigned char *)&c)[3];
}
int f(int a, int b, int n)
{
    int k;

    size = tab[n];
    tab[3] = size;
    k = tab[n] + size;
    tab[n] = tab[4] = k + a;
    recs[n].x = recs[n].y = size - b;
    recs[2].x = recs[n].y + size;
    recs[1].y = recs[n].y - tab[n];
    size = k = recs[n].y;
    tab[size & 0xff] = k * 3;
    b = tab[n];
    a = b;
    return a + k + tab[n] + size;
}
int g(int x)
{
    size = size * 3 + x;
    return size & 7;
}
int f(int a, int b, int n)
{
    int w;

    if (g(a))
        b += size;
    if (g(b) == 3 && size > 9)
        a = size;
    if (size + g(n) > 40)
        a--;
    w = g(b + a);
    if (w != 2)
        size += b;
    switch (g(a) + n) {
    case 1:
    case 5:
        return a;
    }
    a = g(a) * 5 + b;
    return g(b) + a;
}
"""
MAIN = """
#include <stdio.h>
#include <string.h>
int tab[256]; unsigned int buf[256]; Rec recs[16]; int size;
static unsigned seed;
static int r(void) { seed = seed * 1103515245u + 12345u; return (int)(seed >> 8); }
static unsigned run(int (*f)(int, int, int), int k)
{
    unsigned h = 0; int i, a, b;
    seed = k * 7919u + 1;
    for (i = 0; i < 256; i++) { tab[i] = r() % 5000 - 2500; buf[i] = r() * 31u; }
    for (i = 0; i < 16; i++) { recs[i].x = r() % 900; recs[i].y = r() % 900; recs[i].kind = r() % 8; }
    size = r() % 100; a = r() % 400 - 200; b = r() % 400 - 200;
    h = f(a, b, k & 15);
    for (i = 0; i < 256; i++) h = h * 31 + tab[i] * 3 + buf[i];
    for (i = 0; i < 16; i++) h = h * 31 + recs[i].x * 7 + recs[i].y + recs[i].list[i & 3] * 5 + recs[i].kind;
    return h * 31 + size;
}
"""


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 40
    rng = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 5)
    types = p.Types(GLOBALS)
    types.wrap = 'num_in'
    funcs = [x + "\n}\n" for x in (CASES.strip() + "\n").split("\n}\n") if x.strip()]
    out, pairs, used, broken = [GLOBALS, MAIN], [], {}, 0
    for c, f in enumerate(funcs):
        if f.startswith("int g("):
            out.append(f)
            continue
        k = f.index("\n{\n") + 3
        head, body = "/* 0x0: t */\n" + f[:k], f[k:f.rindex("}")]
        q = cparse.P(body, types.names)
        root = ["block", q.stmts()]
        if q.pk() != "":
            raise SystemExit(f"case {c} does not parse")
        out.append(f[:k].replace(" f(", f" o{c}(") + body + "}\n")
        seen = set()
        for rule in [r for r, _ in p.RULES] + [None]:
            for _ in range(rounds):
                t = copy.deepcopy(root)
                done = []
                for g in [rule] if rule else rng.choices([r for r, _ in p.RULES], [w for _, w in p.RULES], k=8):
                    if g(t, p.Info(types, head, t), rng):
                        done.append(g.__name__)
                text = "".join(cparse.st(s) for s in t[1])
                if not done or text in seen:
                    continue
                seen.add(text)
                for g in done if rule else []:
                    used[g] = used.get(g, 0) + 1
                n = len(pairs)
                pairs.append((c, done, text))
                text = re.sub(r"\blong\b", "int", text)  # as wide as an int in VC5, not in a 64-bit gcc
                out.append(f[:k].replace(" f(", f" v{n}(") + text + "}\n")
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        good = list(range(len(pairs)))
        for _ in range(12):  # a copy that does not compile is harmless in a search: count it and leave it out
            keep = set(good)
            parts = out[:2] + [x for x in out[2:] if not (m := re.match(r"int v(\d+)\(", x)) or int(m[1]) in keep]
            tail = "int main(void)\n{\n    int k;\n"
            tail += "".join(f"    fprintf(stderr, \"{n}\\n\"); fflush(stdout);\n    for (k = 0; k < 200; k++) if (run(o{pairs[n][0]}, k) != run(v{n}, k)) {{ printf(\"%d %d\\n\", {n}, k); break; }}\n" for n in good)
            text = "".join(parts) + tail + "    return 0;\n}\n"
            (d / "t.c").write_text(text)
            r = subprocess.run(["gcc", "-std=gnu89", "-fwrapv", "-fno-strict-aliasing", "-w", "-Werror=declaration-after-statement", "-fmax-errors=0", "-O0", "-o", d / "t", d / "t.c"], capture_output=True, text=True)
            if r.returncode == 0:
                break
            lines = text.split("\n")
            bad = set()
            for e in {int(x) for x in re.findall(r"t\.c:(\d+):\d+: error", r.stderr)}:
                while e > 0 and not lines[e - 1].startswith("int "):
                    e -= 1
                m = re.match(r"int v(\d+)\(", lines[e - 1])
                if not m:
                    raise SystemExit(r.stderr[:600])
                bad.add(int(m[1]))
            broken += len(bad)
            good = [n for n in good if n not in bad]
        else:
            raise SystemExit("the copies do not compile")
        r = subprocess.run([d / "t"], capture_output=True, text=True, timeout=50)
    wrong = [int(x.split()[0]) for x in r.stdout.split("\n") if x]
    if r.returncode:  # a copy that crashes: the last one that was started
        n = int(r.stderr.split()[-1])
        print("CRASH in case", pairs[n][0], pairs[n][1], "\n" + pairs[n][2])
    for g, _ in p.RULES:
        print(f"{g.__name__[2:]:10} {used.get(g.__name__, 0):4} copies")
    print(len(good), "copies compared,", broken, "did not compile,", len(wrong), "differ; exit", r.returncode)
    for n in wrong[:3]:
        print("case", pairs[n][0], pairs[n][1], "\n" + pairs[n][2])
    sys.exit(bool(wrong) or r.returncode != 0)


if __name__ == "__main__":
    main()
