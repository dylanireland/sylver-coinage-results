# How a finite computation settles these positions

This file has the definitions and proofs behind the programs in `src/`. Nothing here has been peer
reviewed. The words P position, N position, half, gap and symmetric are explained in
[README.md](README.md); they are repeated here in a form that can be used in proofs.

## 1. Notation

For a position, M is the set of all sums of the numbers named so far, each used any number of times,
with 0 included. A number can be named exactly when it is not in M, and naming v changes M to
M + {0, v, 2v, 3v, ...}. Whoever names 1 loses. So a position is P if every number that can be named,
other than 1, leads to an N position, and it is N if some number other than 1 leads to a P position.
{2,3} is P, because only 1 is left.

A set H of nonnegative integers is called closed if it contains 0 and every sum of its members. A gap
of H is a positive integer that is not in H. All sets below have finitely many gaps, and F(H) is the
largest one, or -1 if there is none. H is symmetric if it has gaps and, for every integer x, exactly one
of x and F(H) - x is in H. Since x and F(H) - x are never both in H (their sum is not), a closed H is symmetric exactly when
twice the number of its gaps is F(H) + 1.

For sets, X + Y is the set of all x + y, and g + X means {g} + X. The symbol [g] stands for
{0, g, 2g, 3g, ...}.

## 2. Two sets and a number describe a position

If all named numbers are even, M = 2H with H closed. H is called the half.

Lemma 1. Let M contain odd numbers, and let t be the least one. Put H = {x : 2x in M} and
J = {j : t + 2j in M}. Then M is the union of 2H and t + 2J, and

1. H is closed, and 0 is in J;
2. H + J lies in J;
3. t + J + J lies in H.

Conversely, if t is odd and H and J satisfy 1, 2 and 3, then the union of 2H and t + 2J contains 0 and
all sums of its members, its least odd member is t, and it gives back H and J.

Proof. Every odd member of M is at least t, so it has the form t + 2j with j in J. Statement 1 holds
because M contains the sums of its members and 0. For 2 add a member 2h to t + 2j, and for 3 add t + 2j
to t + 2j'. The converse is the same three sums read backwards. QED

The position is written (H, t, J). Condition 2 with 0 in J shows that J contains H.

## 3. The moves

Lemma 2. Let v be a number that can be named.

- From 2H, an even v = 2g leads to 2(H + [g]). An odd v leads to (A, v, A) with A = H + [v].
- From (H, t, J), an even v = 2g leads to (H + [g], t, J + [g]).
- From (H, t, J), let v be odd, A = H + [v] and B = J + [v]. The even numbers of the new position are
  twice the union of A and (t + v)/2 + B, and the odd numbers are the union of t + 2B and v + 2A.

Proof. The new set consists of all y + kv with y in M and k = 0, 1, 2, ... For odd v, sort them by the
parity of y and of k. With k = 2i or k = 2i + 1:

- 2h + 2iv = 2(h + iv), which gives 2A;
- t + 2j + (2i + 1)v = 2((t + v)/2 + j + iv), which gives 2((t + v)/2 + B);
- 2h + (2i + 1)v = v + 2(h + iv), which gives v + 2A;
- t + 2j + 2iv = t + 2(j + iv), which gives t + 2B.

The other cases are the same with fewer terms. QED

So the new odd part is the union of B and d + A if v = t + 2d is larger than t, and the union of A and
d + B if v = t - 2d is smaller than t (then v is the new least odd number).

Lemma 3. Let v be odd and v < t, and let A = H + [v]. If (t - v)/2 is larger than F(A), then naming v
in (H, t, J) leads to the same position as naming v in 2H.

Proof. With d = (t - v)/2, all members of d + B and of (t + v)/2 + B are larger than F(A), so they are
already in A. The new position is (A, v, A). QED

Consequence: if v wins from 2H, then every position (H, t, J) with t at least v + 2F(A) + 2 is N. The
program does not list those positions.

## 4. The case of the Quiet End Theorem that is used

Lemma 4. Let H be closed and symmetric, and let v > 1 be an odd member of H. Then naming v in 2H leads
to an N position.

Proof. By Lemma 2 the new set M is the union of 2H and v + 2H. Let G = v + 2F(H). For an even integer
x = 2y we have G - x = v + 2(F(H) - y), so x is in M exactly when y is in H, and G - x is in M exactly
when F(H) - y is in H. Exactly one of the two holds, because H is symmetric. For odd x exchange x and
G - x. So for every integer x, exactly one of x and G - x is in M. Taking x > G shows that G is the
largest number that can still be named. It is larger than 1.

If naming G leads to a P position, the player to move wins. If not, the other player has a winning move
y after G. Here y is not 1, it is not in M, and it is smaller than G, so G - y is a positive member of
M. Once y is named, G = y + (G - y) can no longer be named. So naming y at once leads to the same
position as naming G and then y, which is P, and the player to move wins with y. QED

