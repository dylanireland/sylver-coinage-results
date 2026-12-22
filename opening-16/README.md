# After the opening 16

By Dylan Ireland, December 2026. Not peer reviewed.

Who wins Sylver coinage if the first player opens with 16? John Conway's question is still open. The
results here settle three more replies to 16 and eight more answers to the reply 40; three further
answers rest on one program only. They extend the public record kept by Rudi Cilibrasi, and they use a
method of Shifan Zhang.

The results are computations, and the program is here. For {16,44,106}, {16,36,74} and {16,40,76,98}
there is a proof file. Another short program checks its logic and reduces the claim to a list of finite
positions (430, 155 and 300 of them) that must be P positions. It can solve the small ones again; for
the large ones the claim rests on the search itself. For {16,40,76,106}, {16,40,76,110}, {16,40,84,98},
{16,40,90,100} and {16,40,90,108} the replies to the odd moves are not in the folder yet, so only the
even moves can be checked in this way. Four P positions from the literature are used, and they are
proved again here from the rules of the game, so nothing has to be taken from a citation.

## The words used here

Two players take turns naming positive whole numbers. A number may not be named if it is a sum of
numbers named before, with repeats allowed. Whoever names 1 loses.

- A position is written as the numbers named so far, such as {16,44}. Numbers that are sums of the
  others can be left out.
- A position is a P position if the player who has just moved wins with best play, and an N position
  if the next player wins. A good move is one that leaves a P position.
- A reply is the second player's first move, after 16. The reply r loses if there is a number a for
  which {16,r,a} is a P position: the first player names a.
- An answer to the reply 40 is the first player's next move, after 16 and 40. The answer a loses if
  there is a number x for which {16,40,a,x} is a P position: the second player names x.
- If all named numbers are even, the half H of the position is the set of all h for which 2h is a sum of
  named numbers, 0 included. The half of {16,44,106} is the set of all sums of 8, 22 and 53.
- A gap of H is a positive whole number that is not in H. The even numbers that can still be named are
  the doubles of the gaps.
- H is symmetric if, with F for its largest gap, exactly one of x and F - x is in H for every whole
  number x from 0 to F.

## Results

1. {16,44,106} is a P position. So the replies 44 and 106 to 16 both lose: 44 to 106, and 106 to 44.
2. {16,36,74} is a P position. So the reply 74 to 16 loses, to 36.
3. The answers 76, 84, 90, 92, 98, 100, 106, 108, 110, 114 and 122 to the reply 40 all lose.

| answer to 40 | loses to | P positions | confirmed by |
| ---: | --- | --- | --- |
| 76 | 98, 106, 110 | {16,40,76,98}, {16,40,76,106}, {16,40,76,110} | two programs |
| 84 | 98 | {16,40,84,98} | two programs |
| 90 | 100, 108, 111 | {16,40,90,100}, {16,40,90,108}, {16,40,90,111} | two programs |
| 92 | 114, 122 | {16,40,92,114}, {16,40,92,122} | program A only |
| 98 | 76, 84 | {16,40,76,98}, {16,40,84,98} | two programs |
| 100 | 90 | {16,40,90,100} | two programs |
| 106 | 76 | {16,40,76,106} | two programs |
| 108 | 90 | {16,40,90,108} | two programs |
| 110 | 76 | {16,40,76,110} | two programs |
| 114 | 92 | {16,40,92,114} | program A only |
| 122 | 92 | {16,40,92,122} | program A only |

The first two results, and the rows marked "two programs" in the table, are confirmed by two independent
programs. The section on programs A and B below says what that means. {16,40,92,114} and {16,40,92,122}
have been worked out by program A only, which is not in this repository, so these two cannot be checked
with the files here yet.

Together with earlier work (below), every answer to 40 below 118 loses, so 118 is now the smallest open
answer. It was 76 before. This uses the results for 92 and 114, which rest on program A only.
[evidence/answers-to-40.csv](evidence/answers-to-40.csv) lists a refutation of each even answer. Among
the replies to 16 below 52, only 40 is open; 38, 42, 46 and 50 fall to the earlier P positions
{16,38,72}, {16,42,70}, {16,20,46} and {16,28,50}.

[results.csv](results.csv) has one row for each result: the outcome, the winning reply, the programs, the
bound for odd moves, the run time and what the result depends on.

## What the results rest on

- The rules of the game and three facts with short proofs in [method.md](method.md): how two sets and a
  number describe a position, what a move does to them, and the case of the Quiet End Theorem that
  makes infinitely many odd moves harmless.
- An exhaustive computation. No outcome is an estimate, and no position is called P because a search
  gave up.
- Four P positions from the literature: {8,10,22}, {8,10,12,14}, {8,12,18,22} and {8,12,26,30}. Program
  B takes them as known. `src/long_positions.py`, with Lemma 5 of [method.md](method.md), proves all four
  again from the rules, in a few seconds, so nothing here has to rest on a citation. Program A works them
  out by itself.

