/* table5.c: the outcome of every position of a box of Sylver coinage positions that contain 5, with
   one bit for each position. Third program for the tables of the paper.

   Copyright (c) 2026 Dylan Ireland. MIT License, see the file LICENSE.

   build:  cc -O2 -o table5 table5.c -lpthread          (C11, POSIX threads)
   usage:  ./table5 K [THREADS [PAIRS [LIST]]]

   The game. Two players take turns naming positive integers. A number that is a sum of numbers
   named before, repetitions allowed, may not be named, and whoever names 1 loses. Naming 1 loses
   at once, so only the other moves count: a position is an N position if some move leads to a P
   position, and a P position if none does. In a P position the player to move loses with best play.

   The box. In a position that contains 5 let w_r be the least sum of numbers named that leaves the
   remainder r on division by 5 (r = 1, 2, 3, 4). A number with the remainder r, or of the class r,
   can be named exactly when it is less than w_r, so the four numbers determine the position. The box
   K holds all positions with w_r <= 5K + r for every r. A move never makes a w_r larger, so play
   stays in the box.

   The method. Every position of the box has one bit, which is 0 at the start. The positions are
   taken by increasing genus (the number of integers that can still be named, counting 1), and every
   move lowers the genus. When the turn of a position comes and its bit is still 0, no move leads
   from it to a P position. Then it is P, and the bit of every position of the box that has a move
   to it is set to 1, which means N. Only the effect of a move on w is used: naming x, of class r,
   replaces u = (w_r, w_2r, w_3r, w_4r) (indices modulo 5) by v with

       v_1 = x,   v_i = min(u_i, v_(i-1) + x)   for i = 2, 3, 4.

   Read backwards: the positions with a move to v are those with u_1 > v_1, with u_i = v_i where
   v_i < v_(i-1) + v_1, and with any u_i >= v_i where v_i = v_(i-1) + v_1. Lines of positions and the
   rule proved in the paper are not used. The program shares no code with solve5.c and rule5.c; only
   the definition of the checksum is the same.

   For K <= 30 the program then goes over the box once more and checks every outcome from the
   definition, with positions as sets of numbers.

   Input:   the numbers on the command line. THREADS is 4 if it is not given.
   Output:  for K and for each of 80, 160, 320, 420, 640 below K: the number of positions of the
            box, the number of P positions, the numbers of P positions {5,a,b} with a, b > 5 of the
            shapes I, II, III of the paper (Table 1), and a checksum of the list of P positions,
            the same as in the output of solve5.c and rule5.c, so that whole lists are compared:
            the sum over all P positions, modulo 2^64, of h computed from w_1, ..., w_4 as
                h = ((w_1 * 1000003 + w_2) * 1000003 + w_3) * 1000003 + w_4,
                h = (h xor floor(h / 2^31)) * 0x9E3779B97F4A7C15,   h = h xor floor(h / 2^29).
            PAIRS: file for these P positions {5,a,b}, one per line: shape, a, b, sorted. In the
            shapes II and III, a is the number whose double is one of the four w_r; in shape I,
            a < b.
            LIST:  file for all P positions, one per line: w_1 w_2 w_3 w_4, by increasing genus
            (sort the file before comparing it with another one).
   Memory:  (number of positions)/8 + 4 (K+1)^3 bytes: 32 MB for K = 160, 0.4 GB for K = 320,
            1.0 GB for K = 420, 4.7 GB for K = 640.
   Time:    with 4 threads on a desktop PC: 1 second for K = 160, 20 seconds for K = 320, 1 minute
            for K = 420, 8 minutes for K = 640.

   To reproduce the paper:
       ./table5 160 4                 the rows K = 80 and K = 160 of Table 1
       ./table5 640 4 pairs.txt       all rows of Table 1; pairs.txt gives Tables 2 and 3 and the
                                      lists of pairs
   The rows are
       K      positions       P positions        I    II   III   checksum
       80     7506862         106605            40    75    13   ff6ba15e869c06e3
       160    115744409       833702            86   171    20   1126b251ee58a5d3
       320    1817728782      6712402          163   373    27   c2bfdd652d7e915d
       420    5370254050      15095012         203   509    39   5b596fb4aaef5ada
       640    28813142969     52975296         289   777    47   84af153c1239d7ed    */

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef uint64_t u64;
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MAXTHREADS 64

