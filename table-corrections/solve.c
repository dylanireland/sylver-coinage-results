/* solve.c: every winning move of a finite position of Sylver coinage, from the rules alone.

   The rules. Two players take turns naming a positive whole number that is not a sum of numbers
   already named (a sum may repeat a number). The player who names 1 loses.

   Words. A gap of a position is a number that may still be named. A position is N if the player
   to move can win and P if not. So a position is N if some gap other than 1 leads to a P position,
   and P if no gap does. The program applies that sentence to the given position and to every
   position it needs on the way. It uses no theorem about the game and takes no result as known.

   How a position is stored. Let m be the least number on the command line. For r = 1, ..., m-1 let
   w[r] be the least sum of named numbers that leaves remainder r on division by m (these are the
   nonzero elements of the Apery set). Adding m to a sum gives a sum, so n is a sum of named numbers
   exactly when n >= w[n mod m]. The m-1 numbers w[r] therefore describe the position completely.
   Answers are kept in a table under all m-1 numbers, so two positions are never confused.

   Build:   cc -O2 -o solve solve.c
   Use:     ./solve 10 18 24 39                    the winning moves of {10,18,24,39}
            ./solve -r 10 18 24 39                 also the least winning reply to each losing move
            ./solve -s 700 8 34 36 62              for a position whose numbers have a common divisor
                                                   g > 1: the winning moves up to 700 that have no
                                                   divisor above 1 in common with g (647 and 669).
                                                   Time and memory grow quickly with the limit
   Limits:  the least number is at most 24, and every sum it needs is below 65000.
   Memory:  2m bytes for each table entry; the table is between 40 and 80 percent full. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MAXM = 24, NONE = 65535, TOP = 65000, IS_N = 1, IS_P = 2 };

typedef struct { uint16_t w[MAXM]; } Position;      /* w[0] is 0; w[m], w[m+1], ... are not used */

static int m;
static uint16_t *table;                             /* m numbers a slot: answer, w[1], ..., w[m-1] */
static uint64_t slots = 1 << 16, filled, p_count;

static int gcd(int a, int b) { return b ? gcd(b, a % b) : a; }

/* The position after n has been named. The remainders r, r+n, r+2n, ... (mod m) form a circle;
   going twice round each circle finds the least sums that use n any number of times. */
static Position name(Position p, int n) {
    int step = n % m, circles = gcd(m, step);
    for (int start = 0; start < circles; start++)
        for (int k = 0, r = start; k < 2 * m / circles; k++) {
            int next = r + step < m ? r + step : r + step - m;
            if (p.w[r] + n < p.w[next]) p.w[next] = p.w[r] + n;
            r = next;
        }
    return p;
}

static int is_gap(const Position *p, int n) { return n < p->w[n % m]; }

static int largest_gap(const Position *p) {
    int top = 0;
    for (int r = 1; r < m; r++) if (p->w[r] - m > top) top = p->w[r] - m;
    return top;
}

/* The slot of p, or the empty slot where p belongs. */
static uint16_t *find(const Position *p) {
    uint64_t part[MAXM / 4], h = 0;
    memcpy(part, p->w, sizeof part);
    for (int i = 0; i < MAXM / 4; i++) { h = (h ^ part[i]) * 0x9E3779B97F4A7C15u; h ^= h >> 32; }
    for (uint64_t i = h & (slots - 1);; i = (i + 1) & (slots - 1)) {
        uint16_t *slot = table + i * m;
        if (!slot[0] || !memcmp(slot + 1, p->w + 1, (m - 1) * sizeof *slot)) return slot;
    }
}

static void new_table(void) {
    table = calloc(slots * m, sizeof *table);
    if (!table) { fprintf(stderr, "solve: out of memory\n"); exit(2); }
}

