#!/usr/bin/env python3
"""Recheck the four P positions that solve16.c takes from the literature:
{8,10,22}, {8,10,12,14}, {8,12,18,22}, {8,12,26,30}.

  python3 long_positions.py              the four positions (a few seconds)
  python3 long_positions.py 8 10 22      a small position of even numbers with greatest common divisor 2

In each of them infinitely many odd numbers can be named, and the half is not symmetric, so the Quiet
End Theorem does not help. The outcomes of the odd moves are periodic instead, and this program finds
an exact repeat. method.md, section 6, states and proves the criterion (Lemma 5). Everything is worked
out from the rules: a position is the set of numbers that may no longer be named, stored as the bits of
an integer, and naming x adds x again and again. No code is shared with solve16.c.

The exit code is 0 if all four are P."""
import sys


def closure(numbers, top):
    """The sums of the given numbers (0 included) below top, as bits."""
    m = 1
    for x in numbers:
        m = name(m, x, top)
    return m


def name(m, x, top):
    """The position after x is named."""
    while x < top:
        m |= m << x & (1 << top) - 1
        x *= 2
    return m


def every_other(m, start):
    """The set {i : start + 2i in m}, as bits."""
    r, i = 0, 0
    m >>= start
    while m:
        r |= (m & 1) << i
        m >>= 2
        i += 1
    return r


def gaps(m, top):
    return [x for x in range(1, top) if not m >> x & 1]


def solve(gens, limit):
    """Outcomes of all positions that contain gens and an odd number up to limit, then the repeat."""
    half = [g // 2 for g in gens]
    F = max(gaps(closure(half, 400), 400))          # the largest gap of the half
    top = limit + 4 * F + 8                         # everything from here on is in every position
    base = closure(gens, top)
    even = [base]                                   # the all-even positions that contain gens
    for m in even:
        for x in range(2, 2 * F + 1, 2):
            if not m >> x & 1 and name(m, x, top) not in even:
                even.append(name(m, x, top))
    is_p = {}
    pset = {}                                       # (even part, t) -> its P positions in layer t
    evens = sum(1 << x for x in range(0, top, 2))
    for t in range(3, limit + 1, 2):
        layer, todo = set(), [name(base, t, top)]
        while todo:                                 # all positions whose least odd number is t
            m = todo.pop()
            if m in layer:
                continue
            layer.add(m)
            for x in gaps(m, t + 2 * F + 2):
                if x > 1 and (x % 2 == 0 or x > t):
                    todo.append(name(m, x, top))
        for m in sorted(layer, key=lambda m: -bin(m).count("1")):
            win = any(is_p[name(m, x, top)] for x in gaps(m, t + 2 * F + 2) if x > 1)
            is_p[m] = not win
            if not win:
                odd_part = every_other(m, t) & (1 << F + 1) - 1     # it contains everything above F
                pset.setdefault((m & evens, t), set()).add(odd_part)
    largest = {m: max(gaps(every_other(m, 0), top // 2), default=0) for m in even}
    odd_win = {m: [t for t in range(3, limit + 1, 2) if is_p[name(m, t, top)]] for m in even}

    def state(t):
        """What decides layer t and all later ones, once t > 3F."""
        return [([pset.get((m, t - 2 * d), set()) for d in range(1, largest[m] + 1)],
                 any(v <= t - 2 * largest[m] - 2 for v in odd_win[m])) for m in even]

    seen = []
    repeat = None
    for t in range(3 * F + 2 | 1, limit + 1, 2):
        s = state(t)
        for u, r in seen:
            if r == s:
                repeat = (u, t)
                break
        if repeat:
            break
        seen.append((t, s))
    outcome, reply = {}, {}
    for m in sorted(even, key=lambda m: -bin(m).count("1")):
        to_p = [x for x in range(2, 2 * F + 1, 2) if not m >> x & 1 and outcome[name(m, x, top)] == "P"]
        wins = odd_win[m][:1] + to_p[:1]
        outcome[m] = "N" if wins else "P" if repeat else "?"
        reply[m] = wins[0] if wins else None
    kids = [(x, reply[name(base, x, top)]) for x in range(2, 2 * F + 1, 2) if not base >> x & 1]
    return outcome[base], reply[base], repeat, kids, len(even), len(is_p)


def main():
    given = [int(x) for x in sys.argv[1:]]
    jobs = [(given, 401)] if given else [([8, 10, 22], 61), ([8, 10, 12, 14], 35),
                                         ([8, 12, 18, 22], 93), ([8, 12, 26, 30], 333)]
    bad = 0
    for gens, limit in jobs:
        out, by, repeat, kids, halves, n = solve(gens, limit)
        print("{%s} %s" % (",".join(map(str, gens)), {"?": "undecided"}.get(out, out)) + (" by %d" % by if by else ""))
        print("  %d all-even positions, %d positions with an odd number up to %d" % (halves, n, limit))
        if out == "P":
            print("  no odd move up to %d wins, and the layers repeat exactly from %d on with period %d"
                  % (limit, repeat[0], repeat[1] - repeat[0]))
            print("  even moves and winning replies: " + ", ".join("%d by %d" % k for k in kids))
        bad += out != "P" and not given
    return bad


if __name__ == "__main__":
    sys.exit(main())
