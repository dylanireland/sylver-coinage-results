/* lines.c: a second program for the Grundy values of the Sylver coinage positions {4, 4k+6}. It
   shares no code with values.c, uses other coordinates and searches for the repeat without hashing.

   build:  cc -O2 -o lines lines.c
   run:    ./lines K M             K <= 60 and M <= 63; M must be at least the value for k = K
   output: one line with K, 4K+6 and its value, like the first three columns of values.tsv; all
           values for k <= K and the period go to the error stream.

   A position with 4 and an odd coin is written (n,c,k) if its least members in the classes 1, 2, 3
   modulo 4 are 4n+1, 4c+2, 4k+3. Adding a coin and closing under sums gives:
     4m+1, 1 <= m < n:   (m, c', min(k, m+c'))     with c' = min(c, 2m)
     4m+2, 0 <= m < c:   (min(n, m+k+1), m, min(k, m+n))
     4m+3, 0 <= m < k:   (min(n, m+c'+1), c', m)   with c' = min(c, 2m+1)
   Line n consists of the (n,c,k) with c <= C = K+1; there n-c-1 <= k <= n+c. The two ends of that
   range are {4, 4n+1, 4c+2} (k = n+c) and {4, 4c+2, 4k+3} (k = n-c-1). Let L = 2C+2. If n is large,
   the moves from line n to the lines up to n-L lead exactly to all ends (l,c,.) with l <= n-L and to
   the positions {4,x} with x odd and x < 2c+1. So the values up to M on line n depend on the L lines
   before it and, for each c, on the set far[c] of the values up to M of those ends and of those
   {4,x}. When the L lines and the sets have occurred before, everything repeats. Then far[c] holds
   every value up to M that a move from {4, 4c+2} to an odd coin can reach, and the value of
   {4, 4c+2} is the least number not in far[c] and not the value of {4, 4c'+2} for some c' with
   0 < c' < c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define CMAX 61
#define RING 128                             /* more than L */
typedef uint64_t bits;
static int C, M, L, first;                   /* lines up to `first` are computed move by move */
static bits line_[RING][CMAX + 1][2 * CMAX + 2], far_[CMAX + 1];
static int *exact;                           /* full values for the lines up to `first` */

static void die(const char *s) { fprintf(stderr, "lines: %s\n", s); exit(1); }
static int min(int x, int y) { return x < y ? x : y; }
static bits *at(int n, int c, int k) { return &line_[n % RING][c][k - (n - c - 1)]; }
static int *full(int n, int c, int k) { return &exact[((size_t)n * (C + 1) + c) * (2 * C + 2) + k - (n - c - 1)]; }
static bits bit(int v) { return v <= M ? (bits)1 << v : 0; }

/* the value of (n,c,k) from all moves, one after another */
static int by_moves(int n, int c, int k) {
    static char seen[100000];
    int top = 4 * (n + c + k) + 8, v = 0;
    memset(seen, 0, top + 1);
    for (int m = 1; m < n; m++) { int d = min(c, 2 * m); seen[*full(m, d, min(k, m + d))] = 1; }
    for (int m = 0; m < c; m++) seen[*full(min(n, m + k + 1), m, min(k, m + n))] = 1;
    for (int m = 0; m < k; m++) { int d = min(c, 2 * m + 1); seen[*full(min(n, m + d + 1), d, m)] = 1; }
    while (seen[v]) v++;
    return v;
}

/* line n from the L lines before it and far_. For fixed c the moves are grouped: 4m+3 with
   m < n-c-1 and 4m+1 with m <= k-c lead to ends of earlier lines, whatever k is. */
static void compute(int n) {
    for (int k = n - 1; k <= n; k++) *at(n, 0, k) = bit(n + k - 1);   /* {2, 4n+1} or {2, 4n-1} */
    for (int c = 1; c <= C; c++) {
        bits s = far_[c];                    /* all values seen that also count for the larger k */
        for (int m = n - L - c; m < n - c - 1; m++) s |= *at(m + c + 1, c, m);
        for (int m = n - L + 1; m < n - 2 * c - 1; m++) s |= *at(m, c, m + c);
        for (int k = n - c - 1; k <= n + c; k++) {
            if (k < n + c) s |= *at(k - c, c, k);                     /* 4m+1 with m = k-c */
            bits t = s;
            for (int m = k - c + 1; m < n; m++) t |= *at(m, c, k);
            for (int m = 0; m < c; m++) t |= *at(min(n, m + k + 1), m, min(k, m + n));
            *at(n, c, k) = ~t ? bit(__builtin_ctzll(~t)) : 0;
            s |= *at(n, c, k);               /* 4m+3 with m = k, from the points (n,c,k+1), ... */
        }
    }
}

