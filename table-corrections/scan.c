/* scan.c: the winning moves of an even position of Sylver coinage, however large they are.

   The rules and the words gap, P and N are explained in solve.c. An even position is one whose
   numbers have greatest common divisor 2, such as {8,34,38}. It has few even gaps, but every odd
   number is a gap, and the least odd winning move can be in the thousands or the millions. solve.c
   keeps every position it meets, so it cannot go that far. This program takes the odd numbers
   t = 3, 5, 7, ... in order and keeps only what later steps can need. The two programs use
   different methods and share no code.

   How a position is stored. Let t be the least odd sum of named numbers. Then
       half = the numbers h such that 2h is a sum,
       odd  = the numbers j such that t + 2j is a sum,
   and half, t and odd together give the position. If 2F is the greatest even gap of the position
   on the command line, both sets contain every number above F, so F + 1 bits are enough. For each
   value of t the program finds the answer for every pair (half, odd): that is layer t.

   What later layers can need. Let E be the even part of a position (its even sums), 2f the greatest
   even gap of E and t the least odd sum. Suppose an odd n < t - 2f is named. Every odd sum s of the
   old position is at least t, so s - n is an even number above 2f, hence in E, and s is a sum of n
   and E. The new position is therefore just E with n, whatever the old one was. This has two uses.
     1. If E with n is P for some odd n < t - 2f, the position is N. For each E the program keeps
        the least such n.
     2. Otherwise every winning odd move is at least t - 2f. So the last F + 1 layers are enough, and
        older ones are forgotten.
   In particular, if n is the least odd winning move of E itself, every odd move above n + 2f loses
   to n. So the list of odd winning moves is complete when t has reached n + 2f.

   The even moves. An even move is settled when the even position it leads to is. An even position is
   N if it has an odd winning move or if an even move leads to a P position, and P if every move
   loses. That all its odd moves lose, infinitely many of them, is known in three cases:
     - The Quiet End Theorem (Winning Ways, chapter 18). If exactly one of i and f - i is in half for
       every i from 0 to f, then every odd move n with n in half loses. Then only the odd n <= f are
       left, and the program has tried those. G. L. Sicherman calls such positions short.
     - Repetition. For t > 3F a layer depends only on the F layers before it, and always in the same
       way. If F + 1 layers in a row are the same as some earlier F + 1 layers in a row, everything
       that follows repeats too, so an even part without an odd winning move so far never gets one.
       (This is the idea of the Pattern Theorem; see section 5 of Sicherman's report of 1991.)
     - {8,10,22} and {8,12,8k+2,8k+6} are P (Sicherman 1991; T. Blok 2021, section 2). They are used
       only as answers inside a larger computation, not for the position on the command line.
   The odd winning moves in the output do not depend on any of this.

   Build:   cc -O2 -o scan scan.c
   Use:     ./scan 1000000 8 34 38       takes t up to 1000000, or less if everything is settled
   Output:  the position with its winning moves in the notation of G. L. Sicherman's tables: P, or the
            winning moves in brackets, with the closing bracket left out if the list may not be
            complete. Then a winning reply to each losing even move (the least odd one if there is
            one), with a question mark for an even move that is not settled.
   Limits:  F at most 126, and t below 2^31. Needs a compiler with 128-bit integers (gcc, clang).
   Memory:  40 to 90 bytes for each pair (half, odd); the program prints how many there are. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef unsigned __int128 Set;            /* bit i: is i in the set? Every i > 127 is. */

/* Gives the numbers 0, 1, 2, ... to the different pairs (set, tag) in the order they come. */
typedef struct { Set *set; int *tag, *slot, count, size; } Index;

