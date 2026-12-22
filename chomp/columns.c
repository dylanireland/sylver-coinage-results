/* columns.c: Chomp on the numerical semigroup S = <a, a+1, ..., 2a-c>, solved by columns.
   This is a second solver, written separately from diagrams.py and with another encoding.

   build:  cc -O2 -o columns columns.c
   run:    ./columns c a1 a2 [last [file]]     needs c >= 2 and a1 >= 2c - 1
   output: the same lines as diagrams.py, one for each a from a1 to a2, with columns a, c, "first"
           or "second" or "open", a number x, and the number of lost positions up to x. Here a
           repeat is only looked for at distances that are multiples of a. The default for last is
           200a. If a file is named, the lost positions of the last a are written to it as tables;
           their form is described at write_tables below, and closure.c reads them.

   Positions. An element of S other than 0 is q*a + i with row q >= 1 and column 0 <= i < a. Every
   such place belongs to S except the last c-1 places of row 1. Removing an element removes
   everything above it in its column, so a position is given by the heights H[0..a-1]: H[i] is the
   first row whose place in column i is an element that is gone. A move takes a place (q,i) with
   q < H[i] and lowers every height H[j] to at most q + cap(i,j), where cap(i,j) is the number of
   rows between (q,i) and the first element of (q,i) + S in column j.

   Let k be the least height and r the first column that has it, so x = k*a + r is the least
   element that is gone. The word h[j] = H[j] - k has letters 0..3. For each x the program finds
   the set lost[x] of all words for which the player to move loses, stored as a decision diagram
   (a graph with one node for each different set of continuations). Then it checks that set
   against the rules: no lost word has a move to a lost word, and every other legal word has one.
   Moves to rows below k-2 lead to the position after that first move, which is a win for the
   player to move as long as no smaller first move has been found to win. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define MAXA 200
typedef uint32_t set;                    /* a set of words: 0 = none, 1 = all */
typedef unsigned __int128 big;           /* counts of words */

static int a, c;

static void die(const char *s) { fprintf(stderr, "columns: %s\n", s); exit(1); }
static void *grow(void *p, size_t bytes) { p = realloc(p, bytes); if (!p) die("out of memory"); return p; }

/* ---------- decision diagrams ---------- */
typedef struct { set kid[4], next; int col; } Node;
static Node *N;
static set nnodes = 2, room, *head, *val;
static uint32_t *seen, stamp;
static big *num;

static uint32_t hash4(int col, const set *k) {
    uint64_t h = (uint64_t)col * 0x9E3779B97F4A7C15ULL;
    for (int b = 0; b < 4; b++) { h = (h ^ k[b]) * 0xBF58476D1CE4E5B9ULL; h ^= h >> 29; }
    return (uint32_t)(h >> 7);
}

static void enlarge(void) {
    set old = room;
    room = room ? 2 * room : 1 << 20;
    if (!room) die("too many nodes");
    N = grow(N, room * sizeof *N); head = grow(head, room * sizeof *head); val = grow(val, room * sizeof *val);
    seen = grow(seen, room * sizeof *seen); num = grow(num, room * sizeof *num);
    memset(seen + old, 0, (room - old) * sizeof *seen);
    memset(head, 0, room * sizeof *head);
    if (!old) { memset(N, 0, 2 * sizeof *N); N[0].col = N[1].col = MAXA; }
    for (set u = 2; u < nnodes; u++) {
        uint32_t h = hash4(N[u].col, N[u].kid) & (room - 1);
        N[u].next = head[h]; head[h] = u;
    }
}

static set node(int col, const set *k) {
    if (k[0] == k[1] && k[1] == k[2] && k[2] == k[3]) return k[0];
    uint32_t h = hash4(col, k) & (room - 1);
    for (set u = head[h]; u; u = N[u].next)
        if (N[u].col == col && !memcmp(N[u].kid, k, 4 * sizeof *k)) return u;
    if (nnodes == room) { enlarge(); h = hash4(col, k) & (room - 1); }
    set u = nnodes++;
    memcpy(N[u].kid, k, 4 * sizeof *k); N[u].col = col; N[u].next = head[h]; head[h] = u;
    return u;
}

static set at(set f, int col, int b) { return N[f].col == col ? N[f].kid[b] : f; }

