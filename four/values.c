/* values.c: Grundy values of the Sylver coinage positions {4, 4k+6}, k = 0..K.

   build:  cc -O2 -o values values.c
   run:    ./values K M            K <= 60 and M <= 63; M must be at least the value for k = K
   output: one line with K, the coin 4K+6, its value, and the rows of the first repeat; the values
           for all k <= K, the checks and the time go to the error stream.

   Notation (from "A finite test at fixed even coin and finite level" in the repository
   1337isnot1337/solved-conjectures, which also proves that the test is right). The odd coins are
   a_i = 2i+3 (i >= 1) and the even coins are b_k = 4k+6 (k >= 0). Let F(i,j,k) be the value of
   {4, a_i, a_j, b_k} for i < j of different parity. If j >= i+2k+3, then a_j is a sum of 4, a_i
   and b_k, and the value is T(i,k), the value of {4, a_i, b_k}. So row i, layer k has the entries
   E(i,k,s) = F(i, i+2s+1, k) for s = 0..k and E(i,k,k+1) = T(i,k). If k > i, then b_k is a sum of
   4 and a_i, and layer k is a copy of layer i. The moves from E(i,k,s) with k <= i lead to
     2:              value i
     3:              value 2, or 1 if i = 1 (then 5 is on the board)
     odd, above a_i: E(i,k,s') for s' < s
     odd, a_(i-d):   E(i-d, k, (d-1)/2) for odd d, E(i-d, k, s+d/2) for even d
     even, b_t:      E(i,t,s) for t < k
   where the last entry T is meant whenever the third index is too large. For d >= 2K+3 it always
   is. So row i needs only the 2K+2 rows before it and, for each layer, the set of all T(p,k) from
   older rows. Values above M are all treated as one symbol; this does not disturb the smaller
   ones. From row max(2K+3, M)+1 on the rule no longer depends on i, so once the last 2K+2 rows
   and the sets of older T are the same as at an earlier row, everything repeats, and no further
   value <= M ever appears among the T(p,k). The value of {4, b_k} is then the least number that
   is not 2 (move 3), not the value of an earlier {4, b_t}, and not in the set of layer k. (The
   move 2 leads to a position of value omega.) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define KMAX 60
typedef uint64_t bits;                       /* a set of values 0..63; an entry is a set of one or none */

static int K, M, L;                          /* L = 2K+2 rows are kept */
static int row;                              /* the last row computed */
static bits ring[2 * KMAX + 3][KMAX + 1][KMAX + 2], older[KMAX + 1];
static int changed;                          /* the last row at which a set of older T grew */

static void die(const char *s) { fprintf(stderr, "values: %s\n", s); exit(1); }
static int least(bits b) { return ~b ? __builtin_ctzll(~b) : 64; }      /* least value not in b */
static int cut(int s, int k) { return s < k + 1 ? s : k + 1; }

static void restart(void) { row = changed = 0; memset(older, 0, sizeof older); memset(ring, 0, sizeof ring); }

static void next_row(void) {
    int i = ++row;
    bits (*now)[KMAX + 2] = ring[i % (L + 1)];
    int near = i - 1 < L ? i - 1 : L;
    for (int k = 0; k <= K; k++) {
        if (k > i) {
            for (int s = 0; s <= k + 1; s++) now[k][s] = now[i][cut(s, i)];
            continue;
        }
        bits base = older[k] | (i == 1 ? 2 : 4);
        if (i <= M) base |= (bits)1 << i;
        for (int d = 1; d <= near; d += 2) base |= ring[(i - d) % (L + 1)][k][cut((d - 1) / 2, k)];
        for (int s = 0; s <= k + 1; s++) {
            bits b = base;
            for (int d = 2; d <= near; d += 2) b |= ring[(i - d) % (L + 1)][k][cut(s + d / 2, k)];
            for (int t = 0; t < k; t++) b |= now[t][cut(s, t)];
            int v = least(b);
            now[k][s] = v <= M ? (bits)1 << v : 0;
            base |= now[k][s];
        }
    }
    if (i > L)                               /* row i-L leaves the window */
        for (int k = 0; k <= K; k++) {
            bits t = older[k] | ring[(i - L) % (L + 1)][k][k + 1];
            if (t != older[k]) { older[k] = t; changed = i; }
        }
}

/* what the rows after the last one depend on: the last L rows, oldest first, and the older T */
static size_t save(bits *out) {
    size_t m = 0;
    for (int d = L - 1; d >= 0; d--)
        for (int k = 0; k <= K; k++)
            for (int s = 0; s <= k + 1; s++) out[m++] = ring[(row - d) % (L + 1)][k][s];
    for (int k = 0; k <= K; k++) out[m++] = older[k];
    return m;
}

/* ---------- the same values straight from the definition ----------
   A position with 4 and an odd coin is given by its least members w[1], w[2], w[3] in the classes
   1, 2, 3 mod 4. A move x < w[x mod 4], x >= 2, adds x and closes under sums. */