typedef struct {                          /* one for every even part E */
    Set half;
    int f;                                /* 2f is the greatest even gap, f = 0 if there is none */
    int first;                            /* the least odd n for which E with n is P, 0 if none yet */
    int reply;                            /* the least even n for which E with n is P, 0 if none yet */
    int begin, end;                       /* the numbers of its pairs (half, odd) */
    int checked, is_p;                    /* for settle() */
    int next[128];                        /* next[x] is the number of E with 2x named also */
} Even;

static Index evens, pairs;
static Even *even;
static int F, now;                        /* as above, and the t being worked on */
static size_t words;                      /* of 64 bits, for one layer */
static uint64_t *layers, *done;           /* the last F + 1 layers (1 for P); what is done of layer now */
static int repeating;                     /* has everything begun to repeat? */

static int has(Set s, int i) { return i > 127 || (s >> i & 1); }
static Set shift(Set s, int k) { return k > 127 ? 0 : s << k; }
static void fail(const char *why) { fprintf(stderr, "scan: %s\n", why); exit(2); }
static void *grow(void *p, size_t bytes) { p = realloc(p, bytes); if (!p) fail("out of memory"); return p; }
static void *zeros(size_t bytes) { return memset(grow(NULL, bytes), 0, bytes); }
static uint64_t *layer(int t) { return layers + t / 2 % (F + 1) * words; }

static int number_of(Index *x, Set s, int tag) {
    if (2 * x->count >= x->size) {        /* make room and enter everything again */
        int old = x->count;
        x->size = x->size ? 2 * x->size : 1024;
        x->set = grow(x->set, x->size / 2 * sizeof *x->set);
        x->tag = grow(x->tag, x->size / 2 * sizeof *x->tag);
        x->slot = memset(grow(x->slot, x->size * sizeof *x->slot), 0, x->size * sizeof *x->slot);
        x->count = 0;
        for (int k = 0; k < old; k++) number_of(x, x->set[k], x->tag[k]);
    }
    uint64_t h = ((uint64_t)s ^ (uint64_t)(s >> 64) * 0xD6E8FEB86659FD93u ^ (uint64_t)tag << 40) * 0x9E3779B97F4A7C15u;
    for (int i = (h ^ h >> 32) & (x->size - 1);; i = (i + 1) & (x->size - 1)) {
        int k = x->slot[i] - 1;
        if (k < 0) {
            x->set[x->count] = s;
            x->tag[x->count] = tag;
            x->slot[i] = x->count + 1;
            return x->count++;
        }
        if (x->set[k] == s && x->tag[k] == tag) return k;
    }
}

/* All sums of members of s and any number of x. */
static Set with(Set s, int x) { for (int y = x; y < 128; y *= 2) s |= shift(s, y); return s; }

static int is_p(int e, int t, Set odd);

/* The same question when some even sums are still missing: for t <= F two odd sums can add up to a new
   even sum. Puts in what follows until nothing is new. */
static int is_p_after_closing(int e, int t, Set odd) {
    if (t <= F) {
        Set h = even[e].half, h0, odd0;
        do {
            h0 = h; odd0 = odd;
            for (int i = 0; t + i <= F; i++) if (has(odd, i)) h |= shift(odd, t + i);   /* (t+2i) + (t+2j) */
            if (h == even[e].half) break;                                               /* nothing is new */
            for (int i = 1; i <= F; i++) if (has(h, i)) h |= shift(h, i), odd |= shift(odd, i);
        } while (h != h0 || odd != odd0);
        e = number_of(&evens, h, 0);
    }
    return is_p(e, t, odd);
}

