#!/usr/bin/env python3
"""make_certificate.py: writes the certificates that verify.py checks.

Run:     ./rule5 73 all | python3 make_certificate.py 5 181 184
Input:   all P positions of a box, as rule5 and solve5 print them with "all". The box K has to hold
         the given position: 5K + 4 is at least the largest of its four least sums. For
         {5,181,184} this is 368, so K = 73 is enough.
Output:  two files in the current folder. certificate_5_181_184.txt.gz lists positions with a
         reply to every move, positions_5_181_184.txt lists the same positions without replies.
Time and memory for {5,181,184}: about a minute, 130 MB.

How the positions are chosen. The given position is in the list. For every position in the list
and every move x >= 2 from it, the reply is the least y >= 2 such that naming x and then y gives
a P position, and that P position is in the list too. Nothing else is.

Nobody has to trust this program or its input, because verify.py checks the result from scratch.
"""

import gzip
import sys

from verify import find_limit, name

HEADER = """\
# A proof that {claim} is a P position of Sylver coinage: the player to move loses.
# To check it, run: python3 verify.py data/{file}{numbers}
# verify.py also explains the game, this format, and why the check is a proof.
#
# Every line below is a P position, given by its numbers in increasing order.{about_replies}
# If the player to move in the position of a line names a number x >= 2, the opponent has a reply
# y >= 2 after which the numbers named so far give the position of an earlier line. So the
# opponent can answer every move, and in the end the player has to name 1, which loses.
# The first line is {{2,3}}, where only 1 is left to name. The last line is {claim}.
#{example}
# Positions: {positions}. Moves x >= 2 from them: {moves}.
#
# Dylan Ireland, 2026
"""
ABOUT_REPLIES = """
# After the colon come the replies, one for each number x >= 2 that may still be named, in
# increasing order of x."""
EXAMPLE = """
# Example: in {4,5,11} the numbers 1, 2, 3, 6 and 7 may still be named. The line "4 5 11: 3 2 7 6"
# says that the reply to 2 is 3, the reply to 3 is 2, the reply to 6 is 7, the reply to 7 is 6.
#"""


def main():
    claim = sorted(int(n) for n in sys.argv[1:])
    limit = find_limit(claim)

    def position_of(numbers):
        sums = 1
        for n in numbers:
            sums = name(sums, n, limit)
        return sums

    def numbers_of(position):
        """The least numbers that give the position: each sum that the smaller ones do not give."""
        numbers, sums = [], 1
        for n in range(2, limit):
            if position >> n & 1 and not sums >> n & 1:
                numbers.append(n)
                sums = name(sums, n, limit)
        return numbers

    def moves_from(position):
        return [x for x in range(2, limit) if not position >> x & 1]

    def count_gaps(position):
        return limit - bin(position).count("1")

    p_positions = {position_of([5] + [int(w) for w in line.split()]) for line in sys.stdin}
    root = position_of(claim)
    if root not in p_positions:
        sys.exit("The given position is not among the P positions that were read.")

    # A move and its reply leave fewer gaps, so positions with more gaps are treated first.
    reply = {}                              # the reply for each position after a move x
    listed = [set() for _ in range(limit)]  # the positions of the list, by their number of gaps
    listed[count_gaps(root)].add(root)
    for positions in reversed(listed):
        for position in positions:
            for x in moves_from(position):
                after_x = name(position, x, limit)
                if after_x in reply:
                    continue
                for y in range(2, limit):
                    if not after_x >> y & 1:
                        after_y = name(after_x, y, limit)
                        if after_y in p_positions:
                            break
                else:
                    sys.exit("A P position is missing from the input.")
                reply[after_x] = y
                listed[count_gaps(after_y)].add(after_y)

    short, full, moves = [], [], 0
    for positions in listed:
        for numbers, position in sorted((numbers_of(position), position) for position in positions):
            line = " ".join(map(str, numbers))
            replies = [reply[name(position, x, limit)] for x in moves_from(position)]
            moves += len(replies)
            short.append(line + "\n")
            full.append(line + ":" + "".join(f" {y}" for y in replies) + "\n")

    def header(file, about_replies="", example=""):
        return HEADER.format(
            claim="{" + ",".join(map(str, claim)) + "}", file=file, about_replies=about_replies,
            numbers="" if claim == [5, 181, 184] else " " + " ".join(map(str, claim)),
            example=example, positions=len(short), moves=moves)

    title = "_".join(map(str, claim))
    file_name = f"positions_{title}.txt"
    with open(file_name, "w") as file:
        file.write(header(file_name) + "".join(short))
    file_name = f"certificate_{title}.txt.gz"
    text = header(file_name, ABOUT_REPLIES, EXAMPLE) + "".join(full)
    with open(file_name, "wb") as file:
        with gzip.GzipFile(filename="", mode="wb", fileobj=file, mtime=0) as packed:
            packed.write(text.encode())


if __name__ == "__main__":
    main()
