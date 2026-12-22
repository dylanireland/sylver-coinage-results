#!/usr/bin/env python3
"""A second program for the finite check in every-a.md, written separately from closure.c.

usage: python3 closure.py small.txt large.txt [first layer [last layer]]

The files are the tables that columns.c writes for a = A and a = A + 2 with c = 6. The program finds
the pair of columns that can be repeated, checks (C2) and (C3), and then (C1) for the layers named
(all layers if none is named), for every width A, A+2, A+4, ... at once.

While a word is read from left to right, the program follows for every row q all ways to place one
move in that row. Such a way is in one of these phases:
  FAR       the move comes, but not in the next five columns;
  5 .. 1    the move comes after exactly this many more columns ("near" columns);
  0         the move is made in the column read next;
  R0 .. R4  the move was made in column 0 .. 4;
  RIGHT     the move was made in a later column.
Each phase has a set of states of the automaton that reads the word after the move, stored as the
bits of an integer. A record is the state of the position itself, what is needed to test (D1) to
(D4), and these sets for each row.
"""
import sys
import time

FAR, R0, RIGHT, PHASES = 6, 7, 12, 13        # phases 0..5 are the numbers themselves


def load(name):
    with open(name) as f:
        a, c, x = map(int, f.readline().split())
        assert c == 6
        tables = {}
        for line in f:
            k, j, n = map(int, line.split())
            assert j == len(tables.setdefault(k, []))
            tables[k].append([tuple(map(int, f.readline().split())) for _ in range(n)])
    assert all(len(t) == a for t in tables.values()) and sorted(tables) == list(range(1, x // a + 1))
    return a, x, tables


def endings(tables, column, names):
    """A name for the set of endings accepted from each state before the column."""
    after = [1]
    for table in reversed(tables[column:]):
        after = [names.setdefault(tuple(0 if s < 0 else after[s] for s in row), len(names) + 2) for row in table]
    return after


def join(small, large, limit):
    """The least p at which the pair p, p+1 can be repeated, and the tables with this loop."""
    for p in range(5, limit):
        names, looped = {}, {}
        for k in small:
            s, l = small[k], large[k]
            if s[:p] != l[:p]:
                break
            here, there = endings(s, p, names), endings(l, p + 2, names)
            if len(set(here)) < len(here) or sorted(here) != sorted(there):
                break
            number = {name: i for i, name in enumerate(here)}
            turned = [tuple(t if t < 0 else number[there[t]] for t in row) for row in l[p + 1]]
            looped[k] = l[:p + 1] + [turned] + s[p:]     # s[p:] is l[p+2:] with the numbers of s
        else:
            return p, looped
    sys.exit("no pair of columns repeats")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    began = time.time()
    A, x, small = load(sys.argv[1])
    W, y, large = load(sys.argv[2])
    T, f = x // A, A - x % A
    if W != A + 2 or y // W != T or W - y % W != f:
        sys.exit("the two files do not belong together")
    p, tables = join(small, large, W - f - 1)
    print("a = %d and %d: columns %d and %d of a = %d repeat in all %d layers" % (A, W, p, p + 1, W, T))

    memo = {}

    def image(k, j, letter, states):
        """The states after the letter, for a set of states before column j of layer k."""
        if not states:
            return 0
        key = (k, j, letter, states)
        out = memo.get(key)
        if out is None:
            out, s, rest = 0, 0, states
            while rest:
                if rest & 1:
                    t = tables[k][j][s][letter]
                    if t >= 0:
                        out |= 1 << t
                rest >>= 1
                s += 1
            memo[key] = out
        return out

    def advance(ways, layer, q, j, gain, legal, h):
        """Read letter h (plus gain, seen from the new layer) in column j."""
        base = q - layer                                 # the letter in the column of the move
        cap = lambda n: min(h + gain, base + n)
        new = [0] * PHASES
        new[FAR] = image(layer, j, cap(2), ways[FAR])
        new[5] = new[FAR]                                # from here on five near columns can follow
        for d in range(1, 6):                            # near column; one less to go
            new[d - 1] = image(layer, j, cap(3), ways[d])
        if legal and (q > 1 or j < W - 5):               # row 1 has no number of S in the last five
            moved = image(layer, j, base, ways[0])
            new[R0 + j if j < 5 else RIGHT] |= moved
        for i in range(5):                               # wide cap in the last 5 - i columns
            new[R0 + i] |= image(layer, j, cap(2 if j >= W - 5 + i else 1), ways[R0 + i])
        new[RIGHT] |= image(layer, j, cap(1), ways[RIGHT])
        return tuple(new)

    start = tuple(1 if phase <= FAR else 0 for phase in range(PHASES))   # any phase before the move
    hit = lambda ways: any(ways[phase] & 1 for phase in range(R0, PHASES))

    def everything(first, step):
        """All records at the end, for every number of repeated pairs."""
        def read(records, j):
            return {new for r in records for h in range(4) for new in step(r, j, h)}
        found = {first}
        for j in range(p):
            found = read(found, j)
        sizes = [len(found)]
        fresh = found
        while fresh:
            fresh = read(read(fresh, p), p + 1) - found
            found |= fresh
            sizes.append(len(fresh))
        for j in range(p + 2, W):
            found = read(found, j)
        return sizes, found

    # (C2) and (C3): the opening (q, i) leaves the caps themselves as letters
    def opening(q, columns):
        step = lambda r, j, h: [advance(r, q, q, j, 3, j in columns, h)] if h == 3 else []
        return {hit(r) for r in everything(start, step)[1]}
    if any(opening(q, range(W)) != {False} for q in range(1, T)) or opening(T, range(W - f)) != {False}:
        sys.exit("(C2) fails: a smaller opening leaves an accepted position")
    if opening(T, [W - f]) != {True}:
        sys.exit("(C3) fails: the opening does not leave an accepted position at every width")
    print("(C2) and (C3) hold for the opening %da - %d" % (T + 1, f))

    # (C1), layer by layer
    layers = range(int(sys.argv[3]) if len(sys.argv) > 3 else 1, (int(sys.argv[4]) if len(sys.argv) > 4 else T) + 1)
    for k in layers:
        rows = [q for q in range(k - 2, k + 3) if q >= 1]
        ways_memo = {}

        def step(r, j, h):
            state, lows, three, zero, ways = r
            last = j - (W - 5)                           # 0..4 in the last five columns
            before = lows[last + 1] if last >= 0 else lows[0]
            if h > before + 1 or (h == 0 and (three >= 6 or (k == 1 and last >= 0))):
                return []                                # (D2), (D3), (D4)
            zero = zero or h == 0
            if k == T and j >= W - f and not zero:
                return []                                # not relevant: first 0 too late
            lows = tuple(min(low, h) if j >= t else low for t, low in enumerate(lows))
            three = min(6, three + 1) if three else int(h == 3)
            state = -1 if state < 0 else tables[k][j][state][h]
            new = []
            for q, w in zip(rows, ways):
                key = (q, j, h, w)
                v = ways_memo.get(key)
                if v is None:
                    layer = min(k, q)
                    v = ways_memo[key] = advance(w, layer, q, j, k - layer, q < k + h, h)
                new.append(v)
            return [(state, lows, three, zero, tuple(new))]

        sizes, final = everything((0, (9,) * 6, 0, False, (start,) * len(rows)), step)
        accepted = others = 0
        for state, _, _, zero, ways in final:
            if zero:                                     # (D1)
                if (state == 0) == any(hit(w) for w in ways):
                    sys.exit("(C1) fails in layer %d" % k)
                accepted += state == 0
                others += state != 0
        print("layer %d: records %s; at the end %d accepted, %d not; (C1) holds [%.0f s]" % (
            k, " + ".join(map(str, sizes)), accepted, others, time.time() - began), flush=True)
        memo.clear()


if __name__ == "__main__":
    main()