/* Is the position given by even part e, least odd sum t and the set odd a P position? */
static int is_p(int e, int t, Set odd) {
    int f = even[e].f, wins = 0;
    if (even[e].first && even[e].first < t - 2 * f) return 0;                        /* use 1 above */
    int k = number_of(&pairs, odd, e);
    if (t < now || done[k / 64] >> k % 64 & 1) return layer(t)[k / 64] >> k % 64 & 1;
    for (int d = 1; d <= f && t - 2 * d > 1 && !wins; d++)                           /* name t - 2d */
        wins = is_p_after_closing(e, t - 2 * d, even[e].half | shift(odd, d));
    for (int j = 1; j <= f && !wins; j++) if (!has(odd, j))                          /* name t + 2j */
        wins = is_p_after_closing(e, t, odd | shift(even[e].half, j));
    for (int x = 1; x <= f && !wins; x++) if (!has(even[e].half, x))                 /* name 2x */
        wins = is_p(even[e].next[x], t, with(odd, x));
    done[k / 64] |= (uint64_t)1 << k % 64;
    if (!wins) layer(t)[k / 64] |= (uint64_t)1 << k % 64;
    return !wins;
}

/* Are layers t - 2F, ..., t the same as the F + 1 layers that ended at an earlier t? Between the two no
   even part may have got its first odd winning move, and at the earlier t all of those that had one
   must be past use 1, so that their positions are N from then on. */
static int repeats(int t) {
    static uint64_t *saved;
    static int saved_t, saved_firsts;
    int firsts = 0, waiting = 0;
    if (t <= 3 * F) return 0;
    for (int e = 0; e < evens.count; e++) if (even[e].first) {
        firsts++;
        if (even[e].first >= t - 2 * even[e].f) waiting = 1;
    }
    if (saved_t && firsts == saved_firsts) {
        int same = 0;
        while (same <= F && !memcmp(layer(t - 2 * same), saved + same * words, words * sizeof *saved)) same++;
        if (same > F) return 1;
    }
    if (!waiting && (firsts != saved_firsts || t / 2 >= saved_t)) {
        if (!saved) saved = zeros((F + 1) * words * sizeof *saved);
        for (int d = 0; d <= F; d++) memcpy(saved + d * words, layer(t - 2 * d), words * sizeof *saved);
        saved_t = t;
        saved_firsts = firsts;
    }
    return 0;
}

/* Is E known to be P from the literature? {8,10,22}, or {8,12,8k+2,8k+6} for some k. */
static int known_p(Set half) {
    if (half == with(with(with(1, 4), 5), 11)) return 1;
    for (int k = 1; 4 * k + 3 < 128; k++)
        if (half == with(with(with(with(1, 4), 6), 4 * k + 1), 4 * k + 3)) return 1;
    return 0;
}

/* What is known about even part e by itself, now that layer now is done: 1 for P, -1 for N, 0 if open. */
static int settle(int e) {
    Even *E = &even[e];
    if (E->first || E->reply) return -1;
    if (E->checked == now) return E->is_p;
    int open = 0, is_short = now >= E->f;
    for (int x = 1; x <= E->f && !E->reply; x++) if (!has(E->half, x)) {
        int s = settle(E->next[x]);
        if (s > 0) E->reply = 2 * x;
        if (s == 0) open = 1;
    }
    for (int i = 0; i <= E->f; i++) if (has(E->half, i) == has(E->half, E->f - i)) is_short = 0;
    E->checked = now;
    E->is_p = !E->reply && !open && (is_short || repeating || (e && known_p(E->half)));
    return E->reply ? -1 : E->is_p;
}