static struct { uint32_t op, f, g, r; } *cache;
#define SLOTS (1u << 22)
static uint32_t slot(uint32_t op, uint32_t f, uint32_t g) {
    uint64_t h = (op * 0x9E3779B97F4A7C15ULL ^ f) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ (h >> 31) ^ g) * 0x94D049BB133111EBULL;
    return (uint32_t)(h >> 40) & (SLOTS - 1);
}

static set minus(set f, set g) {         /* the words of f that are not in g */
    if (f == 0 || g == 1 || f == g) return 0;
    if (g == 0) return f;
    uint32_t s = slot(1, f, g);
    if (cache[s].op == 1 && cache[s].f == f && cache[s].g == g) return cache[s].r;
    int col = N[f].col < N[g].col ? N[f].col : N[g].col;
    set k[4];
    for (int b = 0; b < 4; b++) k[b] = minus(at(f, col, b), at(g, col, b));
    set r = node(col, k);
    cache[s].op = 1; cache[s].f = f; cache[s].g = g; cache[s].r = r;
    return r;
}

static set both(set f, set g) {          /* the words in f or in g */
    if (f == 1 || g == 1) return 1;
    if (f == 0 || f == g) return g;
    if (g == 0) return f;
    uint32_t s = slot(2, f, g);
    if (cache[s].op == 2 && cache[s].f == f && cache[s].g == g) return cache[s].r;
    int col = N[f].col < N[g].col ? N[f].col : N[g].col;
    set k[4];
    for (int b = 0; b < 4; b++) k[b] = both(at(f, col, b), at(g, col, b));
    set r = node(col, k);
    cache[s].op = 2; cache[s].f = f; cache[s].g = g; cache[s].r = r;
    return r;
}

static int to[MAXA][4];                  /* a move, as a map of letters in each column */
static set back(set f) {                 /* the words that the move sends into f */
    if (f < 2) return f;
    if (seen[f] == stamp) return val[f];
    int col = N[f].col;
    set k[4];
    for (int b = 0; b < 4; b++) k[b] = back(N[f].kid[to[col][b]]);
    set r = node(col, k);
    seen[f] = stamp; val[f] = r;
    return r;
}

static big count(set f, int col) {       /* the number of words over the columns col..a-1 */
    big t = 0;
    if (f == 0) return 0;
    if (col == a) return 1;
    if (N[f].col > col) return 4 * count(f, col + 1);
    if (seen[f] == stamp) return num[f];
    for (int b = 0; b < 4; b++) t += count(N[f].kid[b], col + 1);
    seen[f] = stamp; num[f] = t;
    return t;
}

static int member(set f, const unsigned char *w) {
    while (f > 1) f = N[f].kid[w[N[f].col]];
    return f == 1;
}

/* ---------- the game ---------- */
static int cap(int i, int j) {
    if (j == i) return 0;
    if (j < i) return 2 + (i - j <= c - 1);
    return 1 + (j - i >= a - c + 1);
}
static int playable(int q, int i) { return q >= 2 || (q == 1 && i <= a - c); }

static int k, r;                         /* the least element that is gone is k*a + r */
static int lo[MAXA], top[MAXA];          /* the letters lo..top in a column without a second level */

static set legal(void) {                 /* the words of all positions with that least element */
    set f = 1, z[4];
    for (int j = a - 1; j >= 0; j--) {
        for (int b = 0; b < 4; b++) z[b] = (b >= lo[j] && b <= cap(r, j)) ? f : 0;
        f = node(j, z);
    }
    for (int i = 0; i < a; i++)
        for (int j = 0; j < a; j++) {
            if (i == j) continue;
            set bad, y[4];               /* h[j] > h[i] + cap(i,j): not closed under adding S */
            int p = i < j ? i : j, q = i < j ? j : i;
            for (int u = 0; u < 4; u++) {
                for (int v = 0; v < 4; v++) z[v] = i < j ? v > u + cap(i, j) : u > v + cap(i, j);
                y[u] = node(q, z);
            }
            bad = node(p, y);
            f = minus(f, bad);
        }
    return f;
}

