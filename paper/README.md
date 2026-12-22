# Positions containing 5 in Sylver coinage

Paper: [positions-with-five.pdf](positions-with-five.pdf), by Dylan Ireland. Not peer reviewed. The LaTeX
source is `positions-with-five.tex`.

What it shows, for a general reader:

1. Sylver coinage is a game for two players who take turns naming positive whole numbers. A number
   may not be named if it is a sum of numbers named before, and whoever names 1 loses.
2. A P position is a state of the game in which the player who has just moved wins with best play.
3. In 1976 Richard Guy asked twenty questions about the game. Question 18 is about the P positions
   {5, a, b} of one particular shape, and asks whether a and b always differ by 1 or 2. The book
   Winning Ways (1982, and again in the 2003 edition) says that it seems they always do.
4. The answer is no: {5, 181, 184} is a P position of that shape, and the difference is 3. Proved,
   by a certificate that the short program `five/verify.py` checks from the rules of the game.
5. It is the smallest example. Confirmed by 3 independent programs (`five/solve5.c`,
   `five/rule5.c`, `five/table5.c`);
   this part is a computation, not a proof.
6. The notation of the question is the one Winning Ways uses for positions containing 5 (first
   edition, volume 2, pages 587-590 and 602). Guy's 1976 article itself was not read. We have
   found no earlier counterexample.
7. Winning Ways describes, without proof, how its tables of P positions containing 5 were
   computed. The paper states that rule exactly and proves it: whether a position is P can be
   read from at most twelve stored numbers.
8. Data on Guy's questions 15, 16, 17 and 19, which stay open: for b up to 1602 the differences
   in question 18's shape are 1, 2, 3, 4, 6, 8 and 9. Confirmed by 2 independent programs
   (`five/rule5.c`, `five/table5.c`).
9. The tables are copied from `five/data/counts.md`; the other numbers follow from the lists of
   pairs in `five/data/`.

## Building the PDF

The source uses the article class with amsmath, amssymb, amsthm, booktabs and hyperref only.

    pdflatex positions-with-five.tex
    pdflatex positions-with-five.tex

The second run resolves the cross-references. Any current TeX Live or MiKTeX installation works.