| result | positions from the literature it uses |
| --- | --- |
| {16,44,106} | {8,10,22}, {8,10,12,14}, {8,12,18,22} |
| {16,36,74} | {8,10,22}, {8,10,12,14}, {8,12,26,30} |
| {16,40,90,111} | none. This position has finitely many moves, and the Quiet End Theorem is not needed either |
| the other positions with 16 and 40 | all four |

## The two programs, A and B

Program B is [src/solve16.c](src/solve16.c). It keeps the P positions in exact tables. With the option
`--audit n` it also works out about one position in n, chosen at random, a second time straight from the
rules, and stops if the two answers differ; the runs reported here used it. The program was first written
in C++. The C version here writes the same proof files as the C++ version, byte for byte.

Program A is not in this repository. It is a C++ program that stores one bit for every position. For
{16,44,106}, {16,40,76,106}, {16,40,92,114} and {16,40,92,122} its main loop ran on a graphics card. It
skips the positions called enders, in which every move puts the largest remaining number out of play.
They are N by a theorem of Hutchings. Program B works them out like the others.

The two programs share no code. They were written for the same project, and they use the same
description of a position (Lemma 1 in [method.md](method.md)). So their agreement guards against
programming mistakes. It does not guard against a mistake in the lemmas, which is why the proofs are
given.

