# Sylver coinage after the opening 4

By Dylan Ireland, December 2026. Not peer reviewed.

Two small sets of computed data that add to work published by others.

## The game

In Sylver coinage two players take turns naming positive whole numbers. A number may not be named
if it is a sum of numbers named before, with repeats allowed. Whoever names 1 loses. A position is
written as the set of numbers named so far. It is a P position if the player to move loses against
best play, and an N position otherwise.

The move 1 loses at once, so here it is left out, and a player who has no other move loses. Then
every position has a Grundy value: the least ordinal number that is not the value of a position one
move later. The value is 0 exactly for the P positions. Values can be infinite, because a position
can have infinitely many moves. The position {2} has value omega, the first infinite ordinal.

Richard Guy published twenty questions about the game in 1976 [1]. Question 11 asks whether the
value of {4} is omega + 1. Question 14 asks whether x/q tends to a limit for the P positions
{4, q, x} with q < x both odd.

## 1. The values of {4, 4k+6}

What was known. George Sicherman's report of 1991 [2] has the values for k = 0 to 9, and his report
of 1996 [3] has those for k = 4 to 16. In 1991 he calls the larger ones conjectural until a pattern
is found. In December 2026 the project solved-conjectures [4] proved that every whole number is the
value of a position one move after {4}, so that the value of {4} is at least omega + 1. It also gave
a finite test for each single k, proved that the test is right, and used it to prove the values for
k = 0 to 11. A
[comment of 14 December 2026](https://github.com/1337isnot1337/solved-conjectures/issues/1869#issuecomment-7716627996)
in the same project reports a trial calculation up to k = 130 that looks at the first 560 rows only.
It prints no values and claims none.

What is added. The same test, run with a new program, proves the values for k = 12 to 32:

| k | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 4k+6 | 54 | 58 | 62 | 66 | 70 | 74 | 78 | 82 | 86 | 90 | 94 |
| value | 19 | 20 | 22 | 24 | 26 | 27 | 28 | 31 | 33 | 35 | 36 |

| k | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 | 32 |
|---|---|---|---|---|---|---|---|---|---|---|
| 4k+6 | 98 | 102 | 106 | 110 | 114 | 118 | 122 | 126 | 130 | 134 |
| value | 38 | 39 | 40 | 43 | 44 | 45 | 48 | 50 | 52 | 55 |

For k = 0 to 11 the program gives 0, 1, 4, 6, 7, 10, 11, 12, 13, 15, 17, 18, the twelve values of
[4]. For k = 4 to 16 the values agree with Sicherman's. The numbers from k = 17 on were not found in
earlier sources (December 2026).

Grade: that the test is right is proved in [4]. The computation is confirmed by two independent
programs, `values.c` and `lines.c`, for every k from 0 to 32. They share no code and use different
coordinates.

What this means for question 11: the value of {4} is omega + 1 exactly if the value of {4, 4k+6} is
finite for every k. It is finite for k = 0 to 32. Nothing here is uniform in k, so the question
stays open.

`values.tsv` has one line for each k, with five columns separated by tabs: k, 4k+6, the value, and
two row numbers r and s. The rows are explained at the top of `values.c`: row i holds the values of
the positions {4, 2i+3, y, 4j+6} with y odd and j <= k. All that later rows depend on is the same
after row r as after row s, so everything repeats with the period s - r. For k = 11 the rows are 1212
and 2652, the same repeat as in [4]. The periods grow quickly: 1,440 rows at k = 11, 10,080 for
k = 12 to 20, 110,880 for k = 21 to 23, 1,441,440 for k = 24 to 30, and 2,882,880 for k = 31 and 32.

## 2. The pairs {4, q, x}

What was known. For every odd q > 3 there is exactly one odd number x for which {4, q, x} is a P
position (Boyers, Burton, Rushall, Warner and Zurick [5], Propositions 6 and 7). If x > q and
q > 7, then 2q < x < 3q; this inequality of Conway was proved in full in the project atlas-lean [6],
in Lean (a program that checks proofs). The partners are found with Conway's table rule from Winning
Ways, proved in [5] and written out in [7]. The rule is not new here. For question 14, [5] reports
ratios near 2.56. The authors of [7] prove that a limit would have to lie between 2.4748 and 2.88,
and report in their
[issue 1852](https://github.com/1337isnot1337/solved-conjectures/issues/1852) that the ratios lie
between 2.57135 and 2.57223 for q from about 20,000 to 40,000.

What is added is data. `pairs.tsv` lists all 13,998 pairs with x <= 100,000, one line `q x` for each.
It contains every pair with q <= 38,881. Eaton and Herzinger [8] report from Guy's article that all
pairs with q up to 707 were known in 1976. No published table that goes beyond Table 3 of [5], which
has the odd numbers up to 69, was found. Grade: one program, `pairs.c`.

| q from | to | pairs | least x/q | largest x/q | sum of x / sum of q |
|---|---|---|---|---|---|
| 5 | 99 | 35 | 1.857143 | 2.680000 | 2.518126 |
| 101 | 999 | 324 | 2.495495 | 2.590244 | 2.566083 |
| 1,001 | 9,999 | 3,239 | 2.563059 | 2.573989 | 2.571273 |
| 10,001 | 19,999 | 3,601 | 2.570793 | 2.572354 | 2.571719 |
| 20,001 | 38,881 | 6,799 | 2.571352 | 2.572230 | 2.571836 |

In this range x increases with q within each of the two classes q = 1 and q = 3 modulo 4. Boyers et
al. name this as an assumption that they hope to verify ([5], Section 7), because Conway's sharper
bounds for the ratio depend on it. It is not proved here. Every pair with q >= 7 also satisfies
x <= 3q - 8; for q = 3 modulo 4 this follows from a lemma inside the Lean proof of [6]. The data say
nothing certain about a limit.

## Files and running times

Times and memory are for one thread of a desktop computer (Ryzen 7 5800X).

| command | what it does | time | memory |
|---|---|---|---|
| `cc -O2 -o values values.c` | builds the program for section 1 | | |
| `./values 11 18` | the line for k = 11, which proves the values for k = 0 to 11 | 1 second | 0.03 GB |
| `./values 32 55` | the line for k = 32, which proves the values for k = 0 to 32 | 6 minutes | 0.17 GB |
| `cc -O2 -o lines lines.c` | builds the second program for section 1 | | |
| `./lines 32 55` | the values for k = 0 to 32 again | 10 minutes | 0.02 GB |
| `cc -O2 -o pairs pairs.c` | builds the program for section 2 | | |
| `./pairs 100000` | prints the list of pairs | 1 minute | 0.15 GB |

The two arguments of `values` are k and a bound for the values that are followed exactly; the value
in the table is the least bound that works. This prints all of `values.tsv` in about half an hour:

    cut -f1,3 values.tsv | while read k v; do ./values $k $v; done

To compare the pairs with the file: `./pairs 100000 | cmp - pairs.tsv`.

`values` and `lines` first compute the values in the first rows from all moves one after another and
stop if these differ from the rows they go on with. The error stream of each program shows the
checks and, for `pairs`, the table above.

## Sources

1. R. K. Guy, Twenty questions concerning Conway's Sylver Coinage, American Mathematical Monthly 83
   (1976), 634-637. The questions are also at <https://sicherman.net/sylver/20q.html>.
2. G. L. Sicherman, New results in Sylver Coinage, 1991, section 12,
   <https://sicherman.net/sylver/sylver.1991.ps>.
3. G. L. Sicherman, Late news of Sylver Coinage, 1996, section 3,
   <https://sicherman.net/sylver/sylver.1996.ps>.
4. The repository 1337isnot1337/solved-conjectures, Finite coverage after opening with 4 in Sylver
   Coinage, 12 December 2026,
   <https://github.com/1337isnot1337/solved-conjectures/tree/main/results/sylver-coinage-grundy-four>.
   The finite test is in the file `strips.md`.
5. M. Boyers, N. Burton, J. Rushall, J. Warner and T. Zurick, On winning strategies in Sylver Coinage
   when 4 has been chosen, Integers 24 (2024), G2, <https://math.colgate.edu/~integers/yg2/yg2.pdf>.
6. facebookresearch/atlas-lean, pull request 18965, merged 4 December 2026,
   <https://github.com/facebookresearch/atlas-lean/pull/18965>.
7. The repository 1337isnot1337/solved-conjectures, Necessary bounds for a 4-pair limit in Sylver
   Coinage, 12 December 2026,
   <https://github.com/1337isnot1337/solved-conjectures/tree/research/research/sylver-coinage-four-pairs>.
8. R. Eaton and K. Herzinger, A further investigation of positions in Sylver Coinage for which four
   has been chosen, Integers 23 (2023), G2, page 13, <https://math.colgate.edu/~integers/xg2/xg2.pdf>.
