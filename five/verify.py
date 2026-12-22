#!/usr/bin/env python3
"""verify.py: checks the proof that {5,181,184} is a P position of Sylver coinage.

Run:     python3 verify.py                      the certificate in data/, about 4 seconds
         python3 verify.py FILE                 another certificate for the same position
         python3 verify.py FILE 5 206 209       a certificate for another position
Input:   a certificate as described below, plain text or gzip (then the name ends in .gz).
Output:  PROVED, or REJECTED and the reason. The exit code is 0 or 1.

The game. Two players take turns naming positive integers. A number may not be named if it is a
sum of numbers already named, repeats allowed. Whoever names 1 loses. A position is given by the
numbers named so far. It is a P position if the player to move loses against best play.

Positions. A gap of a position is a positive integer that is not a sum of its numbers. The gaps
are the numbers that may still be named, so only the set of sums matters. Naming x turns this
set into the set of all s + jx, where s is an old sum and j = 0, 1, 2, ...
From some number on, called the limit below, every number is a sum of 5, 181 and 184. That stays
true when more numbers are named. So the program only keeps the sums below the limit. It keeps
them in one integer whose bit n is 1 if n is a sum.

The certificate. A line that begins with # is a comment. Every other line is a position: its
numbers in increasing order. After a colon there may be replies, one for each gap x >= 2 of the
position, in increasing order of x. If there is no colon, the program looks for the replies.

What is checked. Nothing in the file is trusted. For every line the program checks that
 (a) the numbers are increasing and at least 2, none is a sum of the ones before it, and 5, 181
     and 184 are sums of them, so that this is a position that can come after {5,181,184};
 (b) for every gap x >= 2 of the position there is a reply y >= 2 that is still a gap when x has
     been named, and naming x and then y gives the position of an earlier line.
Then it checks that {5,181,184} is the position of one of the lines.

Why this is a proof. The player to move loses in the position of every line. To see this, go
through the lines in order and suppose that it holds for all earlier lines. The player to move
names 1 and loses, or names a gap x >= 2. Then the opponent names the reply y, which is a legal
move and is not 1. Now the same player has to move in the position of an earlier line, and
loses. So every line is a P position, and {5,181,184} is one of them.

The numbers 1, 2 and 3. Naming 1 loses. So (b) asks for no reply to 1, and 1 is never accepted
as a reply. The moves 2 and 3 get no special treatment. The first line of a certificate can only
be {2,3}, the one position whose only gap is 1. In {5,181,184} the reply to 2 is 3, the reply to
3 is 2, and both lead to {2,3}.
"""

import functools
import gzip
import math
import os
import sys
import time
import zlib

FOLDER = os.path.dirname(os.path.abspath(__file__))
CERTIFICATE = os.path.join(FOLDER, "data", "certificate_5_181_184.txt.gz")
CLAIM = [5, 181, 184]


def find_limit(numbers):
    """The least n above the given numbers such that the last m numbers before n are sums of them,
    where m is the least given number. Then n and all later numbers are sums too: add m again
    and again."""
    if min(numbers) < 2 or functools.reduce(math.gcd, numbers) != 1:
        raise ValueError("the position of the claim has no gaps or infinitely many")
    is_sum = [True]
    while len(is_sum) <= max(numbers) or not all(is_sum[-min(numbers):]):
        n = len(is_sum)
        is_sum.append(any(n >= g and is_sum[n - g] for g in numbers))
    return len(is_sum)


def name(sums, x, limit):
    """The sums below the limit after x has been named. The loop adds the numbers s + x to the
    old sums s, then all s + 2x and s + 3x, then all s + 4x to s + 7x, and so on."""
    step = x
    while step < limit:
        sums |= sums << step
        step *= 2
    return sums & ((1 << limit) - 1)


def find_position(numbers, claim, limit):
    """Check (a). Returns the sums below the limit."""
    sums = 1                                                    # 0 is a sum, the empty one
    last = 1
    for n in numbers:
        if not last < n < limit:
            raise ValueError(f"{n} is not between {last} and the limit {limit}")
        if sums >> n & 1:
            raise ValueError(f"{n} is a sum of the numbers before it")
        sums = name(sums, n, limit)
        last = n
    for n in claim:
        if not sums >> n & 1:
            raise ValueError(f"{n} is not a sum of the numbers of this line")
    return sums


def check(lines, claim):
    """Checks every line and the claim. Returns the number of positions and of moves."""
    limit = find_limit(claim)
    proved = set()                      # the positions of the lines checked so far
    answered = set()                    # positions after a move x for which a reply was found
    moves = 0

    def check_line(line):
        numbers, colon, replies = line.partition(":")
        position = find_position([int(n) for n in numbers.split()], claim, limit)
        gaps = [x for x in range(2, limit) if not position >> x & 1]
        replies = [int(y) for y in replies.split()]
        if colon and len(replies) != len(gaps):
            raise ValueError(f"{len(replies)} replies for {len(gaps)} gaps")
        for i, x in enumerate(gaps):
            after_x = name(position, x, limit)
            if colon:
                y = replies[i]
                if not 2 <= y < limit or after_x >> y & 1:
                    raise ValueError(f"{y} is not a legal reply to {x}")
                if name(after_x, y, limit) not in proved:
                    raise ValueError(f"{x} and the reply {y} do not lead to an earlier line")
            elif after_x not in answered:
                if not any(name(after_x, y, limit) in proved
                           for y in range(2, limit) if not after_x >> y & 1):
                    raise ValueError(f"no reply to {x} leads to an earlier line")
                answered.add(after_x)
        proved.add(position)
        return len(gaps)

    for number, line in enumerate(lines, 1):
        if not line.startswith("#"):
            try:
                moves += check_line(line)
            except ValueError as reason:
                raise ValueError(f"line {number}: {reason}")
    if find_position(claim, claim, limit) not in proved:
        raise ValueError("the position of the claim is not in the file")
    return len(proved), moves


def main():
    start = time.time()
    path = sys.argv[1] if len(sys.argv) > 1 else CERTIFICATE
    try:
        claim = sorted(int(n) for n in sys.argv[2:]) or CLAIM
        with (gzip.open if path.endswith(".gz") else open)(path, "rt", encoding="ascii") as lines:
            positions, moves = check(lines, claim)
    except (ValueError, OSError, EOFError, zlib.error) as reason:
        print(f"REJECTED: {reason}")
        return 1
    print(f"PROVED: {{{','.join(map(str, claim))}}} is a P position.")
    print(f"{positions} positions and {moves} moves checked in {time.time() - start:.1f} seconds.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