typedef struct { int w1, w2, w3, value; } Entry;
static Entry *tab;
static size_t tsize, tused;
static int direct(int w1, int w2, int w3) {
    if (w1 == 1) die("the move 1 is not used");
    size_t h = (((size_t)w1 * 1000003 ^ (size_t)w2) * 1000003 ^ (size_t)w3) * 0x9E3779B97F4A7C15ULL >> 20;
    for (h &= tsize - 1; tab[h].w1; h = (h + 1) & (tsize - 1))
        if (tab[h].w1 == w1 && tab[h].w2 == w2 && tab[h].w3 == w3) return tab[h].value;
    int w[4] = {0, w1, w2, w3}, top = w1 > w2 ? w1 : w2;
    if (w3 > top) top = w3;
    char *seen = calloc(top + 1, 1);
    if (!seen) die("out of memory");
    for (int x = 2; x < top; x++) {
        if (x >= w[x % 4]) continue;
        int v[4] = {0, 0, 0, 0};
        for (int r = 1; r < 4; r++) {
            v[r] = w[r];
            for (int m = 1; m < 4; m++) {
                int y = w[((r - m * x) % 4 + 4) % 4] + m * x;
                if (y < v[r]) v[r] = y;
            }
        }
        int g = direct(v[1], v[2], v[3]);
        if (g <= top) seen[g] = 1;
    }
    int g = 0;
    while (seen[g]) g++;
    free(seen);
    for (h = (((size_t)w1 * 1000003 ^ (size_t)w2) * 1000003 ^ (size_t)w3) * 0x9E3779B97F4A7C15ULL >> 20 & (tsize - 1);
         tab[h].w1; h = (h + 1) & (tsize - 1)) ;
    tab[h].w1 = w1; tab[h].w2 = w2; tab[h].w3 = w3; tab[h].value = g;
    if (++tused > tsize / 2) die("table for the direct check too small");
    return g;
}

/* compare the current row with the definition */
static long check_row(void) {
    long n = 0;
    int i = row, a = 2 * i + 3;
    for (int k = 0; k <= K; k++)
        for (int s = 0; s <= k + 1; s++) {
            int b = 4 * k + 6, j = i + 2 * s + 1, c = 2 * j + 3;
            if (b > 2 * a) b = 2 * a;                          /* close {4, a_i, a_j, b_k} under sums */
            if (c > a + b) c = a + b;
            int g = i % 2 ? direct(a, b, c) : direct(c, b, a);
            bits e = ring[i % (L + 1)][k][s];
            if (e != (g <= M ? (bits)1 << g : 0)) die("the rows disagree with the definition");
            n++;
        }
    return n;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: values K M\n"); return 2; }
    K = atoi(argv[1]); M = atoi(argv[2]);
    if (K < 0 || K > KMAX || M < 0 || M > 63) die("needs 0 <= K <= 60 and 0 <= M <= 63");
    clock_t t0 = clock();
    L = 2 * K + 2;
    int start = (2 * K + 3 > M ? 2 * K + 3 : M) + 1, checked = start + L;
    size_t len = (size_t)L * (K + 1) * (K + 4) / 2 + K + 1;
    bits *one = malloc(len * sizeof *one), *two = malloc(len * sizeof *two);
    tsize = 1 << 22; tab = calloc(tsize, sizeof *tab);
    if (!one || !two || !tab) die("out of memory");

    /* first pass: find a repeat with the help of a hash of each state */
    size_t room = 1 << 16;
    uint64_t *hash = malloc(room * sizeof *hash), *rowhash = calloc(L, sizeof *rowhash), roll = 0, power = 1;
    for (int d = 0; d < L; d++) power *= 0x9E3779B97F4A7C15ULL;
    size_t slots = 1 << 24;
    int *slot = calloc(slots, sizeof *slot), r1 = 0, r2 = 0;
    if (!hash || !rowhash || !slot) die("out of memory");
    long compared = 0;
    restart();
    while (!r2) {
        next_row();
        if (row <= checked) compared += check_row();
        uint64_t h = 0;
        for (int k = 0; k <= K; k++)
            for (int s = 0; s <= k + 1; s++) { h = (h ^ ring[row % (L + 1)][k][s]) * 0xBF58476D1CE4E5B9ULL; h ^= h >> 31; }
        roll = roll * 0x9E3779B97F4A7C15ULL + h - rowhash[row % L] * power;
        rowhash[row % L] = h;
        if ((size_t)row == room) { room *= 2; hash = realloc(hash, room * sizeof *hash); if (!hash) die("out of memory"); }
        hash[row] = roll;
        if (row < start) continue;
        if ((size_t)row > slots / 2) die("no repeat within 8 million rows");
        size_t p = (roll ^ roll >> 29) & (slots - 1);
        while (slot[p] && !(hash[slot[p]] == roll && slot[p] >= changed)) p = (p + 1) & (slots - 1);
        if (slot[p]) { r1 = slot[p]; r2 = row; }
        slot[p] = row;
    }

    /* second pass: compare the two states themselves */
    restart();
    while (row < r1) next_row();
    save(one);
    while (row < r2) next_row();
    if (save(two) != len || memcmp(one, two, len * sizeof *one)) die("the states differ: a hash collision");

    /* the values */
    bits used = 4;                           /* the move 3 has value 2 */
    int value = 0;
    fprintf(stderr, "values for k = 0..%d:", K);
    for (int k = 0; k <= K; k++) {
        value = least(used | older[k]);
        if (value > M) die("M is too small");
        used |= (bits)1 << value;
        fprintf(stderr, " %d", value);
    }
    fprintf(stderr, "\n%ld entries (rows up to %d) agree with the definition; %zu positions; %.1f s\n",
            compared, checked, tused, (double)(clock() - t0) / CLOCKS_PER_SEC);
    printf("%d\t%d\t%d\t%d\t%d\n", K, 4 * K + 6, value, r1, r2);
    return 0;
}
