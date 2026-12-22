# The evidence

Each folder here belongs to one P position. The folder [earlier](earlier) has the P positions that others
found first and that are confirmed here. The words used are explained in [../README.md](../README.md), the
lemmas are in [../method.md](../method.md), and programs A and B are described in the README.

| file | contents |
| --- | --- |
| proof.json | the proof file that program B, [src/solve16.c](../src/solve16.c), writes; explained below |
| odd.csv | for each P position in the proof file and each odd move that needs an answer, a winning reply |
| output.txt | what program B prints; the numbers do not change from run to run |
| program-a.csv | what program A found for the same positions, as far as its saved tables contain them: the outcome, the least odd winning move, the even winning moves, and all odd winning moves up to the end of its search |

{16,40,90,111} has finitely many moves, so it has no proof file. It has no folder yet either: only the C++
version of program B has been run on it so far.
For {16,40,84,98}, {16,40,90,100}, {16,40,76,110}, {16,40,90,108} and {16,40,76,106} only the C++
version of program B has been run so far. The proof file is from that run, and odd.csv and output.txt
are not there yet.
Positions with an odd number, such as {16,40,61,62} in the folder earlier, have no proof file either.
[answers-to-40.csv](answers-to-40.csv) lists one refutation of every even answer to 40 up to 122, except
118, with its first public source.

## {16,44,106} in full

The half H is the set of all sums of 8, 22 and 53. It has 56 gaps, the largest is 111, and
2 x 56 = 111 + 1, so H is symmetric. After 16, 44 and 106 the next player can name:

- 1, which loses at once;
- the 56 even numbers that are twice a gap of H;
- the 40 odd gaps of H above 1;
- any other odd number. All of these are in H, and they lose by the Quiet End Theorem (Lemma 4).

The next two tables give a winning reply to each of the 96 moves of the second and third kind. So
{16,44,106} is a P position if the positions in the last columns are P positions.

### The even moves

| move | position after it | reply | position after the reply |
| ---: | --- | ---: | --- |
| 2 | {2} | 3 | {2,3} |
| 4 | {4,106} | 6 | {4,6} |
| 6 | {6,16} | 7 | {6,7,16} |
| 8 | {8,44,106} | 14 | {8,14} |
| 10 | {10,16,44} | 9 | {9,10,16} |
| 12 | {12,16,106} | 43 | {12,16,43,106} |
| 14 | {14,16} | 8 | {8,14} |
| 18 | {16,18,44} | 5 | {5,16,18} |
| 20 | {16,20,44,106} | 13 | {13,16,20,44} |
| 22 | {16,22,106} | 12 | {12,16,22} |
| 24 | {16,24,44,106} | 10 | {10,16,24} |
| 26 | {16,26,44} | 25 | {16,25,26,44} |
| 28 | {16,28,106} | 50 | {16,28,50} |
| 30 | {16,30,44} | 40 | {16,30,40,44} |
| 34 | {16,34,44,106} | 51 | {16,34,44,51,106} |
| 36 | {16,36,44,106} | 78 | {16,36,44,78,106} |
| 38 | {16,38,44,106} | 131 | {16,38,44,106,131} |
| 40 | {16,40,44,106} | 79 | {16,40,44,79,106} |
| 42 | {16,42,44} | 29 | {16,29,42,44} |
| 46 | {16,44,46} | 42 | {16,42,44,46} |
| 50 | {16,44,50,106} | 19 | {16,19,44,50,106} |
| 52 | {16,44,52,106} | 47 | {16,44,47,52,106} |
| 54 | {16,44,54,106} | 33 | {16,33,44,54,106} |
| 56 | {16,44,56,106} | 19 | {16,19,44,56,106} |
| 58 | {16,44,58} | 11 | {11,16,58} |
| 62 | {16,44,62} | 28 | {16,28,62} |
| 66 | {16,44,66,106} | 35 | {16,35,44,66,106} |
| 68 | {16,44,68,106} | 19 | {16,19,44,68} |
| 70 | {16,44,70,106} | 87 | {16,44,70,87,106} |
| 72 | {16,44,72,106} | 90 | {16,44,72,90} |
| 74 | {16,44,74} | 56 | {16,44,56,74} |
| 78 | {16,44,78,106} | 19 | {16,19,44,78,106} |
| 82 | {16,44,82,106} | 65 | {16,44,65,82,106} |
| 84 | {16,44,84,106} | 49 | {16,44,49,84,106} |
| 86 | {16,44,86,106} | 165 | {16,44,86,106,165} |
| 90 | {16,44,90} | 72 | {16,44,72,90} |
| 94 | {16,44,94,106} | 27 | {16,27,44,94,106} |
| 98 | {16,44,98,106} | 21 | {16,21,44,98} |
| 100 | {16,44,100,106} | 31 | {16,31,44,100} |
| 102 | {16,44,102,106} | 379 | {16,44,102,106,379} |
| 110 | {16,44,106,110} | 703 | {16,44,106,110,703} |
| 114 | {16,44,106,114} | 31 | {16,31,44,114} |
| 116 | {16,44,106,116} | 149 | {16,44,106,116,149} |
| 118 | {16,44,106,118} | 63 | {16,44,63,106,118} |
| 126 | {16,44,106,126} | 327 | {16,44,106,126,327} |
| 130 | {16,44,106,130} | 293 | {16,44,106,130,293} |
| 134 | {16,44,106,134} | 55 | {16,44,55,106,134} |
| 142 | {16,44,106,142} | 67 | {16,44,67,106,142} |
| 146 | {16,44,106,146} | 63 | {16,44,63,106,146} |
| 158 | {16,44,106,158} | 37 | {16,37,44,158} |
| 162 | {16,44,106,162} | 105 | {16,44,105,106,162} |
| 174 | {16,44,106,174} | 85 | {16,44,85,106,174} |
| 178 | {16,44,106,178} | 71 | {16,44,71,106,178} |
| 190 | {16,44,106,190} | 149 | {16,44,106,149,190} |
| 206 | {16,44,106,206} | 89 | {16,44,89,106,206} |
| 222 | {16,44,106,222} | 161 | {16,44,106,161,222} |

