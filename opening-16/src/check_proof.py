#!/usr/bin/env python3
"""Check the logic of a proof written by solve16.c, without trusting the program.

  python3 check_proof.py PROOF.json ODD.csv [--leaves FILE] [--replay G]
  python3 check_proof.py PROOF.json                       without the odd moves of the third line below

PROOF.json is written by "solve16 scan ... --json", ODD.csv by "--odd". The program checks that every
legal move from every P position of the proof has an answer:
  - an even move 2g: the position after it is in the file and is N;
  - an odd move v that is not in the half: ODD.csv has a reply;
  - an odd move v > 1 in the half: the half is symmetric, so the Quiet End Theorem applies;
  - the move 1 loses at once;
and that the winning move given for every N position is legal and leads to a P position of the file,
or to a position with greatest common divisor 1. Those finite positions are the leaves: the proof is
right if every leaf is a P position. The number of leaves is printed, and --leaves writes them out,
one per line, with the largest number that can still be named.

--replay G solves every leaf with at most G gaps again, by trying all moves from the rules. For the
proof of {16,44,106}, G = 40 takes 3 seconds and G = 50 about a minute and a half. Beyond that a faster
program is needed."""
import csv
import json
import sys
from functools import reduce
from math import gcd

PUBLISHED = {(8, 10, 22), (8, 10, 12, 14), (8, 12, 18, 22), (8, 12, 26, 30)}


def sums(gens, top):
    m = 1
    for g in gens:
        while g < top:
            m |= m << g & (1 << top) - 1
            g *= 2
    return m


def gaps(gens):
    """The numbers that are not sums of gens, which must have greatest common divisor 1."""
    least, top = min(gens), 64
    while True:
        m = sums(gens, top)
        out = [x for x in range(top) if not m >> x & 1]
        if not out or out[-1] + least < top:        # least sums in a row: all larger numbers follow
            return out
        top *= 2


def smallest(gens):
    """The least set of numbers that generates the same position."""
    out = []
    for g in sorted(set(gens)):
        if not out or not sums(out, g + 1) >> g & 1:
            out.append(g)
    return tuple(out)


def fail(text):
    sys.exit("NOT A PROOF: " + text)


def replay(gens):
    """Is this position P? From the rules, with no theorem. Positions are sets of gaps."""
    top = max(gaps(gens)) + 1
    full = (1 << top) - 1
    known = {}

    def is_p(m):
        if m in known:
            return known[m]
        free = [x for x in range(2, top) if not m >> x & 1]
        out = True
        for x in free:
            c, y = m, x
            while y < top:
                c |= c << y & full
                y *= 2
            if is_p(c):
                out = False
                break
        known[m] = out
        return out

    return is_p(sums(gens, top))


def main():
    args = sys.argv[1:]
    option = {}
    for name in ("--leaves", "--replay"):
        if name in args:
            i = args.index(name)
            option[name] = args[i + 1]
            del args[i:i + 2]
    if len(args) not in (1, 2):
        sys.exit(__doc__)
    proof = json.load(open(args[0]))
    odd = {}
    for row in csv.DictReader(open(args[1])) if len(args) == 2 else []:
        odd[tuple(map(int, row["position"].split())), int(row["odd_move"])] = int(row["winning_reply"])
    entry = {}
    for e in proof["proof"]:
        p = tuple(e["position"])
        if p != smallest(p) or p in entry or any(x % 2 for x in p) or reduce(gcd, p) != 2:
            fail("bad position %s" % (p,))
        entry[p] = e["outcome"], e["by"]
    root = smallest(int(x) for x in proof["position"].strip("{}").split(","))
    if entry.get(root, ("",))[0] != proof["outcome"]:
        fail("the outcome of %s is not proved in the file" % (root,))

    leaves, cited, count = {}, set(), {"P": 0, "N": 0}
    todo, seen = [root], {root}

    def need(p, outcome):
        if entry.get(p, ("",))[0] != outcome:
            fail("%s should be %s" % (p, outcome))
        if p not in seen:
            seen.add(p)
            todo.append(p)

    while todo:
        p = todo.pop()
        outcome, by = entry[p]
        half_gaps = [] if p == (2,) else gaps([x // 2 for x in p])
        count[outcome] += 1
        if by == "published":
            if p not in PUBLISHED or outcome != "P":
                fail("%s is not one of the four published positions" % (p,))
            cited.add(p)
        elif outcome == "P":
            if 2 * len(half_gaps) != max(half_gaps) + 1:
                fail("the half of %s is not symmetric" % (p,))
            for g in half_gaps:
                need(smallest(p + (2 * g,)), "N")
                if g % 2 and g > 1 and len(args) == 2:
                    y = odd.get((p, g), 0)
                    if y < 2 or smallest(p + (g, y)) == smallest(p + (g,)):
                        fail("no legal reply to %d in %s" % (g, p))
                    leaves.setdefault(smallest(p + (g, y)), (p, g, y))
        else:
            y = int(by)
            if y % 2:
                if y < 3:
                    fail("bad move %d in %s" % (y, p))
                leaves.setdefault(smallest(p + (y,)), (p, y))
            else:
                if y // 2 not in half_gaps:
                    fail("%d is not legal in %s" % (y, p))
                need(smallest(p + (y,)), "P")
    if len(seen) != len(entry):
        fail("%d positions of the file are not used" % (len(entry) - len(seen)))

    size = {q: gaps(q) for q in leaves}
    if len(args) == 2:
        print("{%s} is %s if the leaves are P." % (",".join(map(str, root)), proof["outcome"]))
    else:
        print("Even moves only: without ODD.csv the odd moves from the P positions are not checked.")
    print("%d positions with even numbers only: %d P (%d of them published), %d N"
          % (len(entry), count["P"], len(cited), count["N"]))
    print("published positions used: " + (", ".join("{%s}" % ",".join(map(str, c)) for c in sorted(cited)) or "none"))
    print("%d leaves; the largest has %d gaps, up to %d"
          % (len(leaves), max(map(len, size.values())), max(max(s) for s in size.values())))
    order = sorted(leaves, key=lambda q: (len(size[q]), q))
    if "--leaves" in option:
        with open(option["--leaves"], "w") as f:
            f.write("position,gaps,largest_gap,reached_from,moves\n")
            for q in order:
                f.write("%s,%d,%d,%s,%s\n" % (" ".join(map(str, q)), len(size[q]), max(size[q]),
                                              " ".join(map(str, leaves[q][0])), " ".join(map(str, leaves[q][1:]))))
    if "--replay" in option:
        sys.setrecursionlimit(10000)
        small = [q for q in order if len(size[q]) <= int(option["--replay"])]
        for q in small:
            if not replay(q):
                fail("the leaf %s is N" % (q,))
        print("%d leaves replayed from the rules: all P" % len(small))


if __name__ == "__main__":
    main()
