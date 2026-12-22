#!/usr/bin/env python3
"""Chomp on the numerical semigroup S = <a, a+1, ..., 2a-c>, played straight from the definition.

usage: python3 direct.py c a last        (small cases only: a up to about 12)

A position is the set of numbers that are left, stored as the bits of one integer. A move takes a
number x that is left and removes x + S. Whoever takes 0 loses. The program plays out every
position that can follow a first move x <= last. It prints a, c, last, the number of lost
positions (the player to move loses) and the winning first moves, to compare with the output of
diagrams.py and columns.c.
"""
import sys

sys.setrecursionlimit(100000)
c, a, last = map(int, sys.argv[1:4])

size = last + 4 * a + 1                 # everything from x + 2a on is gone after a first move x
inS = [True] + [False] * (size - 1)
for n in range(1, size):
    inS[n] = any(n >= g and inS[n - g] for g in range(a, 2 * a - c + 1))
S = sum(1 << n for n in range(size) if inS[n])
FULL = (1 << size) - 1
wins = {1: False}                       # only 0 is left: the player to move has to take it


def win(p):
    w = wins.get(p)
    if w is None:
        w, q = False, p & ~1
        while q:                        # every move, also after a winning one, to visit all positions
            x = q & -q
            q ^= x
            if not win(p & ~(S * x)):
                w = True
        wins[p] = w
    return w


first = [x for x in range(a, last + 1) if inS[x] and not win(S & ~(S << x) & FULL)]
print(a, c, last, sum(not w for w in wins.values()), "winning first moves:", *(first or ["none"]))
