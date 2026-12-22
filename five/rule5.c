/* rule5.c: every P position of Sylver coinage that contains 5, inside a box, by the line rule.
   This is the fast program. It keeps no table of positions. README.md defines the words used
   here, and solve5.c is the slow program that follows the definition.

   Moves. A position that contains 5 is fixed by its least sums w[1], ..., w[4] in the classes
   1, 2, 3, 4 mod 5. Fix a class r and write u[i] for the least sum in the class of i r, so
   u[1] = w[r]. Naming x = r mod 5 with x < u[1] gives the position v with
       v[1] = x,   v[i] = min(u[i], v[i-1] + x)   for i = 2, 3, 4.
   An old least sum u[i] (i = 2, 3, 4) survives if u[i] <= v[i-1] + x. As x goes down, v[i-1] + x
   goes down. So each old sum survives down to some threshold and is replaced below it.

   Lines. A line is given by a class r, a subset M of {2, 3, 4} and a number c[i] for each i in M.
   It consists of the positions v, written in the order of r, with v[i] = c[i] for i in M and
   v[i] = v[i-1] + v[1] for the other i in {2, 3, 4}. A position on a line is fixed by its v[1].
   Naming x in u leads to the line of the class r, the set M of the survivors and their values,
   and to the position of this line with v[1] = x.

   A line holds at most one P position. Let v and v' be positions on one line, x = v[1] and
   x' = v'[1] < x. Then v'[i] <= v[i] for every i. Name x' in v and call the result t. We have
   t[1] = x', and if t[i-1] = v'[i-1], then t[i] = min(v[i], v'[i-1] + x'). For i in M this is
   c[i], because c[i] = v'[i] <= v'[i-1] + v'[1]. For i not in M it is v'[i-1] + x' = v'[i],
   because v[i] = v[i-1] + x is larger. So t = v': a move leads from v to v', and v and v' are
   not both P.

   The rule. Store for each line the v[1] of its P position. A position u is N exactly when, for
   some class r and some move x of this class, the number stored for the line of the move is x.
   The thresholds cut the moves of a class into at most four ranges, and the moves of one range
   lead to one line. If all old sums are replaced, M is empty and the move leads to {5,x}, which
   is never P (the paper proves this). So at most 12 stored numbers decide a position, three for
   each class. The program does not use the fact about {5,x}: it treats this line like the others.

   Build:   cc -O2 -o rule5 rule5.c
   Run:     ./rule5 K [all]
   Output:  the same as solve5, line for line.
   Memory:  about 8 (K + 1)^3 bytes. The time grows like K^4; README.md has the measured times. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int K, top;                                             /* top = 5K + 4 */

/* stored[r][M] holds the P positions of the lines of class r with the set M, as v[1], or 0 if
   none is known. Bit i - 2 of M stands for i. The place of a line is found from the values of its
   survivors: u[i] / 5 is a digit in base K + 1, and digit[r][M][i] is its weight, 0 if i is not
   in M. */
static uint16_t *stored[5][8];
static size_t digit[5][8][5];

static inline uint16_t *line(int r, int M, const int u[5]) {
    const size_t *d = digit[r][M];
    return stored[r][M] + u[2] / 5 * d[2] + u[3] / 5 * d[3] + u[4] / 5 * d[4];
}
static inline int larger(int a, int b) { return a > b ? a : b; }

/* does some move of class r lead to a P position? */
static int class_wins(int r, const int u[5]) {
    /* u[i] survives the move x exactly when x >= least[i]; halves and so on are rounded up */
    int least[5] = {0, 0, (u[2] + 1) / 2, larger(u[3] - u[2], (u[3] + 2) / 3),
                    larger(u[4] - u[3], larger((u[4] - u[2] + 1) / 2, (u[4] + 3) / 4))};
    int x = u[1] - 5;                                          /* the largest move of a range */
    while (x > 1) {
        int M = 0, low = 2;                                    /* low <= moves of the range */
        for (int i = 2; i <= 4; i++)
            if (x >= least[i]) { M |= 1 << (i - 2); low = larger(low, least[i]); }
        int p = *line(r, M, u);
        if (low <= p && p <= x) return 1;
        x -= (x - low) / 5 * 5 + 5;
    }
    return 0;
}

