# Positions that contain 5

By Dylan Ireland, December 2026. Not peer reviewed.

Sylver coinage is a game invented by John Conway. Two players take turns naming positive integers. A
number may not be named if it is a sum of numbers already named, repeats allowed. Whoever names 1
loses. A position is given by the numbers named so far, for example {5,181,184}. A P position is a
position in which the player to move loses against best play, so the previous player wins. Every
other position is an N position.

This folder holds the proof that {5,181,184} is a P position, and the programs and lists behind the
tables of the [paper](../paper/). All commands below are run in this folder, `five/`.

## Check the main claim

    python3 verify.py

You need Python 3.6 or later (it was run with 3.9 to 3.14) and nothing else. The check takes about 4
seconds and 15 MB of memory, and ends with

    PROVED: {5,181,184} is a P position.
    13853 positions and 1469323 moves checked in 3.6 seconds.

The proof is the file `data/certificate_5_181_184.txt.gz`. It lists 13,853 positions, one per line.
For every number that the player to move could name there, except 1, the line gives a reply: the
number that the opponent names next. The last position is {5,181,184}. The program works out from the
rules which numbers may be named. Then it checks that each reply is allowed and leads to the position
of an earlier line. So the opponent can answer every move, and in the end the player to move has to
name 1. The program trusts nothing in the file and uses no theorem about the game. Its header
describes the file and gives the argument in full.

There is a short form of the proof, `data/positions_5_181_184.txt`: the same positions as plain text,
without the replies. The program then looks for the replies itself, which takes about a minute:

    python3 verify.py data/positions_5_181_184.txt

To see that the check can fail, run `python3 test_verify.py`. It tries 21 altered versions: copies of
the two files with one number of a position, one reply, the last line or something else changed, and
the right file with a wrong claim. `verify.py` rejects all of them.

## More words

The rest of this page and the programs also use these words.

- A gap of a position is a positive integer that is not a sum of its numbers. The gaps are the
  numbers that may be named next.
- A move wins if it leads to a P position.
- The least sums of a position that contains 5 are the four numbers w1, w2, w3, w4, where wr is the
  least sum of its numbers that leaves the remainder r on division by 5. Together with 0 they are
  called the Apery set of the position with respect to 5. A number with remainder r is a gap exactly
  when it is less than wr, so the least sums describe the position completely.
- The box K is the set of all positions that contain 5 and have least sums up to 5K + 4. A move never
  raises a least sum, so play stays inside the box.

A position {5,a,b} in which no number is a sum of the others has one of three shapes:

| shape | least sums | Guy's questions |
|---|---|---|
| I | a, 2a, b, 2b (written with a < b) | 15 and 18 |
| II | a, 2a, b, a + b | 16 |
| III | a, 2a, 3a, b | 17 and 19 |

## What the results say

Question 18 of Richard Guy's twenty questions (1976) asks whether a and b always differ by 1 or 2 in
the P positions of shape I. The least sums of {5,181,184} are 181, 362, 184 and 368, so it has shape
I with a = 181 and b = 184, and the difference is 3. The answer is no. This is proved, by the
certificate above.

It is the smallest counterexample: every P position of shape I with a smaller a or a smaller b has
difference 1 or 2. This is confirmed by three independent programs, not proved: they solved the box
K = 160, which holds every such position.

The rest of the data concerns questions 15, 16, 17 and 19, which stay open. The paper discusses it.

## Files

| file | content | command that writes it | grade |
|---|---|---|---|
| `data/certificate_5_181_184.txt.gz` | 13,853 positions, with 1,469,323 replies | `./rule5 73 all \| python3 make_certificate.py 5 181 184` | proved: `verify.py` checks it |
| `data/positions_5_181_184.txt` | the same positions, without the replies | the same | proved: `verify.py` checks it |
| `data/pairs_K420.txt` | all 751 P positions {5,a,b} with a, b > 5 in the box K = 420 | `./rule5 420` | confirmed by 3 independent programs: `solve5.c`, `table5.c`, `rule5.c` |
| `data/pairs_K640.txt` | all 1,113 in the box K = 640 | `./rule5 640` | confirmed by 2 independent programs: `table5.c`, `rule5.c` |
| `data/boxes.txt` | the size of each box, its number of P positions and a checksum, as each program printed them | the three C programs | one line for each run |
| `data/counts.md` | the tables of the paper | `python3 tables.py` | given with each table |

A line of the two lists of pairs is a shape, then a, then b. {2,3} and {4,5,11} are left out; no
other P position {5,a,b} has a number below 5.