static void set_move(int q, int i) {     /* take the place (q,i): letters relative to min(k,q) */
    int base = q < k ? q : k;
    for (int j = 0; j < a; j++)
        for (int b = 0; b < 4; b++) {
            int old = b + k - base, new = q - base + cap(i, j);
            to[j][b] = j == i ? q - base : old < new ? old : new;
        }
    stamp++;
}

/* The lost words among those of f that use only the letters lo and top. There a move at row >= k
   lowers one letter from top to lo and changes nothing else. */
static set choose(set f, int j, uint32_t op) {
    if (f == 0) return 0;
    if (j == a) return 1;
    uint32_t s = slot(op, f, j);
    if (cache[s].op == op && cache[s].f == f && cache[s].g == (uint32_t)j) return cache[s].r;
    set z[4] = {0, 0, 0, 0};
    z[lo[j]] = choose(at(f, j, lo[j]), j + 1, op);
    if (top[j] > lo[j]) z[top[j]] = choose(minus(at(f, j, top[j]), z[lo[j]]), j + 1, op);
    set g = node(j, z);
    cache[s].op = op; cache[s].f = f; cache[s].g = j; cache[s].r = g;
    return g;
}

/* the other words are few: list them */
static unsigned char (*word)[MAXA], cur[MAXA];
static int nwords, wroom;
static void list(set f, int j) {
    if (f == 0) return;
    if (j == a) {
        if (nwords == wroom) { wroom = wroom ? 2 * wroom : 1024; word = grow(word, wroom * sizeof *word); }
        memcpy(word[nwords++], cur, MAXA);
        return;
    }
    for (int b = 0; b < 4; b++) { cur[j] = b; list(at(f, j, b), j + 1); }
}
static int by_size(const void *p, const void *q) {
    int s = 0;
    for (int j = 0; j < a; j++) s += ((const unsigned char *)p)[j] - ((const unsigned char *)q)[j];
    return s ? s : memcmp(p, q, a);
}

/* The lost words of layer k (all rows x = k*a + r up to the end) as an automaton that reads a word
   from left to right. First line: a, c, x. Then for each layer k and column j a line "k j n" and n
   lines, one for each state before column j: the next state for the letters 0, 1, 2, 3, or -1 if no
   lost word goes on like this. The first state is 0. After the last column state 0 means: lost. */
static void write_tables(const char *name, const set *lost, int x) {
    FILE *f = fopen(name, "w");
    if (!f) die("cannot write the tables");
    fprintf(f, "%d %d %d\n", a, c, x);
    for (int layer = 1; layer <= x / a; layer++) {
        set all = 0, *now = grow(NULL, 4 * sizeof *now), *next;
        for (int y = layer * a; y < (layer + 1) * a && y <= x; y++) all = both(all, lost[y]);
        int n = 1, m;
        now[0] = all;
        for (int j = 0; j < a; j++, now = next, n = m) {
            next = grow(NULL, (4 * (size_t)n + 4) * sizeof *next);
            m = 0;
            fprintf(f, "%d %d %d\n", layer, j, n);
            for (int i = 0; i < n; i++)
                for (int b = 0; b < 4; b++) {
                    set t = at(now[i], j, b);
                    int id = t ? 0 : -1;
                    while (t && id < m && next[id] != t) id++;
                    if (id == m) next[m++] = t;
                    fprintf(f, "%d%c", id, b < 3 ? ' ' : '\n');
                }
            free(now);
        }
        free(now);
    }
    if (fclose(f)) die("cannot write the tables");
}

static void print(big n) {
    if (n >= 10) print(n / 10);
    putchar('0' + (int)(n % 10));
}

