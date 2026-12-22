/* solve5.c: every P position of Sylver coinage that contains 5, inside a box.
   This is the slow program. It follows the definition and uses no theorem about the game.

   The game. Two players take turns naming positive integers. A sum of numbers already named
   (repeats allowed) may not be named, and whoever names 1 loses. A position is given by the
   numbers named so far. It is a P position if the player to move loses against best play, and
   an N position otherwise. So a position is P exactly when no move other than 1 leads to a
   P position.

   How a position is stored. Suppose 5 is a sum of named numbers. Then w + 5 is a sum whenever w
   is, so the position is fixed by the least sum w[r] in each class r = 1, 2, 3, 4 mod 5, and
   the numbers of class r that may still be named are r, r + 5, ..., w[r] - 5. Four numbers w[r]
   with w[r] = r mod 5 come from a position exactly when w[i] + w[j] >= w[i + j] for all classes
   i, j (indices mod 5, w[0] = 0) and w[1] > 1. Write w[r] = 5 k[r] + r. The box K is the set of
   all positions with k[1], ..., k[4] <= K, that is, with least sums up to 5K + 4.

   Order. A move raises none of k[1], ..., k[4] and lowers at least one. So the four loops below
   reach every position after all the positions that a move from it can lead to.

   Build:   cc -O2 -o solve5 solve5.c
   Run:     ./solve5 K [all]
   Output:  the P positions {5,a,b} in the box with a, b > 5, one line "shape a b" for each.
            The least sums are I: a, 2a, b, 2b with a < b, II: a, 2a, b, a + b, III: a, 2a, 3a, b.
            With "all": every P position in the box, one line "w[1] w[2] w[3] w[4]" for each.
            The counts and a checksum of all P positions go to the error stream.
   Memory:  (K + 1)^4 / 8 + 2 (K + 1)^3 bytes. The time grows like K^5; README.md has the
            measured times. */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int K;
static unsigned char *table;          /* one bit for each point of the box, 1 for a P position */
static size_t row;                    /* bytes for the K + 1 values of k[4] */

static unsigned char *place(const int w[5]) {
    size_t line = ((size_t)(w[1] / 5) * (K + 1) + w[2] / 5) * (K + 1) + w[3] / 5;
    return table + line * row + w[4] / 5 / 8;
}
static int is_P(const int w[5]) { return *place(w) >> (w[4] / 5 % 8) & 1; }

static int is_position(const int w[5]) {
    for (int i = 1; i < 5; i++)
        for (int j = i; j < 5; j++)
            if (w[i] + w[j] < w[(i + j) % 5]) return 0;
    return w[1] > 1;
}

/* the classes of x, 2x, 3x, 4x mod 5, for x in class 0, 1, 2, 3, 4 */
static const int multiples[5][4] = {{0,0,0,0}, {1,2,3,4}, {2,4,1,3}, {3,1,4,2}, {4,3,2,1}};

/* Does naming x in w give a P position? Let v be the position after x is named. Look at the least
   sum of a class in v. If it does not use x, it is the old one. If it does, taking away one x
   leaves the least sum of the class it came from. So start with the sum 0 in class 0, add x four
   times, and in each class that is reached keep the smaller of this sum and the old one. */
static inline int wins(const int w[5], int x) {
    const int *class = multiples[x % 5];
    int v[5] = {0}, least = 0;
    for (int i = 0; i < 4; i++) {
        least += x;
        if (w[class[i]] < least) least = w[class[i]];
        v[class[i]] = least;
    }
    return is_P(v);
}

/* A move from w to a P position, or 0 if there is none. All moves are tried, but the guesses
   first: they won in neighboring positions, and such a move often wins again. */
static int winning_move(const int w[5], const int guess[4]) {
    for (int i = 0; i < 4; i++)
        if (guess[i] < w[guess[i] % 5] && wins(w, guess[i])) return guess[i];
    for (int r = 1; r < 5; r++)
        for (int x = r == 1 ? 6 : r; x < w[r]; x += 5)
            if (wins(w, x)) return x;
    return 0;
}

/* prints a and b if there is a P position in the box with the least sums a, 2a, c, d */
static void report(const char *shape, int a, int b, int c, int d) {
    int w[5] = {0}, sums[4] = {a, 2 * a, c, d};
    for (int i = 0; i < 4; i++) {
        if (sums[i] > 5 * K + 4) return;
        w[sums[i] % 5] = sums[i];
    }
    if (w[0] || !w[1] || !w[2] || !w[3] || !w[4]) return;      /* not one sum in each class */
    if (is_P(w)) printf("%s %d %d\n", shape, a, b);
}

int main(int argc, char **argv) {
    int all = argc == 3 && strcmp(argv[2], "all") == 0;
    if (argc == 2 + all) K = atoi(argv[1]);
    if (K < 1 || K > 2000) { fprintf(stderr, "usage: solve5 K [all]\n"); return 2; }
    size_t side = K + 1;
    row = K / 8 + 1;
    table = calloc(side * side * side, row);
    /* the winning move found last for each choice of k[2], k[3], k[4], 0 if there was none */
    uint16_t *won = calloc(side * side * side, sizeof(uint16_t));
    if (!table || !won) { fprintf(stderr, "not enough memory\n"); return 2; }

    long long positions = 0, losing = 0;
    uint64_t checksum = 0;
    for (int k1 = 1; k1 <= K; k1++)
        for (int k2 = 0; k2 <= K; k2++)
            for (int k3 = 0; k3 <= K; k3++)
                for (int k4 = 0; k4 <= K; k4++) {
                    int w[5] = {0, 5 * k1 + 1, 5 * k2 + 2, 5 * k3 + 3, 5 * k4 + 4};
                    if (!is_position(w)) continue;
                    positions++;
                    /* the moves that won when k[1], k[2], k[3] or k[4] was one less */
                    uint16_t *here = won + (k2 * side + k3) * side + k4;
                    int guess[4] = {*here, k2 ? here[-(ptrdiff_t)(side * side)] : 0,
                                    k3 ? here[-(ptrdiff_t)side] : 0, k4 ? here[-1] : 0};
                    int x = winning_move(w, guess);
                    if (x) { *here = (uint16_t)x; continue; }
                    losing++;
                    *place(w) |= 1 << k4 % 8;
                    uint64_t h = 0;                 /* for the checksum, a sum over P positions */
                    for (int r = 1; r < 5; r++) h = h * 1000003 + w[r];
                    h = (h ^ h >> 31) * 0x9E3779B97F4A7C15u;
                    checksum += h ^ h >> 29;
                }
    fprintf(stderr, "K %d: %lld positions, %lld P positions, checksum %016llx\n",
            K, positions, losing, (unsigned long long)checksum);

    int top = 5 * K + 4;
    if (all) {
        int w[5] = {0};
        for (w[1] = 6; w[1] <= top; w[1] += 5)
            for (w[2] = 2; w[2] <= top; w[2] += 5)
                for (w[3] = 3; w[3] <= top; w[3] += 5)
                    for (w[4] = 4; w[4] <= top; w[4] += 5)
                        if (is_P(w)) printf("%d %d %d %d\n", w[1], w[2], w[3], w[4]);
        return 0;
    }
    for (int a = 6; a <= top; a++) for (int b = a + 1; b <= top; b++) report("I", a, b, b, 2 * b);
    for (int a = 6; a <= top; a++) for (int b = 6; b <= top; b++) report("II", a, b, b, a + b);
    for (int a = 6; a <= top; a++) for (int b = 6; b <= top; b++) report("III", a, b, 3 * a, b);
    return 0;
}