Taking over the other player's winning move in this way is R. L. Hutchings's argument. The general
statement is the Quiet End Theorem in chapter 18 of Winning Ways; see also section 1 of George Sicherman,
[Theory and Practice of Sylver Coinage](http://www.integers-ejcnt.org/cg2/cg2.pdf), Integers 2 (2002).

So in a position 2H with H symmetric, the only odd moves that could win are the odd gaps of H above 1.
There are finitely many, and the largest is at most F(H). This number is the "bound for odd moves" in
[results.csv](results.csv).

## 5. The order of the computation

Fix the half H of the given position. Finitely many closed sets contain H, because each is H together
with some of its gaps. The program goes through the odd numbers t = 3, 5, 7, ... For each t it goes
through the closed sets K that contain H, larger sets first, and for each K it lists every J that
satisfies Lemma 1, larger sets first. Every move leads to a position that comes earlier:

- an even move makes the half larger and leaves t alone;
- an odd move below t makes the least odd number smaller;
- an odd move above t leaves t alone, and either makes the half larger, or leaves it alone and makes J
  larger.

So each outcome is known when it is needed. No random choices and no estimates enter an outcome.

A position 2K with even numbers only is settled as follows:

- N, if an odd v was found such that naming v in 2K gives a P position;
- N, if some even move leads to a settled P position;
- P, if K is symmetric, no odd gap v > 1 of K wins, and every even move leads to a settled N position
  (Lemma 4 takes care of the other odd moves);
- P, for the four positions of section 6.

A position that fits none of these stays undecided, and the search goes on to larger t until the given
position is settled. The program never calls a position P because no winning move was found up to some
bound. That would be a mistake: the first odd number that wins from {16,40,76,106,166} is 2803.

## 6. The four positions from the literature

{8,10,22}, {8,10,12,14}, {8,12,18,22} and {8,12,26,30} have halves that are not symmetric, so Lemma 4
says nothing about them. They have been known to be P for a long time: Sicherman's 2002 paper lists
{8,10,22} and all {8,12,8n+2,8n+6}, and Thomas Blok's
[report on positions with greatest common divisor 2](https://www.sicherman.net/sylver/Sylver_Coinage_positions_with_g%3D2.pdf)
proves the second family by a pairing of the moves (section 2) and lists {8,10,22} as P (table 2.7).
`src/solve16.c` takes these four as known. `src/long_positions.py` proves them again, from the rules
and the following criterion.

For a closed set K, let P(t, K) be the set of all J for which (K, t, J) is a P position. (If K has no
gaps, read F(K) as 0 in this section.)

Lemma 5. Let H be closed and F = F(H). For odd t > 3F let X(t) consist of the following data for every
closed K that contains H:

- the sets P(t - 2d, K) for d = 1, ..., F(K);
- the answer to the question whether naming v in 2K gives a P position for some odd v from 3 to
  t - 2F(K) - 2.

If X(t) = X(t') for some t' > t > 3F, then P(s + t' - t, K) = P(s, K) for every odd s >= t and every
closed K that contains H.

Proof. Take t > 3F and a position (K, t, J) with K containing H. Since t > F, every number that is at
least t lies in K. So condition 3 of Lemma 1 holds for every J, and the list of possible J does not
depend on t. By Lemmas 2 and 3 the moves are:

- even, v = 2g: to (K + [g], t, J + [g]);
- odd, v = t + 2d: d is a gap of J. Both v and (t + v)/2 lie in K, so the half stays K, and the odd part
  becomes the union of J and d + K;
- odd, v = t - 2d with d at most F(K): v is at least t - 2F, which is larger than F. So v and
  (t + v)/2 lie in K, the half stays K, and the odd part becomes the union of K and d + J;
- odd, v = t - 2d with d larger than F(K): to the position after v is named in 2K, by Lemma 3.

The first two kinds stay at t. The third is decided by the sets P(t - 2d, K), the fourth by the answers
in X(t). So the sets P(t, K) come from X(t) by a rule that is the same for every t > 3F. X(t + 2) is
made of X(t), of the sets P(t, K), and of the outcome of naming t - 2F(K) in 2K, which is the question
whether K is in P(t - 2F(K), K). So X(t + 2) comes from X(t) by a fixed rule as well. If X(t) = X(t'),
everything after t repeats after t'. QED

Now suppose that X(t) = X(t') and that no odd v < t' wins from 2H. For v >= t, naming v in 2H gives
(H, v, H), and this is P exactly when H is in P(v, H). These sets repeat, so no odd v wins at all, and
2H is P exactly when every even move leads to an N position. The program finds:

| position | t | t' - t | even moves and winning replies |
| --- | ---: | ---: | --- |
| {8,10,22} | 45 | 8 | 2 by 3, 4 by 6, 6 by 7, 12 by 14, 14 by 19 |
| {8,10,12,14} | 19 | 8 | 2 by 3, 4 by 6, 6 by 7 |
| {8,12,18,22} | 45 | 40 | 2 by 3, 4 by 6, 6 by 4, 10 by 14, 14 by 11 |
| {8,12,26,30} | 85 | 240 | 2 by 3, 4 by 6, 6 by 4, 10 by 14, 14 by 10, 18 by 22, 22 by 47 |

That odd moves become periodic when the greatest common divisor is 2 is the Periodicity Theorem of
Winning Ways (see section 2 of Sicherman's paper). Lemma 5 only says how an exact repeat is recognized.
Rudi Cilibrasi's campaign has its own computation of the period 8 of {8,10,22}.