static void solve(int last, const char *tables) {
    clock_t t0 = clock();
    nnodes = 2;
    memset(head, 0, room * sizeof *head);
    memset(cache, 0, SLOTS * sizeof *cache);
    set *lost = calloc(last + 1, sizeof *lost), known[MAXA] = {0};
    big *upto = calloc(last + 1, sizeof *upto), total = 0;
    int *run = calloc(last / a + 2, sizeof *run), period = 0, x;
    if (!lost || !upto || !run) die("out of memory");
    const char *who = "open";

    for (x = a; x <= last; x++) {
        k = x / a; r = x % a;
        if (!playable(k, r)) continue;
        for (int j = 0; j < a; j++) {
            lo[j] = j == r ? 0 : j < r || !playable(k, j);
            top[j] = j == r || (j > r && !playable(k, j)) ? lo[j] : lo[j] + 1;
        }
        set all = k > 1 && known[r] ? known[r] : legal();
        if (k > 1) known[r] = all;

        /* moves below x */
        set rest = all;
        for (int y = x - 1; y >= a && y / a >= k - 2; y--) {
            if (!playable(y / a, y % a)) continue;
            set_move(y / a, y % a);
            rest = minus(rest, back(lost[y]));
        }

        /* the lost words of row x: first the plain ones, then the others by increasing size */
        set P = choose(rest, 0, 16 + x), plain = 1, z[4];
        for (int j = a - 1; j >= 0; j--) {
            for (int b = 0; b < 4; b++) z[b] = b <= top[j] ? plain : 0;
            plain = node(j, z);
        }
        nwords = 0;
        list(minus(rest, plain), 0);
        qsort(word, nwords, sizeof *word, by_size);
        for (int w = 0; w < nwords; w++) {
            int wins = 0;
            for (int i = 0; i < a && !wins; i++)
                for (int t = i > r ? 0 : 1; t < word[w][i] && !wins; t++) {
                    if (!playable(k + t, i)) continue;
                    unsigned char v[MAXA];
                    for (int j = 0; j < a; j++) { int m = t + cap(i, j); v[j] = word[w][j] < m ? word[w][j] : m; }
                    wins = member(P, v);
                }
            if (wins) continue;
            set one = 1;
            for (int j = a - 1; j >= 0; j--) {
                for (int b = 0; b < 4; b++) z[b] = b == word[w][j] ? one : 0;
                one = node(j, z);
            }
            P = both(P, one);
        }

        /* check the row against the rules, with every move at or above x */
        set left = minus(rest, P);
        if (minus(P, rest)) die("a lost word with a winning move below x");
        for (int i = 0; i < a; i++)
            for (int t = i > r ? 0 : 1; t < 3 && i != r; t++) {
                if (!playable(k + t, i)) continue;
                for (int b = 0; b < 4; b++) z[b] = b <= t;
                set_move(k + t, i);
                set from = minus(back(P), node(i, z));
                if (minus(P, from) != P) die("a move between two lost words");
                left = minus(left, from);
            }
        if (left) die("a word with no move to a lost word was left out");

        lost[x] = P;
        stamp++;
        upto[x] = total += count(P, 0);
        for (int j = 0; j < a; j++) cur[j] = cap(r, j);
        if (member(P, cur)) { who = "first"; break; }

        /* row x + 1 depends only on the 2a - 1 rows before it, and from row 2a on always in the
           same way: when the last 2a - 1 rows agree with earlier ones in the same columns, the
           rows repeat for ever */
        for (int m = 1; x - m * a >= 2 * a && !period; m++) {
            run[m] = lost[x] == lost[x - m * a] ? run[m] + 1 : 0;
            if (run[m] >= 2 * a - 1) period = m * a;
        }
        if (period) { who = "second"; break; }
    }
    if (x > last) x = last;
    if (tables) write_tables(tables, lost, x);
    if (period) x -= period;
    printf("%d\t%d\t%s\t%d\t", a, c, who, x);
    print(period ? upto[x] : total);
    putchar('\n');
    fflush(stdout);
    fprintf(stderr, "a = %d:", a);
    if (period) fprintf(stderr, " repeat at distance %d,", period);
    fprintf(stderr, " %u nodes, %.1f s\n", nnodes, (double)(clock() - t0) / CLOCKS_PER_SEC);
    free(lost); free(upto); free(run);
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: columns c a1 a2 [last]\n"); return 2; }
    c = atoi(argv[1]);
    int a1 = atoi(argv[2]), a2 = atoi(argv[3]);
    if (c < 2 || a1 < 2 * c - 1 || a2 >= MAXA) die("needs c >= 2 and 2c - 1 <= a1 <= a2 < 200");
    enlarge();
    cache = grow(NULL, SLOTS * sizeof *cache);
    for (a = a1; a <= a2; a++) solve(argc > 4 ? atoi(argv[4]) : 200 * a, argc > 5 && a == a2 ? argv[5] : NULL);
    return 0;
}