## Programs

| program | method |
|---|---|
| `solve5.c` | The slow one, straight from the definition: it finds a P position by trying every move, and for every N position it finds a move that wins. |
| `table5.c` | One bit for each position of the box. Every P position marks all positions from which one move leads to it. |
| `rule5.c` | The line rule: positions fall into lines, a line holds at most one P position, and the P positions of at most twelve lines decide a position. No table of positions. The proof is in its header and in the paper. |
| `make_certificate.py` | Writes the two certificate files from a list of P positions. It does not have to be trusted. |
| `verify.py` | Checks a certificate. |
| `test_verify.py` | Tries to fool `verify.py`. |
| `tables.py` | Prints `data/counts.md`. |

The three C programs find the P positions in different ways and share no code for the game itself.
`solve5.c` and `rule5.c` read the command line and print the result with the same few lines. All
three print the same checksum, a sum over all P positions of the box. Runs that print the same
checksum have, for all practical purposes, found the same P positions.

## Commands

    cc -O2 -o solve5 solve5.c
    cc -O2 -o rule5 rule5.c
    cc -O2 -o table5 table5.c -lpthread

| command | result | time | memory |
|---|---|---|---|
| `python3 verify.py` | checks the certificate | 4 s | 15 MB |
| `python3 verify.py data/positions_5_181_184.txt` | checks the short form | 1 min | 86 MB |
| `python3 test_verify.py` | tries 21 altered versions, and the 2 unaltered files | 3 min | 120 MB |
| `./rule5 73 all \| python3 make_certificate.py 5 181 184` | the two certificate files, in the current folder | 1 min | 130 MB |
| `./solve5 160` | the 277 pairs in the box K = 160 | 33 s | 88 MB |
| `./solve5 320` | the 563 pairs in the box K = 320 | 13 min | 986 MB |
| `./solve5 420` | `data/pairs_K420.txt` | 48 min | 2.4 GB |
| `./rule5 160` | the 277 pairs in the box K = 160 | 8 s | 37 MB |
| `./rule5 420` | `data/pairs_K420.txt` | 6 min | 390 MB |
| `./rule5 640` | `data/pairs_K640.txt` | 31 min | 1.3 GB |
| `./table5 420 4 pairs.txt` | `data/pairs_K420.txt`, as pairs.txt | 1 min | 1.0 GB |
| `./table5 640 4 pairs.txt` | `data/pairs_K640.txt`, as pairs.txt | 8 min | 4.7 GB |
| `python3 tables.py` | `data/counts.md` | 1 s | 37 MB |

The times were measured on an 8-core desktop computer (AMD Ryzen 7 5800X) that was busy with other
work. `table5` used four threads, the other programs one. A program that prints a list prints it on
the standard output, and the size of the box, the number of P positions and the checksum on the
error stream. Compare these with `data/boxes.txt`. To compare a list, for example:

    ./rule5 420 | cmp - data/pairs_K420.txt

Another version of Python can pack the `.gz` file into slightly different bytes. Then compare the
unpacked text; `data/counts.md` gives its SHA-256 hash.

`make_certificate.py` and `verify.py` also work for other P positions {5,a,b}. The box has to hold
the position: 5K + 4 must be at least its largest least sum. For example, the next pair of shape I
with difference 3 is (206,209), with largest least sum 418:

    ./rule5 83 all | python3 make_certificate.py 5 206 209
    python3 verify.py certificate_5_206_209.txt.gz 5 206 209

The first command takes about 2.5 minutes and 210 MB, the second about 10 seconds and 18 MB.

## Earlier work

- E. R. Berlekamp, J. H. Conway and R. K. Guy, *Winning Ways for Your Mathematical Plays*, chapter
  18 (volume 2, 1982, pages 586 to 590 and 602). Page 602 sorts the P positions {5,a,b} into the
  three shapes and says that in shape I the numbers seem always to differ by 1 or 2. Page 587 lists
  the pairs known then, up to about 90 in shape I. Page 590 gives a recipe for computing the P
  positions that contain 5, without a proof. The line rule is an exact form of that recipe.
- R. K. Guy, Twenty questions concerning Conway's Sylver coinage, *American Mathematical Monthly* 83
  (1976), 634-637. We know the questions from George Sicherman's
  [transcription](https://sicherman.net/sylver/20q.html).
- George Sicherman's [list of winning moves](https://sicherman.net/sylver/mnlist.html) from the
  positions {5,n} up to n = 39. All 28 entries agree with our results. The one for n = 11 is
  {4,5,11}, which the lists leave out.