### The odd moves

| move | reply | position after the reply |
| ---: | ---: | --- |
| 3 | 2 | {2,3} |
| 5 | 18 | {5,16,18} |
| 7 | 6 | {6,7,16} |
| 9 | 10 | {9,10,16} |
| 11 | 57 | {11,16,57} |
| 13 | 20 | {13,16,20,44} |
| 15 | 7 | {7,15,16} |
| 17 | 59 | {16,17,44,59,106} |
| 19 | 50 | {16,19,44,50,106} |
| 21 | 43 | {16,21,43,44} |
| 23 | 10 | {10,16,23,44} |
| 25 | 26 | {16,25,26,44} |
| 27 | 56 | {16,27,44,56,106} |
| 29 | 42 | {16,29,42,44} |
| 31 | 100 | {16,31,44,100} |
| 33 | 53 | {16,33,44,53} |
| 35 | 66 | {16,35,44,66,106} |
| 37 | 103 | {16,37,44,103} |
| 39 | 217 | {16,39,44,106,217} |
| 41 | 13 | {13,16,41,44} |
| 43 | 12 | {12,16,43,106} |
| 45 | 51 | {16,44,45,51} |
| 47 | 29 | {16,29,44,47} |
| 49 | 47 | {16,44,47,49,106} |
| 51 | 34 | {16,34,44,51,106} |
| 55 | 134 | {16,44,55,106,134} |
| 57 | 11 | {11,16,57} |
| 59 | 17 | {16,17,44,59,106} |
| 63 | 81 | {16,44,63,81,106} |
| 65 | 82 | {16,44,65,82,106} |
| 67 | 84 | {16,44,67,84,106} |
| 71 | 178 | {16,44,71,106,178} |
| 73 | 17 | {16,17,44,73} |
| 79 | 34 | {16,34,44,79,106} |
| 81 | 63 | {16,44,63,81,106} |
| 87 | 65 | {16,44,65,87,106} |
| 89 | 123 | {16,44,89,106,123} |
| 95 | 97 | {16,44,95,97,106} |
| 103 | 37 | {16,37,44,103} |
| 111 | 237 | {16,44,106,111,237} |

### From the tables to a finite list

In the table of even moves, 43 replies are odd. They lead to positions with finitely many moves,
which program B solved completely. The other 13 replies are even, and lead to P positions with
even numbers only:

{4,6}, {8,14}, {12,16,22}, {10,16,24}, {16,28,50}, {16,30,40,44}, {16,36,44,78,106}, {16,42,44,46}, {16,28,62}, {16,44,72,90}, {16,44,56,74}.

These need the same two tables, and so on. All of that is in proof.json and odd.csv: 397 positions with
even numbers only, 21 of them P and 376 of them N. Three of the P positions are taken from the literature
({8,10,22}, {8,10,12,14} and {8,12,18,22}; `src/long_positions.py` proves them again). In the end
everything rests on 430 positions with finitely many moves, each claimed to be a P position. The
command

    python3 check_proof.py ../evidence/16-44-106/proof.json ../evidence/16-44-106/odd.csv --leaves leaves.csv

