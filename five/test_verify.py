#!/usr/bin/env python3
"""test_verify.py: tries to fool verify.py with altered copies of the certificate.

Run:     python3 test_verify.py
Input:   the two files for {5,181,184} in data/. They are not changed; the altered copies go to a
         temporary folder.
Output:  one line for each copy with the answer of verify.py. The exit code is 0 if verify.py
         accepts the unaltered copies and rejects all others.
Time and memory: about 3 minutes, 120 MB.
"""

import gzip
import os
import subprocess
import sys
import tempfile

FOLDER = os.path.dirname(os.path.abspath(__file__))
FULL = os.path.join(FOLDER, "data", "certificate_5_181_184.txt.gz")
SHORT = os.path.join(FOLDER, "data", "positions_5_181_184.txt")

with gzip.open(FULL, "rt") as file:
    full = [line for line in file if not line.startswith("#")]
with open(SHORT) as file:
    short = [line for line in file if not line.startswith("#")]
with open(FULL, "rb") as file:
    packed = file.read()
middle = len(full) // 2


def changed(lines, i, new):
    """a copy of the lines with line i replaced by the list new"""
    lines = list(lines)
    lines[i:i + 1 or None] = new
    return lines


def with_reply(line, i, new):
    """the line with its reply number i replaced by the list new"""
    numbers, replies = line.split(":")
    replies = replies.split()
    replies[i:i + 1] = new
    return numbers + ": " + " ".join(replies) + "\n"


def with_larger_number(line):
    """the line with 5 added to the largest number of the position"""
    numbers, colon, replies = line.partition(":")
    numbers = numbers.split()
    numbers[-1] = str(int(numbers[-1]) + 5)
    return " ".join(numbers) + (colon + replies if colon else "\n")


# {5,6} is not a P position: naming 19 wins, because {5,6,19} is a P position. The moves 2, 3, 4, 7,
# 8, 9, 13 and 14 do have good replies, and they are given below. The reply 7 to 19 is made up.
after = next(i for i, line in enumerate(full) if line.startswith("5 6 19:")) + 1
false_full = full[:after] + ["5 6: 3 2 7 4 9 8 14 13 7\n"] + full[after:]
false_short = short[:after] + ["5 6\n"] + short[after:]

# In {5,181,184} the replies to 2, 3 and 4 are 3, 2 and 11. After 4 the number 6 may be named too,
# but {4,5,6} is not a P position, because naming 7 wins.
assert full[-1].startswith("5 181 184: 3 2 11 ")

COPIES = [
    # what was changed, the lines or bytes of the copy, the claim, should it pass?
    ("nothing", full, "", True),
    ("nothing (short form)", short, "", True),
    ("one number of one position",
     changed(full, middle, [with_larger_number(full[middle])]), "", False),
    ("one number of one position (short form)",
     changed(short, middle, [with_larger_number(short[middle])]), "", False),
    ("one reply: 6 instead of 11",
     changed(full, -1, [with_reply(full[-1], 2, ["6"])]), "", False),
    ("one reply: 1, which loses",
     changed(full, -1, [with_reply(full[-1], 0, ["1"])]), "", False),
    ("one reply: 5, which may not be named",
     changed(full, -1, [with_reply(full[-1], 0, ["5"])]), "", False),
    ("one reply: far too large",
     changed(full, -1, [with_reply(full[-1], 0, ["1000"])]), "", False),
    ("one reply left out", changed(full, -1, [with_reply(full[-1], 100, [])]), "", False),
    ("one reply too many",
     changed(full, -1, [with_reply(full[-1], 100, ["3", "3"])]), "", False),
    ("the last position: {5,181,183}",
     changed(full, -1, [full[-1].replace("5 181 184:", "5 181 183:")]), "", False),
    ("the last line left out", full[:-1], "", False),
    ("a line in the middle left out", changed(full, middle, []), "", False),
    ("the first line left out (short form)", short[1:], "", False),
    ("the last line moved to the top", full[-1:] + full[:-1], "", False),
    ("the lines in reverse order (short form)", short[::-1], "", False),
    ("{5,6} added, with a false reply to 19", false_full, "", False),
    ("{5,6} added (short form)", false_short, "", False),
    ("a number that is a sum: 5 181 184 186",
     changed(full, -1, [full[-1].replace("5 181 184:", "5 181 184 186:")]), "", False),
    ("nothing, but the claim is {5,181,183}", full, "5 181 183", False),
    ("nothing, but the claim is {5,206,209}", full, "5 206 209", False),
    ("the file cut off after 900000 bytes", packed[:900000], "", False),
    ("one byte of the file", packed[:500000] + bytes([packed[500000] ^ 1]) + packed[500001:], "", False),
]

mistakes = 0
with tempfile.TemporaryDirectory() as folder:
    for what, copy, claim, good in COPIES:
        path = os.path.join(folder, "copy.txt" + (".gz" if isinstance(copy, bytes) else ""))
        with open(path, "wb") as file:
            file.write(copy if isinstance(copy, bytes) else "".join(copy).encode())
        command = [sys.executable, os.path.join(FOLDER, "verify.py"), path] + claim.split()
        run = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        answer = run.stdout.decode().split("\n")[0] or "no answer"
        right = answer.startswith("PROVED" if good else "REJECTED") and run.returncode == (not good)
        mistakes += not right
        print(f"changed: {what}\n    {answer}{'' if right else '   <-- WRONG'}", flush=True)
print(f"{len(COPIES)} copies, {mistakes} wrong answers")
sys.exit(1 if mistakes else 0)
