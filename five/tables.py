#!/usr/bin/env python3
"""tables.py: prints data/counts.md, the numbers that the paper quotes, from the data files.

Run:     python3 tables.py > counts.md
Input:   in data/: boxes.txt, pairs_K420.txt, pairs_K640.txt and the two files for {5,181,184}.
Output:  the text of data/counts.md.
Time:    1 second.
The program stops with an error if two programs disagree about a box, or if the list of pairs for
K = 420 is not the part of the list for K = 640 with least sums up to 2104.
"""

import gzip
import hashlib
import os
import re

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")


def read(name):
    with open(os.path.join(DATA, name), "rb") as file:
        return file.read()


def read_pairs(name):
    lines = [line.split() for line in read(name).decode().splitlines()]
    return [(shape, int(a), int(b)) for shape, a, b in lines]


def largest_sum(shape, a, b):
    """the largest of the four least sums of {5,a,b}"""
    return {"I": max(2 * a, 2 * b), "II": max(2 * a, a + b), "III": max(3 * a, b)}[shape]


# the boxes: which programs solved them, and with what result
boxes = {}
for line in read("boxes.txt").decode().splitlines():
    if not line.startswith("#"):
        program, K, result = re.fullmatch(r"(\w+) K (\d+): (.*)", line).groups()
        boxes.setdefault(int(K), {})[program] = result
for K, results in boxes.items():
    assert len(set(results.values())) == 1, f"the programs disagree about K = {K}"


def programs(limit):
    """the programs that solved a box holding all positions with least sums up to the limit"""
    return sorted({p for K, results in boxes.items() if 5 * K + 4 >= limit for p in results})


def evidence(limit):
    names = programs(limit)
    return f"{len(names)} ({', '.join(names)})"


pairs = read_pairs("pairs_K640.txt")
assert read_pairs("pairs_K420.txt") == [p for p in pairs if largest_sum(*p) <= 2104]
shape = {s: [(a, b) for t, a, b in pairs if t == s] for s in ("I", "II", "III")}


def count(s, limit):
    return sum(1 for t, a, b in pairs if t == s and largest_sum(t, a, b) <= limit)


box_rows = []
for K in sorted(boxes):
    result = next(iter(boxes[K].values()))
    positions, losing, checksum = re.fullmatch(
        r"(\d+) positions, (\d+) P positions, checksum (\w+)", result).groups()
    box_rows.append(f"| {K} | {5 * K + 4} | {int(positions):,} | {int(losing):,} | "
                    + " | ".join(str(count(s, 5 * K + 4)) for s in ("I", "II", "III"))
                    + f" | {checksum} | {', '.join(sorted(boxes[K]))} |")

limits = [202, 402, 802, 1052, 1602]
difference_rows = []
for d in sorted({b - a for a, b in shape["I"]}) + ["all"]:
    chosen = [(a, b) for a, b in shape["I"] if d in (b - a, "all")]
    row = [str(sum(b <= limit for a, b in chosen)) for limit in limits]
    first = "({},{})".format(*chosen[0]) if d != "all" else ""
    difference_rows.append(f"| {d} | " + " | ".join(row) + f" | {first} |")
difference_rows.append("| programs | " + " | ".join(str(len(programs(2 * n))) for n in limits)
                       + " | |")

ratio_rows = []
for low in range(1, 1600, 100):
    chosen = [(a, b) for a, b in shape["II"] if low <= a <= low + 99]
    n, ratios = len(chosen), [b / a for a, b in chosen]
    ratio_rows.append(f"| {max(low, 6)}-{low + 99} | {n} | {sum(ratios) / n:.4f} | "
                      f"{min(ratios):.4f} | {max(ratios):.4f} | "
                      f"{sum(b - a for a, b in chosen) / n:.2f} | "
                      f"{sum(b > a for a, b in chosen)} |")

third = [f"({a},{b})" for a, b in shape["III"]]
third_rows = "\n".join(" ".join(third[i:i + 8]) for i in range(0, len(third), 8))
seen_by_all = sum(largest_sum("III", a, b) <= 2104 for a, b in shape["III"])

certificate = read("certificate_5_181_184.txt.gz")
text = gzip.decompress(certificate)
lines = [line for line in text.decode().splitlines() if not line.startswith("#")]
replies = sum(len(line.split(":")[1].split()) for line in lines)
short = read("positions_5_181_184.txt")


def file_row(name, content):
    return f"| {name} | {len(content):,} | {hashlib.sha256(content).hexdigest()} |"


print(f"""\
# Counts for the P positions that contain 5

This file is the output of `python3 tables.py`. ../README.md explains the words and the grades.

## The certificate for {{5,181,184}}

{len(lines):,} positions, one per line, and {replies:,} replies, one for every move x >= 2 from
every position.

| file | bytes | SHA-256 |
|---|---|---|
{file_row("certificate_5_181_184.txt.gz", certificate)}
{file_row("the same file, unpacked", text)}
{file_row("positions_5_181_184.txt", short)}

## Boxes

The box K holds all positions that contain 5 and have least sums up to 5K + 4. The columns I, II
and III count the P positions {{5,a,b}} of each shape in the box, with a, b > 5. That leaves out
{{2,3}} and {{4,5,11}}; no other P position {{5,a,b}} has a number below 5.

| K | least sums up to | positions | P positions | I | II | III | checksum | programs that agree |
|---|---|---|---|---|---|---|---|---|
{chr(10).join(box_rows)}

What a box can show. A pair that is found in a box is a P position, whatever the size of the box.
The box holds all positions of shape I with 2b <= 5K + 4, all of shape II with 2a <= 5K + 4 and
a + b <= 5K + 4, and all of shape III with 3a <= 5K + 4 and b <= 5K + 4. Shape II has b < 3a and
shape III has b < 4a. So for these two shapes the lists are complete for every a with
4a <= 5K + 4: a <= 526 for K = 420, a <= 801 for K = 640.

## Shape I (least sums a, 2a, b, 2b): number of pairs a < b by the difference b - a

| b - a | b <= {" | b <= ".join(map(str, limits))} | first pair |
|---|---|---|---|---|---|---|
{chr(10).join(difference_rows)}

The last row counts the programs that solved a box holding all pairs of the column.

## Shape II (least sums a, 2a, b, a + b): the ratio b/a by ranges of a

| a | pairs | mean b/a | least b/a | greatest b/a | mean b - a | pairs with b > a |
|---|---|---|---|---|---|---|
{chr(10).join(ratio_rows)}

For a <= 801 this is complete. For larger a it covers the pairs with a + b <= 3204. The pairs with
a <= 1052 are also in the box K = 420. Programs: {evidence(2104)} for these,
{evidence(3204)} for the others.

## Shape III (least sums a, 2a, 3a, b): all {len(third)} pairs (a,b) in the box K = 640

{third_rows}

For a <= 801 this is complete. The first {seen_by_all} pairs are also in the box K = 420. Programs:
{evidence(2104)} for these, {evidence(3204)} for the others.""")
