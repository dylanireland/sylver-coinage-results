/* pairs.c: the 4-pairs of Sylver coinage, that is, all odd q < x for which {4, q, x} is a P position
   (the player to move loses).

   build:  cc -O2 -o pairs pairs.c
   run:    ./pairs X               all pairs with x <= X
   output: one line "q x" for each pair, in increasing order of q; checks, a table of the ratios
           x/q and the time go to the error stream.
   Memory grows like X^2/64 bytes and time a little faster than X^2.

   The rule is not new. It is the table rule of Conway in Winning Ways, chapter 18, proved by
   Boyers, Burton, Rushall, Warner and Zurick (Integers 24, 2024, G2, Theorems 2 and 3) and written
   out in full in the file research/sylver-coinage-four-pairs/checks.md of the repository
   1337isnot1337/solved-conjectures (12 December 2026), whose notation is used here.
   Label the odd coins a_u = 2u+3 (u >= 1) and the even coins b_k = 4k+6 (k >= 0). Go through the
   pairs of labels u < v of different parity by increasing u, then by increasing v <= 3u+1, and give
   the pair the least color k in 0..u that is still free at u and at v. A color k < u means that
   {4, a_u, a_v, b_k} is a P position, and k is then used at u and at v. The color u means that
   {4, a_u, a_v} is a P position: (a_u, a_v) is a 4-pair, and from then on every color >= u is
   blocked at v. If no color is free, the pair of labels gets none. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

typedef uint64_t word;
static word **used;                       /* used[w]: the colors < w used at label w, as bits */
static int *limit, *count, *partner;      /* colors below limit[w] may be used at w */

static void die(const char *s) { fprintf(stderr, "pairs: %s\n", s); exit(1); }
static word *colors(int w) {
    if (!used[w] && !(used[w] = calloc((w >> 6) + 1, sizeof(word)))) die("out of memory");
    return used[w];
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: pairs X\n"); return 2; }
    int X = atoi(argv[1]), V = (X - 3) / 2;                     /* the largest label */
    if (X < 5 || X > 2000000) die("needs 5 <= X <= 2000000");
    clock_t t0 = clock();
    used = calloc(V + 1, sizeof *used);
    limit = malloc((V + 1) * sizeof *limit);
    count = calloc(V + 1, sizeof *count);
    partner = calloc(V + 1, sizeof *partner);
    if (!used || !limit || !count || !partner) die("out of memory");
    for (int w = 1; w <= V; w++) limit[w] = w;

    long cells = 0, late = 0, last[2] = {0, 0}, npairs = 0;
    int increasing = 1;
    for (int u = 1; u <= V; u++) {
        word *A = colors(u);
        int v = u + 1;
        for (; v <= V && v <= 3 * u + 1; v += 2) {
            if (partner[u] && count[u] == limit[u]) break;      /* nothing is left to place at u */
            word *B = colors(v), free;
            int j = (v - u - 1) >> 7;                           /* smaller colors are used at u */
            while (!(free = ~(A[j] | B[j]))) j++;
            int k = 64 * j + __builtin_ctzll(free);
            cells++;
            if (k < limit[u] && k < limit[v]) {
                word bit = (word)1 << (k & 63);
                A[k >> 6] |= bit; B[k >> 6] |= bit;
                count[u]++; count[v]++;
                if (partner[u] > u) late++;
            } else if (k == u && !partner[u] && !partner[v]) {
                partner[u] = v; partner[v] = u; limit[v] = u;
            }
        }
        if (v <= V && (!partner[u] || count[u] != limit[u])) die("a row is not full: this cannot happen");
        free(used[u]); used[u] = 0;
        if (partner[u] > u) {
            printf("%d\t%d\n", 2 * u + 3, 2 * partner[u] + 3);
            npairs++;
            if (partner[u] <= last[u & 1]) increasing = 0;
            last[u & 1] = partner[u];
        }
    }

    /* every q up to `whole` that is the smaller member of its pair is in the list */
    int whole = V, bound = 1;
    for (int u = V; u >= 1; u--) if (!partner[u]) whole = u - 1;
    for (int u = 2; u <= V; u++) if (partner[u] > u && 2 * partner[u] + 3 > 3 * (2 * u + 3) - 8) bound = 0;
    fprintf(stderr, "%ld pairs with x <= %d; the list is complete for q <= %d\n", npairs, X, 2 * whole + 3);
    fprintf(stderr, "partners increase with q in each class modulo 4: %s\n", increasing ? "yes" : "NO");
    fprintf(stderr, "x <= 3q - 8 for q >= 7: %s\n", bound ? "yes" : "NO");
    fprintf(stderr, "colors placed at the smaller member beyond its partner: %ld\n", late);
    fprintf(stderr, "    q from         to    pairs   least x/q  largest x/q  sum x/sum q\n");
    static const int cut[] = {5, 100, 1000, 10000, 20000, 40000, 80000, 160000, 320000, 640000, 2000000};
    for (int i = 0; i < 10 && cut[i] <= 2 * whole + 3; i++) {
        int hi = cut[i + 1] - 1 < 2 * whole + 3 ? cut[i + 1] - 1 : 2 * whole + 3;
        long n = 0;
        double small = 9, large = 0, sq = 0, sx = 0;
        for (int u = (cut[i] | 1) / 2 - 1; 2 * u + 3 <= hi; u++) {
            if (partner[u] < u) continue;
            double q = 2 * u + 3, x = 2.0 * partner[u] + 3;
            n++; sq += q; sx += x;
            if (x / q < small) small = x / q;
            if (x / q > large) large = x / q;
        }
        fprintf(stderr, "%10d %10d %8ld   %.6f     %.6f     %.6f\n", cut[i], hi, n, small, large, sx / sq);
    }
    fprintf(stderr, "%ld cells, %.1f s\n", cells, (double)(clock() - t0) / CLOCKS_PER_SEC);
    return 0;
}