static int K, D, nthreads = 4;                     /* D = K + 1 */

static void fail(const char *what)
{
    fprintf(stderr, "table5: %s\n", what);
    exit(1);
}

/* ---------- the positions of the box ----------

   With w_r = 5 k_r + r the box is 0 <= k_r <= K. Four numbers w_r belong to a position exactly when
   w_i + w_j >= w_(i+j) for all classes i, j (indices modulo 5, w_0 = 0) and 1 is not a sum. In terms
   of k_1..k_4 this is
       2k1 >= k2    k1+k2 >= k3    k1+k3 >= k4    2k2 >= k4
       k2+k4+1 >= k1    2k3+1 >= k1    k3+k4+1 >= k2    2k4+1 >= k3    k1 >= 1.                    */

/* for given k2, k3, k4 the values k1 <= top that give a position are the interval lo..hi */
static int range1(int k2, int k3, int k4, int top, int *lo, int *hi)
{
    if (2 * k2 < k4 || k3 + k4 + 1 < k2 || 2 * k4 + 1 < k3) return 0;
    *lo = MAX(MAX(1, (k2 + 1) / 2), MAX(k3 - k2, k4 - k3));
    *hi = MIN(top, MIN(k2 + k4 + 1, 2 * k3 + 1));
    return *lo <= *hi;
}

/* for given k3, k4 and genus g the values k2 that give a position with k1 = g - k2 - k3 - k4 */
static int range2(int k3, int k4, int g, int *lo, int *hi)
{
    int s = g - k3 - k4;                           /* k1 + k2 */
    if (2 * k4 + 1 < k3 || s < k3 || s < 1) return 0;
    *lo = MAX(MAX((k4 + 1) / 2, s - K), s - 2 * k3 - 1);
    if (s > k4 + 1) *lo = MAX(*lo, (s - k4) / 2);
    *hi = MIN(MIN(MIN(K, k3 + k4 + 1), MIN(s - 1, 2 * s / 3)), s - k4 + k3);
    return *lo <= *hi;
}

static u64 positions_in_box(int top)
{
    u64 n = 0;
    int lo, hi;
    for (int k4 = 0; k4 <= top; k4++)
        for (int k3 = 0; k3 <= top; k3++)
            for (int k2 = 0; k2 <= top; k2++)
                if (range1(k2, k3, k4, top, &lo, &hi)) n += (u64)(hi - lo + 1);
    return n;
}

/* ---------- one bit for each position ----------

   The positions with the same k2, k3, k4 have consecutive bits. The first bit of such a row is found
   from the start of the block (k4,k3) and a 32-bit offset inside the block. */

static u64 *block, nbits;
static uint32_t *row;
static _Atomic u64 *bits;

static void make_table(void)
{
    size_t d = (size_t)D;
    block = malloc(d * d * sizeof *block);
    row = malloc(d * d * d * sizeof *row);
    if (!block || !row) fail("not enough memory");
    u64 n = 0;
    for (int k4 = 0; k4 <= K; k4++)
        for (int k3 = 0; k3 <= K; k3++) {
            size_t b = (size_t)k4 * d + (size_t)k3;
            u64 start = n;
            block[b] = start - (u64)D;             /* so that the offsets below are not negative */
            for (int k2 = 0; k2 <= K; k2++) {
                int lo, hi;
                row[b * d + (size_t)k2] = 0;
                if (!range1(k2, k3, k4, K, &lo, &hi)) continue;
                row[b * d + (size_t)k2] = (uint32_t)(n - start + (u64)(D - lo));
                n += (u64)(hi - lo + 1);
            }
        }
    nbits = n;
    bits = calloc((size_t)(n / 64 + 1), sizeof *bits);
    if (!bits) fail("not enough memory");
}

static inline u64 bit_of(const int *w)             /* w_r / 5 rounded down is k_r */
{
    size_t b = (size_t)(w[4] / 5) * (size_t)D + (size_t)(w[3] / 5);
    return block[b] + row[b * (size_t)D + (size_t)(w[2] / 5)] + (u64)(w[1] / 5);
}