static void retire(int l) {                  /* line l is now more than L-1 lines back */
    for (int c = 1; c <= C; c++) {
        if (2 * l >= c) far_[c] |= *at(l, c, l + c);
        if (l - c - 1 >= 0 && c <= 2 * (l - c - 1) + 1) far_[c] |= *at(l, c, l - c - 1);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: lines K M\n"); return 2; }
    C = atoi(argv[1]) + 1; M = atoi(argv[2]);
    if (C < 1 || C > CMAX || M < 0 || M > 63) die("needs 0 <= K <= 60 and 0 <= M <= 63");
    clock_t t0 = clock();
    L = 2 * C + 2;
    int deep = 3 * C + L + M / 2 + 2;        /* from here on the description above holds */
    first = deep + L;
    exact = calloc(((size_t)first + 1) * (C + 1) * (2 * C + 2), sizeof *exact);
    if (!exact) die("out of memory");

    /* lines up to `first` move by move; from line `deep` on also by the short rule, to compare */
    for (int n = 1; n <= first; n++) {
        if (n > L) retire(n - L);
        for (int c = 0; c <= C; c++)
            for (int k = n - c - 1; k <= n + c; k++) *at(n, c, k) = 0;
        for (int c = 0; c <= min(C, 2 * n); c++)
            for (int k = n - c - 1; k <= n + c; k++) {
                if (k < 0 || c > 2 * k + 1) continue;
                *full(n, c, k) = by_moves(n, c, k);
                *at(n, c, k) = bit(*full(n, c, k));
            }
        if (n < deep) continue;
        if (n == deep)                       /* {4,x} for odd x < 2c+1 */
            for (int c = 1; c <= C; c++)
                for (int m = 0; 2 * m < c; m++) {
                    if (m) far_[c] |= bit(*full(m, 2 * m, 3 * m));
                    if (2 * m + 1 < c) far_[c] |= bit(*full(3 * m + 2, 2 * m + 1, m));
                }
        compute(n);
        for (int c = 0; c <= C; c++)
            for (int k = n - c - 1; k <= n + c; k++)
                if (*at(n, c, k) != bit(*full(n, c, k))) die("the short rule disagrees with the moves");
    }

    /* Brent's search for a repeat: compare each state with a saved one, saved at doubling times */
    size_t size = sizeof line_[0];
    char *saved = malloc(L * size);
    bits saved_far[CMAX + 1];
    if (!saved) die("out of memory");
    long n = first, start = first, power = 1;
    for (;;) {
        for (int d = 0; d < L; d++) memcpy(saved + d * size, line_[(n - d) % RING], size);
        memcpy(saved_far, far_, sizeof far_);
        start = n;
        int found = 0;
        while (n < start + power && !found) {
            n++;
            retire(n - L);
            compute(n);
            found = !memcmp(saved, line_[n % RING], size) && !memcmp(saved_far, far_, sizeof far_);
            for (int d = 1; d < L && found; d++) found = !memcmp(saved + d * size, line_[(n - d) % RING], size);
        }
        if (found) break;
        power *= 2;
        if (power > 1L << 24) die("no repeat found");
    }

    /* The sets far_ no longer grow, so no end on a later line has a value up to M that is new. The
       ends in the last L lines are not in far_ yet: add them. */
    for (int d = L - 1; d >= 0; d--) retire(n - d);
    bits used = 0;
    int value = 0;
    fprintf(stderr, "values for k = 0..%d:", C - 1);
    for (int c = 1; c <= C; c++) {
        bits s = used | far_[c];
        value = ~s ? __builtin_ctzll(~s) : 64;
        if (value > M) die("M is too small");
        used |= (bits)1 << value;
        fprintf(stderr, " %d", value);
    }
    fprintf(stderr, "\nperiod %ld lines (%ld rows of values.c); moves checked on lines %d to %d; %.1f s\n",
            n - start, 2 * (n - start), deep, first, (double)(clock() - t0) / CLOCKS_PER_SEC);
    printf("%d\t%d\t%d\n", C - 1, 4 * C + 2, value);
    return 0;
}
