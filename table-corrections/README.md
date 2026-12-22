# Checking two tables on the Sylver Coinage Page

By Dylan Ireland, December 2026. Not peer reviewed.

George Sicherman's [Sylver Coinage Page](https://sicherman.net/sylver/) is the standard reference for
this game, and this repository uses its tables all the way through. Two of them say that independent
confirmation or refutation is welcome:

- [Some Very Long Positions](https://sicherman.net/sylver/verylong.html), dated 2022-05-04: 82
  positions with their winning moves,
- [Some P-Positions With g>1](https://sicherman.net/sylver/ppos.html), dated 2026-09-28: 264 positions
  and one infinite family.

This folder has two programs written for that purpose, and what came out when both tables, as they
stood on 2026-12-21, were run through them. Almost everything is confirmed. Four entries are wrong,
and ten more can be given one more winning move. No earlier report of these corrections was found.

| table | entries | confirmed exactly as listed | wrong | a winning move is missing | left open here |
|---|---|---|---|---|---|
| Very long positions | 82 | 67 | 3 | 10 | 2 |
| P positions | 264 | 261 | 1 | | 2 |

Nothing speaks against the two P positions left open here. {8,12} is well known but outside the reach of
the two programs. For {20,22,24,26,28,36} the check found no odd winning move below 4,000,000 and a reply
to every even move, but not the repetition that would prove that no winning move comes later.
[confirmed_entries.md](confirmed_entries.md) says which entries are confirmed and how.

## The words and the notation

Two players take turns naming positive whole numbers. A number may not be named if it is a sum of
numbers already named, repeats allowed. Whoever names 1 loses.

- {8,34,38} is the position after 8, 34 and 38 have been named. Its gaps are the numbers that may
  still be named. The letter g stands for the greatest common divisor of its numbers.
- A P position is one that the player to move loses against best play. Every other position is an N
  position. A move wins if it leaves a P position. "7819 loses to 7831" means that 7831 is a winning
  reply to 7819.
- `{8,34} [35,36]` is Sicherman's way to write that the winning moves in {8,34} are 35 and 36. His 1991
  report [New Results in Sylver Coinage](https://sicherman.net/sylver/sylver.1991.ps), section 7,
  defines the bracket as the set of winning moves. In his table of two-number positions, a list that may
  be incomplete has no closing bracket, and a doubtful move has a question mark. The rows below have
  closing brackets and no question marks.

## Entries that are wrong

Each of these rests on one fact of the form "this finite position is P". Two independent programs
confirm each fact: `solve.c`, which uses nothing but the rules, and `scan.c`, which uses another method.

### {18,24,39}, in the table of P positions

- Listed, under "g = 3": `{18,24,39}`
- Instead it is an N position. The move 10 wins, because {10,18,24,39} is a P position. No other move
  wins, so in the notation of the tables it is `{18,24,39} [10]`.
- Check: `./solve -r 10 18 24 39` takes no noticeable time and prints a winning reply to each of the 38
  possible moves. `./scan 100000 10 18 24` gets there another way. It prints `[12,17,31,39]`, so 39
  wins in {10,18,24}.

### {8,34,38}, in the table of very long positions

- Listed: `{8,34,38} [12,7819]`
- Instead 12 wins, but 7819 loses. The only winning reply to it is 7831.
- Check: `./solve 8 34 38 7819 7831` says P.
- The row should be `{8,34,38} [12,897767]`.

### {10,36,62,68}, in the table of very long positions

- Listed: `{10,36,62,68} [52,2383]`
- Instead 52 wins, but 2383 loses to 2353, and 2353 is itself a winning move. One fact is enough for
  both statements, since 2383 = 2353 + 10 + 10 + 10 is no longer available once 2353 has been named:
  {10,36,62,68,2353} is a P position.
- Check: `./solve 10 36 62 68 2353` says P.
- The row should be `{10,36,62,68} [52,2353]`. The number 2383 is right in another row of the table,
  `{10,26,44} [2383]`, so this may be a copying slip.

### {12,16,20,82,90}, in the table of very long positions

- Listed: `{12,16,20,82,90} [1199,1207]`
- Instead both moves lose. 1193 is a winning reply to 1199 and to 1207, and so is 1201.
- Check: `./solve 12 16 20 82 90 1193 1199` and `./solve 12 16 20 82 90 1193 1207` both say P.
- The row should be `{12,16,20,82,90} [9357]`.

## Rows with a winning move missing

These ten rows are right as far as they go: every move they list wins, and no other odd move does. But
an even move wins too, because it leaves a P position. In six rows that position is in Sicherman's own
table, and the rest is arithmetic.

| listed | also wins | because it leaves | the row should be |
|---|---|---|---|
| `{10,36,62,78} [4161]` | 26 | {10,26} (36 = 10+26, 62 = 36+26, 78 = 3 x 26) | `{10,36,62,78} [26,4161]` |
| `{10,36,68} [839]` | 52 | {10,36,52,68} | `{10,36,68} [52,839]` |
| `{10,46,52,68} [1759]` | 36 | {10,36,52,68} (46 = 10+36) | `{10,46,52,68} [36,1759]` |
| `{12,16,20,70} [1825]` | 74 | {12,16,20,70,74} | `{12,16,20,70} [74,1825]` |
| `{16,24,38,46,52,60,66} [1379]` | 30 | {16,24,30,38,52,66} (46 = 16+30, 60 = 2 x 30) | `{16,24,38,46,52,60,66} [30,1379]` |
| `{18,22,26,38} [2403]` | 16 | {16,18,22,26} (38 = 16+22) | `{18,22,26,38} [16,2403]` |
| `{12,16,20,66,74} [2801]` | 62 | {12,16,20,62,66} (74 = 12+62), not in the table | `{12,16,20,66,74} [62,2801]` |
| `{12,16,20,94} [2681]` | 98 | {12,16,20,94,98}, not in the table | `{12,16,20,94} [98,2681]`, see below |
| `{12,20,28,74,78} [8,3621]` | 66 | {12,20,28,66,74} (78 = 12+66), not in the table | `{12,20,28,74,78} [8,66,3621]` |
| `{12,38,42,68} [1213]` | 64 | {12,38,42,64,68}, not in the table | `{12,38,42,68} [64,1213]` |

The last four rows need four P positions that are not in the table and could be added to it:
{12,16,20,62,66}, {12,16,20,94,98}, {12,20,28,66,74} and {12,38,42,64,68}. `scan.c` finds that they are
P. With `solve.c` the same was checked move by move: the Quiet End Theorem (below) disposes of all but
finitely many moves, and each of the others loses, by `solve.c` or because a reply leaves a P position that
is already known. That took 149 finite positions, listed in [results/moves.txt](results/moves.txt).

Two rows of the table have an even move that is left open here: 90 in {12,16,20,86}, and 86 and 98 in
{12,16,20,90}. The same holds for 102 in {12,16,20,94}. Everything these rows list is right, and no other
odd move wins, but the lists may or may not be complete.

## How sure each statement is

- The four wrong entries: two independent programs in this folder, by different methods. Every check is a
  finite computation from the rules.
- 9357 is the only winning move in {12,16,20,82,90}: both programs. `solve.c` finds no other odd winning
  move up to 9443, and every larger odd number is 9357 plus a sum of even numbers of the position, so it
  loses to 9357. The even moves are in `results/moves.txt`, except that 4 loses to 6 and 8 loses to 86
  because {4,6} and {8,12,82,86} are in the table of P positions.
- 897767 in {8,34,38}, and that no other odd move wins there: one program in this folder, `scan.c`. It is
  far beyond the reach of `solve.c`. Two older programs that are not in this repository also find 897767
  as the least odd winning move.
- 52 and 2353 are the only winning moves in {10,36,62,68}: that both win is confirmed as above, that
  nothing else does by `scan.c` alone.
- 10 is the only winning move in {18,24,39}: that it wins is confirmed as above, that nothing else does
  by the Quiet End Theorem and `solve.c`.
- The missing winning moves: arithmetic and Sicherman's own table for the first six, both programs for
  the last four.

Both programs were also tried on known results. `solve.c` agrees with 20 entries of Sicherman's tables of
positions with small numbers, among them {10,11} [24,28,47] and {9,10,12} [11,13,14,17], and `scan.c` with
the entries confirmed above.

## The programs

Each is one C file and needs no library beyond the standard one. The comment at the top explains the method
and gives the reasons why it is right.

    cc -O2 -o solve solve.c
    cc -O2 -o scan scan.c

`solve.c` finds every winning move of a finite position, that is, one whose numbers have no common
divisor above 1. It applies the rules to the position and to every position that can follow, and remembers the
answers. It uses no theorem about the game.

`scan.c` finds the winning moves of a position whose numbers have greatest common divisor 2, such as
{8,34,38}. Such a position has infinitely many gaps. The program goes through the odd numbers in order and
keeps only what later ones can need, so it gets much further with little memory. For the odd winning
moves it uses nothing but the rules. To settle an even move it also uses the Quiet End Theorem
([Winning Ways](https://en.wikipedia.org/wiki/Winning_Ways_for_Your_Mathematical_Plays), chapter 18; see
also Sicherman's [page on enders](https://sicherman.net/sylver/enders.html)) and the fact that
{8,10,22} and {8,12,8k+2,8k+6} are P.

    sh recheck.sh results/corrections.txt

runs all the commands behind the corrections again and compares the output with the file. That takes about
20 minutes, and 4.7 GB of memory for the largest one. The times are for one thread of a desktop computer.

| command | what it settles | size | time | memory |
|---|---|---|---|---|
| `./solve -r 10 18 24 39` | {18,24,39} is not P | 8,796 positions | none to speak of | 2 MB |
| `./solve 8 34 38 7819 7831` | 7819 loses | 12,894,224 positions | 1.5 minutes | 0.5 GB |
| `./solve 12 16 20 82 90 1193 1199` | 1199 loses | 6,553,699 positions | 1 minute | 0.4 GB |
| `./solve 12 16 20 82 90 1193 1207` | 1207 loses | 6,570,785 positions | 1 minute | 0.4 GB |
| `./solve 10 36 62 68 2353` | 2353 wins, 2383 loses | 93,382,497 positions | 12 minutes | 4.7 GB |
| `./solve -s 9443 12 16 20 82 90` | 9357 is the only odd winning move | 54,758,172 positions | 35 minutes | 5.6 GB |
| `./scan 1000000 8 34 38` | the whole row | 3,491 pairs | 1 minute | 1 MB |
| `./scan 100000 10 36 62 68` | the whole row | 88,855 pairs | 25 seconds | 5 MB |
| `./scan 100000 12 16 20 82 90` | the whole row | 12,521 pairs | 10 seconds | 1 MB |

## The files

- `solve.c`, `scan.c`: the programs.
- `results/corrections.txt`: the commands behind the corrections, each with its output.
- `results/verylong.txt`: the output of `scan.c` for all 82 rows of the table of very long positions (40
  minutes to repeat).
- `results/ppos.txt`: the same for the 251 positions with g = 2 in the table of P positions (under 2
  hours).
- `results/threes.txt`: winning replies for the 12 positions with g = 3, checked by `solve.c` (a minute).
- `results/long.txt`: two larger runs of `solve.c`: the odd winning moves of {12,16,20,82,90} (35 minutes, 5.6
  GB of memory), and the reply 121 to 63 in {18,24,30,51,57} (4 minutes, 4.2 GB).
- `results/moves.txt`: move by move checks with `solve.c` for the four P positions that are not in the table
  and for the even moves of {12,16,20,82,90} (15 minutes).
- `recheck.sh`: repeats the commands in any of these files and compares.
- `confirmed_entries.md`: which entries are confirmed.

## Earlier work

The tables are George Sicherman's. Many of the P positions in them were found by Thomas Blok, and Rudi
Cilibrasi confirmed many of them [independently](https://github.com/rudi-cilibrasi/sylver-coinage). Blok's
[Sylver Coinage Positions with g=2](https://sicherman.net/sylver/Sylver_Coinage_positions_with_g=2.pdf)
(2021) already has 26 as a winning move in {10,36,62,78}. Working through a position one odd number at a
time is an old idea in this game: it is behind the Pattern Theorem (section 5 of Sicherman's 1991 report),
and Shifan Zhang uses it for [replies to the opening 16](https://github.com/Winston6399/sylver-coinage-16-42-70).