static inline int is_n(u64 b)
{
    return (int)(atomic_load_explicit(&bits[b / 64], memory_order_relaxed) >> (b % 64) & 1);
}

static inline void set_bits(u64 word, u64 mask)
{
    if ((atomic_load_explicit(&bits[word], memory_order_relaxed) & mask) != mask)
        atomic_fetch_or_explicit(&bits[word], mask, memory_order_relaxed);
}

static void set_range(u64 a, u64 b)                /* the bits a, a+1, ..., b */
{
    u64 first = ~(u64)0 << (a % 64), last = ~(u64)0 >> (63 - b % 64);
    if (a / 64 == b / 64) {
        set_bits(a / 64, first & last);
        return;
    }
    set_bits(a / 64, first);
    for (u64 i = a / 64 + 1; i < b / 64; i++) set_bits(i, ~(u64)0);
    set_bits(b / 64, last);
}

/* ---------- a P position marks every position that has a move to it ---------- */

static void mark_from(const int *w)
{
    for (int r = 1; r < 5; r++) {                  /* the move x has class r, so x = w_r */
        int c[5], v[5], top[5], u[5], s[5];
        for (int i = 1; i < 5; i++) {
            c[i] = i * r % 5;
            v[i] = w[c[i]];
        }
        int x = v[1];
        /* u_i can be larger than v_i only where v_i = v_(i-1) + x */
        for (int i = 2; i < 5; i++) top[i] = v[i] == v[i - 1] + x ? 5 * K + c[i] : v[i];
        for (u[2] = v[2]; u[2] <= top[2]; u[2] += 5)
            for (u[3] = v[3]; u[3] <= top[3]; u[3] += 5)
                for (u[4] = v[4]; u[4] <= MIN(top[4], 2 * u[2]); u[4] += 5) {
                    /* the other two inequalities without u_1 (2u_2 >= u_4 is in the loop), then the
                       interval that the remaining five leave for u_1 */
                    if (u[3] + u[4] < u[2] || 2 * u[4] < u[3]) continue;
                    int lo = MAX(MAX(x + 5, (u[2] + 1) / 2), MAX(u[3] - u[2], u[4] - u[3]));
                    int hi = MIN(5 * K + r, MIN(u[2] + u[4], 2 * u[3]));
                    lo += ((r - lo) % 5 + 5) % 5;
                    if (lo > hi) continue;
                    s[c[2]] = u[2];
                    s[c[3]] = u[3];
                    s[c[4]] = u[4];
                    s[r] = lo;
                    if (r == 1) {
                        u64 b = bit_of(s);
                        set_range(b, b + (u64)((hi - lo) / 5));
                    } else {
                        for (; s[r] <= hi; s[r] += 5) {
                            u64 b = bit_of(s);
                            set_bits(b / 64, (u64)1 << (b % 64));
                        }
                    }
                }
    }
}

/* ---------- the positions by increasing genus, with threads ---------- */

static u64 hash(const int *w)
{
    u64 h = (((u64)w[1] * 1000003 + (u64)w[2]) * 1000003 + (u64)w[3]) * 1000003 + (u64)w[4];
    h = (h ^ (h >> 31)) * 0x9E3779B97F4A7C15u;
    return h ^ (h >> 29);
}

static int box[8], nbox;                           /* the boxes that are counted */

typedef struct {
    int (*p)[5];                                   /* P positions of the present genus */
    size_t n, room;
    u64 seen, found[8], sum[8];
    char pad[128];                                 /* keeps the threads on separate cache lines */
} worker;

static worker wk[MAXTHREADS];
static atomic_int next_k4;
static atomic_size_t next_p[MAXTHREADS];
static FILE *list;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static int waiting;
static unsigned turn;

/* wait for all threads; the last one to arrive first calls f */
static void meet(void (*f)(void))
{
    pthread_mutex_lock(&mutex);
    unsigned t = turn;
    if (++waiting == nthreads) {
        f();
        waiting = 0;
        turn++;
        pthread_cond_broadcast(&cond);
    }
    while (t == turn) pthread_cond_wait(&cond, &mutex);
    pthread_mutex_unlock(&mutex);
}

