#!/usr/bin/env python3
"""Tests the tables behind every-a.md by playing Chomp straight from the definition.

usage: python3 play.py small.txt large.txt a games [seed]
   or: python3 play.py small.txt large.txt other.txt ...

The first two files are the tables that columns.c writes for two widths A and A + 2. They are
extended to the width a = A, A+2, A+4, ... by repeating a pair of columns, as in closure.c.

In the second form the other files are tables that columns.c has written for other widths. The
program checks that the extended tables accept exactly the same words.

In the first form everything else uses only the definition of the game: positions are sets of
numbers, stored as the bits of one integer, and a move x removes x + S. The program
 1. asks the tables about every opening from a to the one claimed to be the least winning one:
    only the last may leave a lost position;
 2. plays random games from there. In every position that the tables call lost it tries all moves,
    and none may lead to a position called lost. In the position after a random move there must be a
    reply to a position called lost; one of these is chosen at random. The game ends when only 0 is
    left for the opponent. After each random move it also makes a second random move in place of a
    good reply and checks that the resulting position is judged correctly in the same way.
"""
import random
import sys


def load(name):
    with open(name) as f:
        a, c, x = map(int, f.readline().split())
        tables = {}
        for line in f:
            k, j, n = map(int, line.split())
            assert j == len(tables.setdefault(k, []))
            tables[k].append([tuple(map(int, f.readline().split())) for _ in range(n)])
    return a, c, x, tables


def marks(rows, column, names):
    """One name for each state before the column, equal exactly if the same words can follow."""
    after = [1]
    for table in reversed(rows[column:]):
        after = [names.setdefault(tuple(0 if s < 0 else after[s] for s in row), len(names) + 2) for row in table]
    return after


def extend(small, large, a, near):
    """The tables of every layer at width a."""
    A, tables, bigger = small[0], small[3], large[3]
    for p in range(near, A):
        names, match = {}, {}
        for k in tables:
            if tables[k][:p] != bigger[k][:p]:
                break
            u, v = marks(tables[k], p, names), marks(bigger[k], p + 2, names)
            if len(set(u)) < len(u) or sorted(u) != sorted(v):
                break
            match[k] = [u.index(m) for m in v]        # state i before p+2 is state match[i] before p
        else:
            break
    else:
        sys.exit("no pair of columns repeats")
    out = {}
    for k in tables:
        turn = [tuple(s if s < 0 else match[k][s] for s in row) for row in bigger[k][p + 1]]
        out[k] = tables[k][:p] + [bigger[k][p], turn] * ((a - A) // 2) + tables[k][p:]
    return p, out


def compare(small, large, files):
    for name in files:
        a, c, x, direct = load(name)
        extended, names = extend(small, large, a, c - 1)[1], {}
        same = [k for k in direct if marks(direct[k], 0, names) == marks(extended[k], 0, names)]
        print("a = %d: the same words are accepted in %d of %d layers" % (a, len(same), len(direct)))
        if len(same) < len(direct):
            sys.exit("DIFFERENT")


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    small, large = load(sys.argv[1]), load(sys.argv[2])
    if not sys.argv[3].isdigit():
        return compare(small, large, sys.argv[3:])
    a, games = int(sys.argv[3]), int(sys.argv[4])
    random.seed(int(sys.argv[5]) if len(sys.argv) > 5 else 1)
    A, c, x, _ = small
    if large[0] != A + 2 or large[1] != c or a < A or (a - A) % 2:
        sys.exit("a must be A, A+2, A+4, ...")
    p, tables = extend(small, large, a, c - 1)
    best = (x // A) * a + a - (A - x % A)
    print("a = %d: columns %d and %d repeated %d times, claimed opening %d" % (a, p, p + 1, (a - A) // 2, best))

    size = best + 3 * a
    inS = [True] + [False] * (size - 1)
    for n in range(a, size):
        inS[n] = any(inS[n - g] for g in range(a, 2 * a - c + 1))
    S = sum(1 << n for n in range(size) if inS[n])
    full = (1 << size) - 1
    take = lambda left, y: left & ~(S << y) & full
    numbers = lambda left: [y for y in range(1, left.bit_length()) if left >> y & 1]

    def called_lost(left):
        """The verdict of the tables. Row by row: which elements of S are gone?"""
        height = []
        for i in range(a):
            q = 1
            while not inS[q * a + i] or left >> (q * a + i) & 1:
                q += 1
            height.append(q)
        k = min(height)
        state = 0
        for j in range(a):
            state = tables[k][j][state][height[j] - k]
            if state < 0:
                return False
        return True

    winning = [y for y in range(a, best + 1) if inS[y] and called_lost(take(S, y))]
    print("openings up to %d that leave a position called lost: %s" % (best, winning))
    if winning != [best]:
        sys.exit("WRONG: a smaller opening, or none")

    positions = moves = 0

    def check(left):
        """Compare the verdict on this position with the verdicts after each of its moves."""
        nonlocal positions, moves
        lost = called_lost(left)
        good = [y for y in numbers(left) if called_lost(take(left, y))]
        positions += 1
        moves += len(numbers(left))
        if lost == bool(good):
            sys.exit("WRONG verdict in the position with these numbers left: %s" % numbers(left))
        return good

    for _ in range(games):
        left = take(S, best)
        while True:
            if check(left):
                sys.exit("WRONG: a lost position with a good move")
            if left == 1:
                break
            left = take(left, random.choice(numbers(left)))
            good = check(left)
            if left != 1:
                check(take(left, random.choice(numbers(left))))
            left = take(left, random.choice(good))
    print("%d random games won; %d positions checked against all of their %d moves" % (games, positions, moves))


if __name__ == "__main__":
    main()