The description of a position by a half, a least odd number and an odd part, and the plan of solving a
position layer by layer, one layer for each least odd number, are Shifan Zhang's. They are in the
[preprint and programs](https://github.com/Winston6399/sylver-coinage-16-42-70) of December 7, 2026.
Program A was written after reading them. No code was copied.

How closely the programs agree is shown in [evidence/README.md](evidence/README.md). They count the same
number of P positions along the way wherever both runs started from the same position, and they agree on
every position that is both in the proof files and in the saved tables of program A. For {16,44,106} and
{16,40,76,106} that is every position in the proof file, for the others a part.

## What was known before

The question is the first of the [five problems](https://oeis.org/A248380/a248380.pdf) for which Conway
offered a prize; see also [OEIS A248380](https://oeis.org/A248380). All odd replies to 16 lose, by a
theorem of R. L. Hutchings in chapter 18 of Winning Ways. The even replies are where the work is.

- Rudi Cilibrasi's campaign, [rudi-cilibrasi/sylver-coinage](https://github.com/rudi-cilibrasi/sylver-coinage),
  keeps the public record. Its
  [ledger](https://github.com/rudi-cilibrasi/sylver-coinage/blob/main/sylver/campaigns/o16-2026-10-09/RESULT.md)
  has checked refutations of every even reply up to 36 and of 56, 58, 62, 86, 88, 90, 140 and 156. Its
  [record on the reply 40](https://github.com/rudi-cilibrasi/sylver-coinage/blob/main/sylver/campaigns/r40-2026-10-23/RESULT.md)
  has checked refutations of 26 answers, among them every even one up to 50, and refutations by one
  search program of 52, 54, 60, 62, 66, 74, 82, 116, 202, 214 and 330. It also found by search that
  {16,38,72} and {16,28,50} are P positions.
- Shifan Zhang, in the preprint and programs named above, shows by two programs that {16,42,70} and
  {16,40,68,86} are P positions, works out {16,38,72} completely, and concludes that every answer to 40
  below 76 loses. Zhang also shows that no odd number wins after {16,44}, and none after {16,40,92},
  {16,40,100} or {16,40,108}. The results here agree: the winning numbers found there are even.
- [HooveSec](https://github.com/HooveSec/sylver-coinage/tree/main/sylver/campaigns), in a fork of
  Cilibrasi's repository, checked several of the largest steps for {16,38,72} with independent programs,
  and gives a [short proof](https://github.com/HooveSec/sylver-coinage/blob/main/sylver/campaigns/external-2026-10-19/RESULT.md)
  that every odd answer to 40 loses.
- Thomas Blok found many of the P positions on George Sicherman's
  [list](https://sicherman.net/sylver/ppos.html), among them {16,20,46}, which refutes the reply 46. The
  list, and Sicherman's 2002 paper, are the source of the four positions named above.

No earlier answer to the replies 44, 74 and 106, and no earlier refutation of the eleven answers to 40,
was found in these sources on December 21, 2026. Three things there can be misread:

- Zhang's file updated-ledger.csv contains 76, 90, 92, 98, 106, 110, 114 and 122, but as moves from
  {16,40,68,86}, not as answers to 40.
- HooveSec's log g4lane_tries.tsv lists 106 after {16,44}, and 90, 98, 106, 110, 114 and 122 after
  {16,40}. All these runs stopped with an error, and no outcome is claimed for them.
- Sicherman's [news page](https://sicherman.net/sylver/news.html) says (September 3, 2026) that Blok is
  working on positions {16,n}. That work is not published, and it may contain some of these results.

Both programs also confirm earlier results: {16,28,50}, {16,38,72}, {16,42,70}, {16,40,52,54},
{16,40,61,62}, {16,40,60,82}, {16,40,44,66}, {16,40,68,74}, {16,40,68,86} and {16,35,40,116} are P
positions. Among them is one P position for each answer to 40 below 118 that the record above refutes by
search only. They are marked as earlier work in [results.csv](results.csv).

## Repeat the computation

    cd src
    cc -O2 -pthread -o solve16 solve16.c
    ./solve16 scan 16 44 106 --threads 4 --json proof.json --odd odd.csv > output.txt

On x86-64 processors, add `-march=native`: the program is then about 1.6 times as fast. The three files
must equal the ones in [evidence/16-44-106](evidence/16-44-106), byte for byte. The number of threads
does not matter. The search stops at the odd number 2049 unless told otherwise; {16,40,76,106} needs
`--U 2817`. Then run

    python3 check_proof.py proof.json odd.csv
    python3 long_positions.py

The first command checks the logic of the proof file without trusting the program. The second finds the
exact repeats that prove the four positions from the literature, by Lemma 5 of [method.md](method.md). Both
need Python 3 only. To repeat the random recomputations as well, add `--audit 3000000` to the solve16
command.

These are the times on an 8-core desktop processor that was doing other work as well, so a quiet machine
is faster:

| position | positions worked out | threads | time | memory |
| --- | ---: | ---: | ---: | ---: |
| {16,28,50} | 101,724,764 | 4 | 4 s | under 0.1 GB |
| {16,35,40,116} | 132,282,498 | 4 | 8 s | under 0.1 GB |
| {16,40,52,54} | 407,903,625 | 4 | 14 s | under 0.1 GB |
| {16,40,44,66} | 573,778,376 | 4 | 19 s | under 0.1 GB |
| {16,40,61,62} | 1,072,233,850 | 4 | 52 s | 0.2 GB |
| {16,36,74} | 2,480,842,949 | 4 | 2 min | 0.2 GB |
| {16,38,72} | 2,976,653,692 | 4 | 2 min | 0.3 GB |
| {16,40,60,82} | 4,279,533,937 | 4 | 2 min | 0.4 GB |
| {16,40,68,74} | 4,397,735,670 | 4 | 2 min | 0.4 GB |
| {16,40,68,86} | 8,207,564,425 | 4 | 4 min | 0.6 GB |
| {16,42,70} | 8,748,075,644 | 4 | 4 min | 0.6 GB |
| {16,40,76,98} | 22,172,673,921 | 4 | 16 min | 1.3 GB |
| {16,40,84,98} | 32,123,168,555 | 2 | 64 min | 1.8 GB |
| {16,40,76,106} | 36,389,498,274 | 4 | 18 min | 1.6 GB |
| {16,40,76,110} | 36,579,969,614 | 2 | 39 min | 1.9 GB |
| {16,40,90,111} | 36,939,735,273 | 2 | 114 min | 3.9 GB |
| {16,40,90,100} | 40,933,760,292 | 2 | 73 min | 2.2 GB |
| {16,44,106} | 49,508,640,653 | 4 | 39 min | 2.8 GB |
| {16,40,90,108} | 55,461,025,625 | 2 | 48 min | 2.8 GB |

A single position with finitely many moves can be checked with `./solve16 finite`, for example
`./solve16 finite 16 40 90 111 --threads 4`. It prints P, or N with every winning move. The program
handles only positions that contain 16.

## Files

- [results.csv](results.csv): one row for each result, explained below.
- [method.md](method.md): definitions and proofs.
- [evidence/README.md](evidence/README.md): {16,44,106} in full, with every move and the reply to it, the
  proof files field by field, and the comparison of the two programs.
- [evidence/](evidence/): the proof files, the replies to the odd moves and the expected output, one folder
  for each P position. [evidence/earlier](evidence/earlier) has the confirmed earlier results.
- [src/solve16.c](src/solve16.c), [src/check_proof.py](src/check_proof.py),
  [src/long_positions.py](src/long_positions.py): the programs.

Columns of results.csv:

| column | meaning |
| --- | --- |
| position, outcome | the numbers named so far, and P or N |
| winning_reply | for an N position, the winning moves found here. There may be others |
| settles | what the result says about the replies to 16 or the answers to 40 |
| programs | A, B or both |
| bound_for_odd_moves | for a P position with even numbers only, the largest gap of its half. Larger odd numbers lose by the Quiet End Theorem |
| searched_to | the last odd number that program B went through |
| seconds, threads | run time of program B, on an 8-core desktop processor that was doing other work as well |
| positions_computed | how many positions program B worked out |
| depends_on | for a P position, the positions from the literature that its proof file uses; for an N position, the P positions that the winning moves lead to |
| status | new, or whose earlier work the row confirms |
