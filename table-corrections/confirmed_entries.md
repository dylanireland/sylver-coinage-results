# Which entries are confirmed

By Dylan Ireland, December 2026. Not peer reviewed.

This file covers both tables as they stood on 2026-12-21. [README.md](README.md) explains the words, the
corrections and the two programs.

## Some Very Long Positions: 82 rows

[results/verylong.txt](results/verylong.txt) has what `scan.c` finds for each row: all winning moves,
and a winning reply to each even move that loses. "Confirmed" means that the winning moves are exactly
the listed ones, no fewer and no more.

- 67 rows are confirmed exactly as listed. These are all rows except the 15 named below. The largest
  move in the table, 5993171 in {6,44,82}, is among them.
- 3 rows list an odd move that does not win: {8,34,38}, {10,36,62,68}, {12,16,20,82,90}.
- 10 rows lack an even move that wins: {10,36,62,78}, {10,36,68}, {10,46,52,68}, {12,16,20,66,74},
  {12,16,20,70}, {12,16,20,94}, {12,20,28,74,78}, {12,38,42,68}, {16,24,38,46,52,60,66},
  {18,22,26,38}. Everything they list is right.
- 2 rows are right in everything they list, but the program left an even move open: 90 in {12,16,20,86},
  and 86 and 98 in {12,16,20,90}. The same goes for 102 in {12,16,20,94}, one of the ten rows above.

## Some P-Positions With g>1: 264 positions and a family

### g = 2: 251 positions, 250 of them confirmed

[results/ppos.txt](results/ppos.txt) has the output of `scan.c` for each of them: P, and a winning reply
to each even move.

- 244 are short. For these the Quiet End Theorem takes care of all odd moves above the greatest even
  gap divided by 2, and the program tried the odd moves below it.
- 6 are long: {8,10,22}, {16,22,24,26,28,30,34}, {20,26,28,30,32,34,36,38,42},
  {24,26,28,30,32,34,36,38,40,42,44,46}, {24,28,30,34,36,38,40,42,44,46,50} and
  {24,28,32,34,36,38,40,42,44,46,50,54}. Here the program went on until everything it needs repeated
  exactly, so no odd move can win.
- One long position is not settled by this check: {20,22,24,26,28,36}. No odd move below 4,000,000 wins,
  and every even move loses, but up to there the program did not find everything repeating at once.
  Sicherman's [news page](https://sicherman.net/sylver/news.html) (2002-04-29) reports that the position
  is P and enters a period of 230,976 at 797,637. Nothing found here speaks against it.
- The family {8,12,n,n+4} with n = 10, 18, 26, ... is P for every n by a pairing strategy (T. Blok,
  [Sylver Coinage Positions with g=2](https://sicherman.net/sylver/Sylver_Coinage_positions_with_g=2.pdf),
  2021, section 2). The program finds the same for n = 10, 18, 26, 34, 42 and 50.

### g = 3: 12 positions, 10 of them confirmed

- These are {6,9}, {12,15,18}, {12,18,21}, {18,24,27}, {18,24,33}, {18,24,27,30,33}, {18,24,30,33,39},
  {18,24,30,45,51}, {21,30,33,39,45,48} and {24,27,30,33,36,39,42}. All of them are short, so the Quiet
  End Theorem leaves finitely many moves. For each of these moves `solve.c` confirms a winning reply.
  [results/threes.txt](results/threes.txt) lists them.
- {18,24,30,51,57} is not settled. Every other move loses, but no winning reply to 63 has been found yet.
  None of the replies divisible by 3 wins. If there is a winning reply it is prime to 3, and the search
  for one is not finished.
- {18,24,39} is not a P position. By the same method 10 is its only winning move, so in the notation of
  the tables it is `{18,24,39} [10]`. See [README.md](README.md).

### g = 4: {8,12}

This one is not covered by the programs. It is P by the same pairing strategy as the family above. (It
appears twice in the table, under g = 4 and again under g = 2.)