static void after_search(void)
{
    for (int i = 0; i < nthreads; i++) {
        atomic_store(&next_p[i], 0);
        if (list)
            for (size_t j = 0; j < wk[i].n; j++)
                fprintf(list, "%d %d %d %d\n", wk[i].p[j][1], wk[i].p[j][2], wk[i].p[j][3],
                        wk[i].p[j][4]);
    }
}

static void after_marking(void)
{
    atomic_store(&next_k4, 0);
    for (int i = 0; i < nthreads; i++) wk[i].n = 0;
}

static void *work(void *arg)
{
    worker *me = arg;
    for (int g = 1; g <= 4 * K; g++) {
        int k4, lo, hi;
        while ((k4 = atomic_fetch_add(&next_k4, 1)) <= K)
            for (int k3 = 0; k3 <= K; k3++) {
                if (!range2(k3, k4, g, &lo, &hi)) continue;
                me->seen += (u64)(hi - lo + 1);
                for (int k2 = lo; k2 <= hi; k2++) {
                    int k1 = g - k2 - k3 - k4;
                    int w[5] = { 0, 5 * k1 + 1, 5 * k2 + 2, 5 * k3 + 3, 5 * k4 + 4 };
                    if (is_n(bit_of(w))) continue;
                    if (me->n == me->room) {
                        me->room = 2 * me->room + 1024;
                        me->p = realloc(me->p, me->room * sizeof *me->p);
                        if (!me->p) fail("not enough memory");
                    }
                    memcpy(me->p[me->n++], w, sizeof w);
                    int k = MAX(MAX(k1, k2), MAX(k3, k4));
                    u64 h = hash(w);
                    for (int i = 0; i < nbox; i++)
                        if (k <= box[i]) {
                            me->found[i]++;
                            me->sum[i] += h;
                        }
                }
            }
        meet(after_search);
        for (int i = 0; i < nthreads; i++) {
            size_t j;
            while ((j = atomic_fetch_add(&next_p[i], 32)) < wk[i].n)
                for (size_t e = MIN(j + 32, wk[i].n); j < e; j++) mark_from(wk[i].p[j]);
        }
        meet(after_marking);
    }
    return 0;
}

/* ---------- the P positions {5,a,b} ---------- */

/* the numbers w of the position {5,a,b}: the least x a + y b in each class */
static void least_sums(int a, int b, int *w)
{
    for (int r = 0; r < 5; r++) w[r] = 0;
    for (int x = 0; x < 5; x++)
        for (int y = 0; y < 5; y++) {
            int n = x * a + y * b, r = n % 5;
            if (r && (!w[r] || n < w[r])) w[r] = n;
        }
}

static u64 count[8][3];

/* A position with b = 3a/2 is of shape I and of shape III at once and would be listed under I. No
   P position with a > 5 in the boxes of the paper is of this kind. */
static void pairs(const char *name)
{
    static const char *shape[3] = { "I", "II", "III" };
    FILE *f = name ? fopen(name, "w") : 0;
    if (name && !f) fail("cannot write the file of pairs");
    for (int kind = 0; kind < 3; kind++)
        for (int a = 6; a <= 5 * K + 4; a++)
            for (int b = 6; b < 4 * a && b <= 5 * K + 4; b++) {
                int w[5], here;
                if (a % 5 == 0 || b % 5 == 0 || a % 5 == b % 5) continue;
                if ((kind == 1) == ((a + b) % 5 == 0)) continue;
                least_sums(a, b, w);
                if (w[a % 5] != a || w[b % 5] != b) continue;     /* a or b is redundant */
                if (w[2 * a % 5] != 2 * a) continue;              /* a is the number that is doubled */
                if ((a + b) % 5) here = 1;                        /* a, 2a, b, a + b */
                else here = w[2 * b % 5] == 2 * b ? 0 : 2;        /* a, 2a, b, 2b or a, 2a, 3a, b */
                if (here != kind || (kind == 0 && a > b)) continue;
                int k = MAX(MAX(w[1], w[2]), MAX(w[3], w[4])) / 5;
                if (k > K || is_n(bit_of(w))) continue;
                for (int i = 0; i < nbox; i++) count[i][kind] += k <= box[i];
                if (f) fprintf(f, "%s %d %d\n", shape[kind], a, b);
            }
    if (f && fclose(f)) fail("cannot write the file of pairs");
}