checks that nothing is missing, and writes the list of these positions to leaves.csv. The largest number
that can still be named in any of them is 915. With `--replay 40` it also solves the 61
positions with at most 40 gaps again, from the rules alone, in a few seconds; `--replay 50` does this for
107 positions in 83 seconds. The larger ones need a faster program. Any solver for positions with
finitely many moves will do, for example the ones in
[Cilibrasi's repository](https://github.com/rudi-cilibrasi/sylver-coinage), whose records use the same
kind of table.

## The proof file, field by field

proof.json is one JSON object.

| field | meaning |
| --- | --- |
| position | the position the file is about |
| outcome | P, N or undecided |
| layers_to | the last odd number t that the search went through. The program works in blocks of eight odd numbers and stops after the block that settles the position |
| halves | how many closed sets contain the half of the position, the half included |
| states | how many positions (H, t, J) were worked out |
| p_states | how many of them are P positions |
| proof | a list of positions with even numbers only; the first is the position itself |

Each entry of the list has three fields.

| field | meaning |
| --- | --- |
| position | the shortest list of numbers that gives the position |
| outcome | P or N |
| by | the reason, see below |

The reason is one of these:

- For an N position, a winning move. If it is even, the position after it is in the list, as a P position.
  If it is odd, the position after it has finitely many moves and was found to be P by the exhaustive
  search; it is the least odd winning move.
- `every move N` for a P position. The half is symmetric, every position after an even move is in the
  list as an N position, and no odd move wins.
- `published` for one of the four P positions from the literature.

In odd.csv the columns are the position, an odd gap v > 1 of its half, and a winning reply after v is
named.

## The two programs compared

Both programs go through the odd numbers t = 3, 5, 7, ... and count the P positions they find. The table
has the counts after t = 33, 65 and 97 for the runs that started from the same position. They are the same
in both programs. The comparison stops at the largest gap of the half, because after that program B leaves
out positions that no longer matter. Program A is not in this repository, so only one side can be repeated:
program B prints these counts on standard error while it runs.

| position | P positions up to 33 | up to 65 | up to 97 |
| --- | ---: | ---: | ---: |
| {16,44,106} | 5,315,621 | 165,152,610 | 455,880,805 |
| {16,36,74} | 1,952,743 | 23,149,603 |  |
| {16,40,76,98} | 3,709,892 | 89,950,492 | 224,674,464 |
| {16,40,84,98} | 4,171,227 | 115,395,059 | 298,113,282 |
| {16,40,90,100} | 4,515,689 | 139,511,671 | 367,573,118 |
| {16,40,76,110} | 3,733,752 | 107,019,889 | 296,319,300 |
| {16,28,50} | 419,706 |  |  |
| {16,38,72} | 2,897,006 | 29,653,410 |  |
| {16,42,70} | 4,190,259 | 55,557,469 | 112,792,329 |

The saved tables of program A, in the files program-a.csv, were compared with the proof files of program B,
position by position.
"Same reply" counts the N positions with an odd reply in the proof file for which program A has the same
number as the least odd winning move.

| proof file | positions in it | also in program A's tables | same outcome | same reply |
| --- | ---: | ---: | ---: | ---: |
| {16,44,106} | 397 | 397 | 397 | 322 of 322 |
| {16,36,74} | 152 | 145 | 145 | 115 of 115 |
| {16,40,76,98} | 283 | 51 | 51 | 42 of 42 |
| {16,40,84,98} | 357 | 53 | 53 | 40 of 40 |
| {16,40,90,100} | 332 | 55 | 55 | 45 of 45 |
| {16,40,76,110} | 341 | 54 | 54 | 42 of 42 |
| {16,40,90,108} | 334 | 13 | 13 | 10 of 10 |
| {16,40,76,106} | 259 | 259 | 259 | 206 of 206 |
| {16,28,50} | 59 | 31 | 31 | 26 of 26 |
| {16,38,72} | 162 | 44 | 44 | 35 of 35 |
| {16,42,70} | 222 | 50 | 50 | 44 of 44 |

For 30 of the 40 odd moves from {16,44,106}, program A's tables also contain an even winning
reply, and they contain all 19 even replies in the table of odd moves above: an even reply 2g to the
odd move v wins exactly when v is in the list of odd winning moves of the position after 2g. For the other
odd moves only odd replies win, and those are not in its saved tables; program A reports that no odd move
wins.

In the runs for the positions in this table, program B worked out 103,383 positions a second time straight
from the rules, chosen at random. All agreed.