static void store(const Position *p, int answer) {
    if (5 * filled >= 4 * slots) {                  /* double the table */
        uint16_t *old = table, *end = table + slots * m;
        slots *= 2;
        new_table();
        for (uint16_t *slot = old; slot < end; slot += m) if (slot[0]) {
            Position q = {{0}};
            memcpy(q.w + 1, slot + 1, (m - 1) * sizeof *slot);
            memcpy(find(&q), slot, m * sizeof *slot);
        }
        free(old);
    }
    uint16_t *slot = find(p);
    memcpy(slot, p->w, m * sizeof *slot);
    slot[0] = answer;
    filled++;
    p_count += answer == IS_P;
}

/* 1 if p is a P position. The gaps are tried from both ends only because that is quick. */
static int is_p(Position p) {
    int known = find(&p)[0], wins = 0;
    if (known) return known == IS_P;
    for (int low = 2, high = largest_gap(&p); low <= high && !wins; low++, high--) {
        if (is_gap(&p, low)) wins = is_p(name(p, low));
        if (!wins && high > low && is_gap(&p, high)) wins = is_p(name(p, high));
    }
    store(&p, wins ? IS_N : IS_P);
    return !wins;
}

static void bad(const char *why) { fprintf(stderr, "solve: %s\n", why); exit(2); }

int main(int argc, char **argv) {
    int first = 1, replies = 0, scan = 0, g = 0;
    clock_t begin = clock();
    if (argc > first && !strcmp(argv[first], "-r")) replies = 1, first++;
    else if (argc > first + 1 && !strcmp(argv[first], "-s")) scan = atoi(argv[first + 1]), first += 2;
    for (int i = first; i < argc; i++) {
        int n = atoi(argv[i]);
        if (n < 2 || n > TOP) bad("give numbers from 2 to 65000");
        if (!m || n < m) m = n;
        g = gcd(n, g);
    }
    if (!m) bad("use: ./solve [-r | -s LIMIT] numbers");
    if (m > MAXM) bad("the least number must be at most 24");
    if (scan ? g == 1 : g > 1) bad(scan ? "-s needs numbers with a common divisor above 1"
                                        : "infinitely many gaps: the numbers have a common divisor");
    new_table();

    Position start = {{0}};
    for (int r = 1; r < m; r++) start.w[r] = NONE;
    for (int i = first; i < argc; i++) if (is_gap(&start, atoi(argv[i]))) start = name(start, atoi(argv[i]));
    for (int r = 1; r < m; r++) if (r % g == 0 && start.w[r] + scan > TOP) bad("the sums get too large");

    printf("{");
    for (int i = first; i < argc; i++) printf("%s%s", argv[i], i + 1 < argc ? "," : "}");
    int found = 0, gaps = 0;
    if (scan) {
        printf(g == 2 ? ": odd winning moves up to %d:" : ": winning moves up to %d prime to %d:", scan, g);
        for (int n = 2; n <= scan; n++) if (gcd(n, g) == 1 && is_p(name(start, n))) { printf(" %d", n); fflush(stdout); found++; }
        printf(found ? "\n" : " none\n");
    } else {
        int top = largest_gap(&start);
        for (int n = 2; n <= top; n++) if (is_gap(&start, n)) {
            gaps++;
            if (is_p(name(start, n))) printf(found++ ? " %d" : " is N, winning moves: %d", n);
        }
        if (!found) printf(" is P: none of the %d gaps other than 1 wins", gaps);
        printf("\n");
        for (int n = 2; replies && n <= top; n++) if (is_gap(&start, n)) {
            Position p = name(start, n);
            if (is_p(p)) continue;
            int reply = 2;
            while (!is_gap(&p, reply) || !is_p(name(p, reply))) reply++;
            printf("  %d loses to %d\n", n, reply);
        }
    }
    fprintf(stderr, "%llu positions solved, %llu of them P; %.1f seconds; table of %.0f MB\n",
            (unsigned long long)filled, (unsigned long long)p_count, (double)(clock() - begin) / CLOCKS_PER_SEC,
            slots * m * sizeof *table / 1e6);
    return 0;
}