/* ---------- small boxes: every outcome from the definition, with sets of numbers ---------- */

static u64 check_by_definition(void)
{
    int top = 5 * K + 4;
    char *in = malloc((size_t)top + 1), *t = malloc((size_t)top + 1);
    u64 wrong = 0;
    if (!in || !t) fail("not enough memory");
    for (int k1 = 0; k1 <= K; k1++) for (int k2 = 0; k2 <= K; k2++)
        for (int k3 = 0; k3 <= K; k3++) for (int k4 = 0; k4 <= K; k4++) {
            int w[5] = { 0, 5 * k1 + 1, 5 * k2 + 2, 5 * k3 + 3, 5 * k4 + 4 };
            int lo, hi, good = k1 > 0;
            for (int n = 0; n <= top; n++) in[n] = n >= w[n % 5];
            /* is the set of sums closed under addition? */
            for (int r = 1; r < 5; r++)
                for (int n = 0; n + w[r] <= top; n++) if (in[n] && !in[n + w[r]]) good = 0;
            if (good != (range1(k2, k3, k4, K, &lo, &hi) && lo <= k1 && k1 <= hi)) wrong++;
            if (!good) continue;
            int wins = 0;
            for (int x = 2; x <= top; x++) {
                if (in[x]) continue;
                /* name x: the new sums are the old sums and x more than a new sum */
                int v[5] = { 0 };
                for (int n = 0; n <= top; n++) t[n] = in[n] || (n >= x && t[n - x]);
                for (int r = 1; r < 5; r++) for (v[r] = r; !t[v[r]]; ) v[r] += 5;
                if (!is_n(bit_of(v))) wins = 1;
            }
            if (wins != is_n(bit_of(w))) wrong++;
        }
    free(in);
    free(t);
    return wrong;
}

int main(int argc, char **argv)
{
    static const int rows[5] = { 80, 160, 320, 420, 640 };
    if (argc < 2 || (K = atoi(argv[1])) < 1 || K > 2000) {
        fprintf(stderr, "usage: table5 K [THREADS [PAIRS [LIST]]]\n");
        return 2;
    }
    if (argc > 2) nthreads = atoi(argv[2]);
    if (nthreads < 1 || nthreads > MAXTHREADS) fail("THREADS must be from 1 to 64");
    if (argc > 4 && !(list = fopen(argv[4], "w"))) fail("cannot write the list of P positions");
    D = K + 1;
    for (int i = 0; i < 5; i++) if (rows[i] < K) box[nbox++] = rows[i];
    box[nbox++] = K;

    time_t start = time(0);
    make_table();
    pthread_t id[MAXTHREADS];
    for (int i = 0; i < nthreads; i++)
        if (pthread_create(&id[i], 0, work, &wk[i])) fail("cannot start a thread");
    u64 seen = 0;
    for (int i = 0; i < nthreads; i++) {
        pthread_join(id[i], 0);
        seen += wk[i].seen;
    }
    if (seen != nbits) fail("the positions by genus are not the positions of the table");
    if (list && fclose(list)) fail("cannot write the list of P positions");
    pairs(argc > 3 ? argv[3] : 0);

    printf("%-6s %-15s %-15s %5s %5s %5s   %s\n", "K", "positions", "P positions", "I", "II", "III",
           "checksum");
    for (int i = 0; i < nbox; i++) {
        u64 p = 0, sum = 0;
        for (int j = 0; j < nthreads; j++) {
            p += wk[j].found[i];
            sum += wk[j].sum[i];
        }
        printf("%-6d %-15llu %-15llu %5llu %5llu %5llu   %016llx\n", box[i],
               (unsigned long long)positions_in_box(box[i]), (unsigned long long)p,
               (unsigned long long)count[i][0], (unsigned long long)count[i][1],
               (unsigned long long)count[i][2], (unsigned long long)sum);
    }
    printf("seconds: %ld\n", (long)(time(0) - start));
    if (K <= 30) {
        u64 wrong = check_by_definition();
        printf("checked against the definition: %llu outcomes wrong\n", (unsigned long long)wrong);
        if (wrong) return 1;
    }
    return 0;
}