/* store a P position on every line through it */
static void store(int r, const int u[5]) {
    for (int M = 0; M < 8; M++) {
        int on = 1;
        for (int i = 2; i <= 4; i++) if (!(M >> (i - 2) & 1) && u[i] != u[i - 1] + u[1]) on = 0;
        if (!on) continue;
        uint16_t *p = line(r, M, u);
        if (*p) { fprintf(stderr, "two P positions on one line: this cannot happen\n"); exit(1); }
        *p = (uint16_t)u[1];
    }
}

/* found[s][a * (top + 1) + b] is 1 if {5,a,b} is a P position in the box with a, b > 5 and the
   shape s */
static char *found[3];
static void set(int s, int a, int b) {
    if (a > 5 && b > 5) found[s][(size_t)a * (top + 1) + b] = 1;
}
/* looks at the shape of a P position; u lists its least sums in the classes a, 2a, 3a, 4a */
static void mark(const int u[5]) {
    int a = u[1];
    if (u[2] != 2 * a) return;
    if (u[3] == 2 * u[4] && a < u[4]) set(0, a, u[4]);
    if (u[4] == a + u[3]) set(1, a, u[3]);
    if (u[3] == 3 * a) set(2, a, u[4]);
}

int main(int argc, char **argv) {
    int all = argc == 3 && strcmp(argv[2], "all") == 0;
    if (argc == 2 + all) K = atoi(argv[1]);
    if (K < 1 || K > 2000) { fprintf(stderr, "usage: rule5 K [all]\n"); return 2; }
    top = 5 * K + 4;

    for (int r = 1; r < 5; r++)
        for (int M = 0; M < 8; M++) {
            size_t size = 1;
            for (int class = 4; class >= 1; class--)           /* class 4 is the last digit */
                for (int i = 2; i <= 4; i++)
                    if (i * r % 5 == class && M >> (i - 2) & 1) {
                        digit[r][M][i] = size;
                        size *= K + 1;
                    }
            stored[r][M] = calloc(size, sizeof(uint16_t));
            if (!stored[r][M]) { fprintf(stderr, "not enough memory\n"); return 2; }
        }
    for (int s = 0; s < 3; s++) {
        found[s] = calloc(top + 1, top + 1);
        if (!found[s]) { fprintf(stderr, "not enough memory\n"); return 2; }
    }

    /* The positions of the box in lexicographic order. The limits of the loops are the conditions
       w[i] + w[j] >= w[i + j]. A move raises no least sum, so it leads to an earlier position. */
    long long positions = 0, losing = 0;
    uint64_t checksum = 0;
    for (int w1 = 6; w1 <= top; w1 += 5)
        for (int w2 = 2; w2 <= top && w2 <= 2 * w1; w2 += 5)
            for (int w3 = 3; w3 <= top && w3 <= w1 + w2; w3 += 5) {
                if (2 * w3 < w1) continue;
                for (int w4 = 4; w4 <= top && w4 <= w1 + w3 && w4 <= 2 * w2; w4 += 5) {
                    if (w2 + w4 < w1 || w3 + w4 < w2 || 2 * w4 < w3) continue;
                    positions++;
                    const int u[5][5] = {{0}, {0, w1, w2, w3, w4}, {0, w2, w4, w1, w3},
                                         {0, w3, w1, w4, w2}, {0, w4, w3, w2, w1}};
                    if (class_wins(4, u[4]) || class_wins(3, u[3]) || class_wins(2, u[2]) ||
                        class_wins(1, u[1])) continue;
                    losing++;
                    for (int r = 1; r < 5; r++) { store(r, u[r]); mark(u[r]); }
                    /* the same checksum as in solve5, a sum over all P positions */
                    uint64_t h = ((w1 * 1000003ull + w2) * 1000003 + w3) * 1000003 + w4;
                    h = (h ^ h >> 31) * 0x9E3779B97F4A7C15u;
                    checksum += h ^ h >> 29;
                    if (all) printf("%d %d %d %d\n", w1, w2, w3, w4);
                }
            }
    fprintf(stderr, "K %d: %lld positions, %lld P positions, checksum %016llx\n",
            K, positions, losing, (unsigned long long)checksum);

    const char *shape_name[3] = {"I", "II", "III"};
    for (int s = 0; s < 3 && !all; s++)
        for (int a = 0; a <= top; a++)
            for (int b = 0; b <= top; b++)
                if (found[s][(size_t)a * (top + 1) + b]) printf("%s %d %d\n", shape_name[s], a, b);
    return 0;
}
