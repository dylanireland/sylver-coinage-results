#!/usr/bin/env python3
"""Chomp on the numerical semigroup S = <a, a+1, ..., 2a-c>, solved with decision diagrams.

usage: python3 diagrams.py c a1 a2 [last]        needs c >= 2 and a1 >= 2c - 1

Prints one line for each a from a1 to a2, with five columns separated by tabs:
  a, c, "first" or "second" or "open", a number x, the number of lost positions up to x.
"first": the first player wins, and x is the least winning first move. "second": the second player
wins; the rows described below repeat from x on, which proves that no first move wins. "open":
neither was found for the first moves up to x = last (200a if left out). A lost position is one in
which the player to move loses; those with least missing element at most x are counted.
Period, size and time go to the error stream.

Positions. After the first move only finitely many numbers are left. Let x be the least element of
S that is gone. Every number left above x is x + n for a gap n of S (a positive integer not in S),
so a position is a pair (x, C) with C a set of gaps. We also put into C every gap n for which x + n
is not in S; this changes nothing in the game and makes the rules below uniform. The gaps are the
lows 1, ..., a-1 and the highs 2a-c+1, ..., 2a-1. The position after the first move x is (x, all
gaps). The moves from (x, C), other than the losing move 0, are:
  up    take x + n, n in C, x + n in S:  C loses n and every gap m with m - n in S;
  down  take y = x - d, y in S, y >= a:  the new position is (y, {n < d} + {n > d : n - d in C}).
A down move with d >= 2a leaves the position after the first move y, which is a win for the player
to move as long as no smaller first move has been found to win, so only d < 2a has to be looked at.

Row x is the set of all C for which the player to move at (x, C) loses. The few members of a row
that contain a high are listed one by one. The others are sets of lows, and are stored as a
decision diagram: a graph with one node for each different set of continuations. Equal sets of
positions get the same number, so rows can be compared exactly.
"""
import sys
import time
from itertools import combinations

sys.setrecursionlimit(10000)

# ---------- decision diagrams over the lows 1 < 2 < ... ; node 0 is "no set", node 1 is "yes" ----------
VAR, LO, HI = [10 ** 9, 10 ** 9], [0, 1], [0, 1]
unique = {}


def node(v, lo, hi):
    """The sets that go to `lo` if v is absent and to `hi` if v is present."""
    if lo == hi:
        return lo
    key = (v, lo, hi)
    u = unique.get(key)
    if u is None:
        u = unique[key] = len(VAR)
        VAR.append(v)
        LO.append(lo)
        HI.append(hi)
    return u


def union(f, g, memo):
    if f == 1 or g == 1:
        return 1
    if f == 0 or f == g:
        return g
    if g == 0:
        return f
    if f > g:
        f, g = g, f
    key = (f, g)
    r = memo.get(key)
    if r is None:
        v = min(VAR[f], VAR[g])
        f0, f1 = (LO[f], HI[f]) if VAR[f] == v else (f, f)
        g0, g1 = (LO[g], HI[g]) if VAR[g] == v else (g, g)
        r = memo[key] = node(v, union(f0, g0, memo), union(f1, g1, memo))
    return r


def minus(f, g, memo):
    """The sets in f that are not in g."""
    if f == 0 or g == 1 or f == g:
        return 0
    if g == 0:
        return f
    key = (f, g)
    r = memo.get(key)
    if r is None:
        v = min(VAR[f], VAR[g])
        f0, f1 = (LO[f], HI[f]) if VAR[f] == v else (f, f)
        g0, g1 = (LO[g], HI[g]) if VAR[g] == v else (g, g)
        r = memo[key] = node(v, minus(f0, g0, memo), minus(f1, g1, memo))
    return r


def shift(f, d, memo):
    """Rename every low n to n - d."""
    if f < 2:
        return f
    r = memo.get(f)
    if r is None:
        r = memo[f] = node(VAR[f] - d, shift(LO[f], d, memo), shift(HI[f], d, memo))
    return r


def settle(f, v, top, memo, mm):
    """f: sets of lows v..top from which no down move wins. Returns the losing ones among them: no
    member can be taken away so that a losing set is left. First the sets without v; then the sets
    with v, which must not become a losing set when v itself is taken."""
    if f == 0:
        return 0
    if v > top:
        return 1
    key = (v, f)
    r = memo.get(key)
    if r is None:
        f0, f1 = (LO[f], HI[f]) if VAR[f] == v else (f, f)
        k0 = settle(f0, v + 1, top, memo, mm)
        k1 = settle(minus(f1, k0, mm), v + 1, top, memo, mm)
        r = memo[key] = node(v, k0, k1)
    return r


def has(f, C):
    while f > 1:
        f = HI[f] if C >> VAR[f] & 1 else LO[f]
    return f == 1


def size(f, v, top, memo):
    """The number of sets of lows v..top in f."""
    if f < 2:
        return f << (top - v + 1)
    s = memo.get(f)
    if s is None:
        s = memo[f] = size(LO[f], VAR[f] + 1, top, memo) + size(HI[f], VAR[f] + 1, top, memo)
    return s << (VAR[f] - v)