int main(int argc, char **argv) {
    clock_t begin = clock();
    long limit = argc > 1 ? atol(argv[1]) : 0;
    if (limit < 3 || limit > 2147483000 || argc < 3) fail("use: ./scan LIMIT even numbers");
    static char sum[4096] = {1};          /* sum[h]: is 2h a sum of named numbers? */
    for (int i = 2; i < argc; i++) {
        int n = atoi(argv[i]);
        if (n < 2 || n % 2) fail("the numbers must be even");
        for (int h = n / 2; h < 4096; h++) if (sum[h - n / 2]) sum[h] = 1;
    }
    for (int h = 1; h < 4096; h++) if (!sum[h]) F = h;
    if (F > 126) fail("the greatest common divisor must be 2 and the greatest even gap at most 252");

    /* The position itself is even part 0. Then list every even part and every pair that can follow. */
    Set start = 0;
    for (int h = 0; h < 128; h++) if (sum[h]) start |= (Set)1 << h;
    number_of(&evens, start, 0);
    for (int e = 0; e < evens.count; e++) {
        if (!(e & (e - 1))) even = grow(even, (e ? 2 * e : 1) * sizeof *even);
        Even *E = memset(&even[e], 0, sizeof *even);
        E->half = evens.set[e];
        for (int x = 1; x < 128; x++) if (!has(E->half, x)) { E->f = x; E->next[x] = number_of(&evens, with(E->half, x), 0); }
        E->begin = number_of(&pairs, E->half, e);
        for (int k = E->begin; k < pairs.count; k++)
            for (int j = 1; j <= E->f; j++)
                if (!has(pairs.set[k], j)) number_of(&pairs, pairs.set[k] | shift(E->half, j), e);
        E->end = pairs.count;
    }
    words = pairs.count / 64 + 1;
    layers = zeros((F + 1) * words * sizeof *layers);
    done = zeros(words * sizeof *done);

    int odd_done = 0, open = 1, found = 0, *win = NULL;
    for (int t = 3; t <= limit && open; t += 2) {
        now = t;
        memset(layer(t), 0, words * sizeof *layers);
        memset(done, 0, words * sizeof *done);
        for (int e = 0; e < evens.count; e++) {
            if (even[e].first && even[e].first < t - 2 * even[e].f) continue;        /* use 1: all N */
            for (int k = even[e].begin; k < even[e].end; k++) is_p_after_closing(e, t, pairs.set[k]);
            if (!even[e].first && is_p_after_closing(e, t, even[e].half)) even[e].first = t;
        }
        if (even[0].first && !odd_done) {
            if (is_p_after_closing(0, t, start)) {
                win = grow(win, (found + 1) * sizeof *win);
                win[found++] = t;
            }
            odd_done = t >= even[0].first + 2 * F;
        }
        if (repeats(t)) repeating = 1;
        if (repeating || t % 128 == 127 || !(t & (t + 1))) {                         /* time to look */
            open = settle(0) <= 0 && !odd_done && !repeating;
            for (int x = 1; x <= F; x++) if (!has(start, x) && !settle(even[0].next[x])) open = 1;
            if (repeating) break;                                                    /* nothing new will come */
        }
    }

    printf("{");
    for (int i = 2; i < argc; i++) printf("%s%s", argv[i], i + 1 < argc ? "," : "} ");
    if (settle(0) > 0) printf("P");
    else {
        int listed = 0;
        for (int x = 1, i = 0; x <= F || i < found;) {                               /* in increasing order */
            if (i < found && (x > F || win[i] < 2 * x)) printf("%c%d", listed++ ? ',' : '[', win[i++]);
            else if (!has(start, x) && settle(even[0].next[x]) > 0) printf("%c%d", listed++ ? ',' : '[', 2 * x++);
            else x++;
        }
        printf(open ? listed ? "," : "[" : "]");
    }
    printf("\n  replies to even moves:");
    for (int x = 1; x <= F; x++) if (!has(start, x)) {
        Even *E = &even[even[0].next[x]];
        int s = settle(even[0].next[x]);
        if (s < 0) printf(" %d:%d", 2 * x, E->first ? E->first : E->reply);
        if (s == 0) printf(" %d:?", 2 * x);
    }
    printf("\n");
    fprintf(stderr, "t up to %d%s; %d even parts, %d pairs (half, odd); %.1f seconds; %.1f MB\n", now,
            repeating ? ", where everything repeats" : "", evens.count, pairs.count, (double)(clock() - begin) / CLOCKS_PER_SEC,
            ((2 * F + 3) * 8.0 * words + pairs.size * 14.0 + evens.count * (double)sizeof *even) / 1e6);
    return 0;
}