def pattern(places, C):
    """The sets that agree with C on the given places."""
    f = 1
    for v in sorted(places, reverse=True):
        f = node(v, 0, f) if C >> v & 1 else node(v, f, 0)
    return f


# ---------- the game ----------
def solve(a, c, last):
    """Returns the result, the number x, the number of lost positions up to x, and the period."""
    F = 2 * a - 1
    limit = last + 2 * F
    inS = [n == 0 or a <= n <= 2 * a - c or n >= 2 * a for n in range(limit + 1)]
    gaps = [n for n in range(1, 2 * a) if not inS[n]]
    lows, highs = list(range(1, a)), list(range(2 * a - c + 1, 2 * a))
    assert gaps == lows + highs
    ALL = sum(1 << n for n in gaps)
    HIGH = sum(1 << n for n in highs)
    up = {n: sum(1 << m for m in gaps if m == n or (m > n and inS[m - n])) for n in gaps}
    need = {h: sum(1 << m for m in lows if inS[h - m]) for h in highs}

    # all sets with at least one high; a high needs every low below it in the order of S
    with_high = []
    for k in range(1, len(highs) + 1):
        for hs in combinations(highs, k):
            base = sum(1 << h for h in hs)
            for h in hs:
                base |= need[h]
            free = [m for m in lows if not base >> m & 1]
            for i in range(len(free) + 1):
                for ms in combinations(free, i):
                    with_high.append(base | sum(1 << m for m in ms))
    with_high.sort(key=lambda C: bin(C).count("1"))

    low_part, high_part = {}, {}       # row x: a diagram, and a set of explicit positions
    high_id, rows, windows = {}, {}, {}
    loses = lambda y, C: (C in high_part[y]) if C & HIGH else has(low_part[y], C)
    down = lambda C, d: ((C << d) | ((1 << d) - 1)) & ALL
    lost, total, sizes = {}, 0, {}

    for x in range(a, last + 1):
        if not inS[x]:
            continue
        ghosts = sum(1 << n for n in gaps if not inS[x + n])
        steps = [d for d in range(1, F + 1) if x - d >= a and inS[x - d]]

        # sets of lows from which a down move wins
        wins, um = 0, {}
        for d in steps:
            y = x - d
            if d <= a - c + 1:         # the new set has no high: lows below d in, d out, the rest moved
                f = low_part[y]
                for v in range(1, d):
                    if VAR[f] == v:
                        f = HI[f]
                if VAR[f] == d:
                    f = LO[f]
                f = shift(f, d, {})
            else:                      # the new set depends on at most c - 1 places
                f = 0
                places = [m for m in lows if ALL >> (m + d) & 1]
                for i in range(1 << len(places)):
                    C = sum(1 << m for j, m in enumerate(places) if i >> j & 1)
                    if loses(y, down(C, d)):
                        f = union(f, pattern(places, C), um)
            wins = union(wins, f, um)
        ghost_places = [m for m in lows if ghosts >> m & 1]
        rest = minus(pattern(ghost_places, ghosts), wins, {})
        low_part[x] = settle(rest, 1, a - 1, {}, {})

        # sets with a high, smallest first
        here = set()
        high_part[x] = here
        for C in with_high:
            if ghosts & ~C:
                continue
            if any(loses(x - d, down(C, d)) for d in steps):
                continue
            if any(loses(x, C & ~up[n]) for n in gaps if (C & ~ghosts) >> n & 1):
                continue
            here.add(C)
        total += size(low_part[x], 1, a - 1, sizes) + len(here)
        lost[x] = total
        if ALL in here:
            return "first", x, total, None

        # row x + 1 depends only on the F rows before it, and from row 2a on always in the same way:
        # when the last F rows have occurred before, the rows repeat for ever
        rows[x] = (low_part[x], high_id.setdefault(frozenset(here), len(high_id)))
        if x >= 2 * F:
            w = tuple(rows[z] for z in range(x - F + 1, x + 1))
            if w in windows:
                return "second", windows[w], lost[windows[w]], x - windows[w]
            windows[w] = x
    return "open", last, total, None


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    c, a1, a2 = map(int, sys.argv[1:4])
    if c < 2 or a1 < 2 * c - 1:
        sys.exit("needs c >= 2 and a1 >= 2c - 1")
    for a in range(a1, a2 + 1):
        t = time.time()
        del VAR[2:], LO[2:], HI[2:]
        unique.clear()
        who, x, lost, period = solve(a, c, int(sys.argv[4]) if len(sys.argv) > 4 else 200 * a)
        print(a, c, who, x, lost, sep="\t", flush=True)
        print("a = %d:%s %d nodes, %.1f s" % (a, " period %d," % period if period else "", len(VAR),
              time.time() - t), file=sys.stderr, flush=True)


if __name__ == "__main__":
    main()
