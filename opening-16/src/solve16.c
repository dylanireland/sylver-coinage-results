/* solve16.c: decide positions of Sylver coinage that contain the number 16.
 *
 *   cc -O2 -pthread -o solve16 solve16.c        (on x86-64, add -march=native: 1.6 times as fast)
 *
 *   solve16 scan G...    all numbers even, greatest common divisor 2: is the position P or N, and why
 *   solve16 finite G...  greatest common divisor 1: P, or N with every winning move
 *
 * Options:
 *   --threads n   number of threads (default 1)
 *   --U u         scan: stop after the odd number u if the position is still undecided (default 2049)
 *   --json FILE   scan: write the proof file (evidence/README.md explains its fields)
 *   --odd FILE    scan: write a winning reply to each odd move that needs one, for every P position
 *                 of the proof
 *   --audit n     work out about one position in n a second time from the rules of the game alone,
 *                 and stop with an error if the two answers differ
 *
 * Standard output depends only on the position and on u. Times, memory and the number of audits go
 * to standard error. Exit code: 0 decided, 3 undecided up to u, 2 error.
 *
 * What is stored. Let M be the set of numbers that may no longer be named, together with 0. If t is
 * the least odd number in M, then M = 2H u (t + 2J) with H = {x : 2x in M} and J = {j : t + 2j in M}.
 * H (the half) is closed under addition, J contains H, and H + J lies in J, and t + J + J lies in H.
 * Naming a number v changes M to M + {0, v, 2v, ...}:
 *   v = 2g:  H becomes H + {0, g, 2g, ...} and J becomes J + {0, g, 2g, ...};
 *   v odd:   with A = H + {0, v, 2v, ...} and B = J + {0, v, 2v, ...}, the even numbers become
 *            2(A u ((t + v)/2 + B)) and the odd ones (t + 2B) u (v + 2A).
 *
 * Order of work. The positions with least odd number t form layer t. Layers are done in the order
 * t = 3, 5, 7, ...; within a layer, a half comes after every half that contains it; within a half,
 * J comes after every J' that contains it. So every move leads to a position done before. Only the
 * P positions are kept, in exact sets (nothing is decided by a hash value alone).
 *
 * Two facts are used besides the rules; method.md proves them. If H is symmetric, naming an odd v
 * in H from 2H gives an N position (Lemma 4, a case of the Quiet End Theorem). And if v is far
 * enough below t, naming v leads to <2H, v>, whatever t and J are (Lemma 3). Four P positions of the
 * literature are taken as known: {8,10,22}, {8,10,12,14}, {8,12,18,22}, {8,12,26,30};
 * long_positions.py proves them. */
#include <pthread.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/time.h>
#if defined(__BMI2__) || defined(__AVX2__)
#include <immintrin.h>
#endif

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef unsigned long long ull;

__attribute__((noreturn, format(printf, 1, 2))) static void die(const char *fmt, ...) {
  va_list a;
  va_start(a, fmt);
  fprintf(stderr, "solve16: ");
  vfprintf(stderr, fmt, a);
  fprintf(stderr, "\n");
  va_end(a);
  exit(2);
}
static void *zeroed(size_t n) {
  void *p = calloc(n ? n : 1, 1);
  if (!p) die("out of memory");
  return p;
}
static void *resized(void *p, size_t n) {
  p = realloc(p, n);
  if (!p) die("out of memory");
  return p;
}
static double now(void) {
  struct timeval t;
  gettimeofday(&t, 0);
  return t.tv_sec + t.tv_usec / 1e6;
}
static int larger(int a, int b) { return a > b ? a : b; }
static int smaller(int a, int b) { return a < b ? a : b; }

/* ---------------------------------------------------------------- sets of numbers modulo 8

   Every half here contains 8, so a half or an odd part X satisfies X + 8 in X and is stored in 8
   bytes: byte q is k if the least element of X congruent to q mod 8 is q + 8k. No byte exceeds 31.
   X + s is a rotation of the bytes plus a constant, a union is a bytewise minimum, and
   X + {0, g, 2g, ...} is the union of X, X + g, ..., X + 7g. */

static u64 carry[1024]; /* carry[s]: what X -> X + s adds to the bytes; 64 stands for 64 or more */

static void init_sets(void) {
  for (int s = 0; s < 1024; s++)
    for (int q = 0; q < 8; q++) {
      int from = (q - s) & 7;
      carry[s] |= (u64)smaller((from + s - q) / 8, 64) << 8 * q;
    }
}
static inline u64 up_by(u64 x, int s) {
  int r = 8 * (s & 7);
  return (x << r | x >> ((64 - r) & 63)) + carry[s];
}
static inline u64 join(u64 a, u64 b) { /* the union; the bytes are below 128 */
  const u64 high = 0x8080808080808080ull;
  u64 ge = ((a | high) - b) & high, m = ge | (ge - (ge >> 7));
  return a ^ ((a ^ b) & m);
}
static inline u64 with_multiples(u64 x, int g) { /* x + {0, g, 2g, ...} */
  if (g >= 256) return x;                        /* beyond every gap */
  x = join(x, up_by(x, g));
  x = join(x, up_by(x, 2 * g));
  return join(x, up_by(x, 4 * g));
}
static inline int level(u64 x, int q) { return (int)(x >> 8 * q) & 255; }
static inline int has(u64 x, int n) { return n >> 3 >= level(x, n & 7); }
static int largest_gap(u64 x) {
  int f = -1;
  for (int q = 1; q < 8; q++) f = larger(f, q + 8 * (level(x, q) - 1));
  return f;
}
static int gap_count(u64 x) {
  int n = 0;
  for (int q = 1; q < 8; q++) n += level(x, q);
  return n;
}
static int is_closed(u64 x) { /* closed under addition */
  for (int a = 1; a < 8; a++)
    for (int b = a; b < 8; b++) {
      int c = (a + b) & 7;
      if (c && level(x, a) + level(x, b) + (a + b >= 8) < level(x, c)) return 0;
    }
  return 1;
}
static u64 from_members(const char *in, int step, int n) { /* {i : in[step * i]}, i < n */
  u64 x = 0;
  for (int q = 0; q < 8; q++) {
    int i = q;
    while (i < n && !in[step * i]) i += 8;
    if (i >= n || i / 8 > 250) die("the position is too large for this program");
    x |= (u64)(i / 8) << 8 * q;
  }
  return x;
}
static char *generated(const int *g, int ng, int lim) { /* the sums of the g's, up to lim - 1 */
  char *in = zeroed((size_t)lim);
  in[0] = 1;
  for (int i = 0; i < ng; i++)
    for (int n = g[i]; n < lim; n++) in[n] |= in[n - g[i]];
  return in;
}
static const char *generators(u64 x, int times, char *s) { /* least set of generators, as text */
  int c[8] = {8}, g[8], ng = 0;
  char *p = s;
  for (int q = 1; q < 8; q++) {
    int v = q + 8 * level(x, q), i = q;
    for (; i > 0 && c[i - 1] > v; i--) c[i] = c[i - 1];
    c[i] = v;
  }
  for (int i = 0; i < 8; i++) {
    char *in = generated(g, ng, c[i] + 1);
    if (!in[c[i]]) g[ng++] = c[i];
    free(in);
  }
  for (int i = 0; i < ng; i++) p += sprintf(p, "%c%d", i ? ',' : '[', g[i] * times);
  sprintf(p, "]");
  return s;
}

/* ---------------------------------------------------------------- the halves

   half[0 .. halves-1] are all closed sets that contain the half of the given position, those with
   fewer gaps first. */

typedef struct { /* an exact set of odd parts, see "sets of P positions" */
  u8 *p;
  u32 lines, extra;
  int wide;
} Table;

typedef struct Half Half;
struct Half {
  u64 w;
  int F, gaps, symmetric; /* largest gap, number of gaps, 2 * gaps == F + 1 */
  int *gap;               /* the gaps in increasing order */
  Half **with;            /* with[g] for a gap g: the half generated by this one and g */
  int nover, nunder;      /* the halves with one gap less that contain this one; the reverse */
  Half *over[7], **under;
  int order[7];           /* the classes 1..7, those with few choices first */
  int bits, fields, shift[7];
  u32 ones;
  u64 mask, field[7]; /* how to pack an odd part into `bits` bits */
  Table *ring;        /* the P positions of the last `nring` layers */
  int nring;
  u8 *pure;   /* pure[L]: is <2H, 3 + 2L> a P position */
  u16 *reply; /* with --odd: reply[L] is a winning move from <2H, 3 + 2L> */
  int oddwin; /* least odd v found with <2H, v> P, or 0 */
  int frozen; /* from this layer on every position of the half is N */
  int next, active, cited;
  char status; /* of the position 2H: 'P', 'N' or '?' */
};
static Half *half;
static int halves;

typedef struct {
  u64 w;
  int id;
} Slot;
static Slot *slot;
static u32 slots;

static inline u32 slot_of(u64 w) {
  u32 i = (u32)(w * 0x9E3779B97F4A7C15ull >> 32) & (slots - 1);
  while (slot[i].id >= 0 && slot[i].w != w) i = (i + 1) & (slots - 1);
  return i;
}
static inline Half *find_half(u64 w) {
  int id = slot[slot_of(w)].id;
  if (id < 0) die("internal: a half is missing");
  return half + id;
}
static void index_halves(const u64 *w, int n, u32 size) {
  free(slot);
  slots = size;
  slot = zeroed(size * sizeof *slot);
  for (u32 i = 0; i < size; i++) slot[i].id = -1;
  for (int i = 0; i < n; i++) slot[slot_of(w[i])] = (Slot){w[i], i};
}
static int fewer_gaps(const void *a, const void *b) {
  u64 x = *(const u64 *)a, y = *(const u64 *)b;
  int d = gap_count(x) - gap_count(y);
  return d ? d : (x > y) - (x < y);
}
static inline Half *half_with(Half *h, int v) { return has(h->w, v) ? h : h->with[v]; }

static void build_halves(u64 H0, int batch, int layers, int replies) {
  int n = 1, cap = 1024, bits = 0;
  for (int q = 1; q < 8; q++)
    for (int k = level(H0, q); k; k >>= 1) bits++;
  if (largest_gap(H0) > 247 || bits > 31) die("the position is too large for this program");
  u64 *all = resized(0, (size_t)cap * sizeof *all);
  all[0] = H0;
  index_halves(all, 1, 4096);
  for (int i = 0; i < n; i++)
    for (int q = 1; q < 8; q++) {
      if (!level(all[i], q)) continue;
      u64 x = all[i] - (1ull << 8 * q); /* one more element, the largest gap of the class q */
      if (!is_closed(x)) continue;
      u32 j = slot_of(x);
      if (slot[j].id >= 0) continue;
      if (n == cap) all = resized(all, (size_t)(cap *= 2) * sizeof *all);
      slot[j] = (Slot){x, n};
      all[n++] = x;
      if (4 * (u32)n > slots) index_halves(all, n, 2 * slots);
    }
  qsort(all, (size_t)n, sizeof *all, fewer_gaps);
  index_halves(all, n, slots);
  halves = n;
  half = zeroed((size_t)n * sizeof *half);
  for (int i = 0; i < n; i++) {
    Half *h = half + i;
    u64 w = h->w = all[i];
    h->F = largest_gap(w);
    h->gaps = gap_count(w);
    h->symmetric = 2 * h->gaps == h->F + 1;
    for (int q = 1; q < 8; q++) {
      int c = level(w, q), b = 0, j = q - 1;
      while (c >> b) b++;
      if (b) {
        h->mask |= ((1ull << b) - 1) << 8 * q;
        h->shift[h->fields] = 8 * q - h->bits;
        h->field[h->fields++] = ((1ull << b) - 1) << h->bits;
        h->bits += b;
      }
      for (; j > 0 && level(w, h->order[j - 1]) > c; j--) h->order[j] = h->order[j - 1];
      h->order[j] = q;
    }
    h->ones = (1u << h->bits) - 1;
    h->gap = zeroed((size_t)h->gaps * sizeof *h->gap);
    h->with = zeroed((size_t)(h->F + 2) * sizeof *h->with);
    for (int g = 1, k = 0; g <= h->F; g++)
      if (!has(w, g)) {
        h->gap[k++] = g;
        h->with[g] = find_half(with_multiples(w, g));
      }
    h->nring = h->F + 3 + batch;
    h->ring = zeroed((size_t)h->nring * sizeof *h->ring);
    h->pure = zeroed((size_t)layers + 1);
    if (replies) h->reply = zeroed(((size_t)layers + 1) * sizeof *h->reply);
    h->frozen = 1 << 30;
    h->active = 1;
    h->status = '?';
    for (int q = 1; q < 8; q++)
      if (level(w, q) && is_closed(w - (1ull << 8 * q))) {
        h->over[h->nover] = find_half(w - (1ull << 8 * q));
        h->over[h->nover++]->nunder++;
      }
  }
  for (int i = 0; i < n; i++) {
    half[i].under = zeroed((size_t)half[i].nunder * sizeof *half[i].under);
    half[i].nunder = 0;
  }
  for (int i = 0; i < n; i++)
    for (int k = 0; k < half[i].nover; k++) {
      Half *o = half[i].over[k];
      o->under[o->nunder++] = half + i;
    }
  free(all);
}

/* ---------------------------------------------------------------- sets of P positions

   For a given half and layer a P position is its odd part J. J is packed into at most 31 bits and
   mixed by a bijection, which gives a number h. The set is an array of 64-byte lines; h goes to
   line h * lines / 2^bits. A narrow line holds the low 16 bits of up to 31 numbers (the numbers of
   one line differ by less than 2^16) and a count; a wide line holds up to 15 whole numbers and a
   count. The count says how many more numbers belong to the line; those are kept in a sorted list
   after the lines. So a lookup is exact. */

static _Atomic long long table_bytes;

static size_t table_size(const Table *T) {
  return ((size_t)T->lines * 64 + (size_t)T->extra * 4 + 63) / 64 * 64;
}
static void drop(Table *T) {
  if (T->p) {
    table_bytes -= (long long)table_size(T);
    free(T->p);
  }
  *T = (Table){0};
}
static inline u32 mix(const Half *h, u32 x) { /* a bijection of the numbers below 2^bits */
  x = x * 0x9E3779B1u & h->ones;
  x ^= x >> ((h->bits + 1) / 2 + !h->bits);
  return x * 0xC2B2AE35u & h->ones;
}
static inline u32 pack(const Half *h, u64 J) {
#ifdef __BMI2__
  return (u32)_pext_u64(J, h->mask);
#else
  u64 x = 0;
  for (int i = 0; i < h->fields; i++) x |= J >> h->shift[i] & h->field[i];
  return (u32)x;
#endif
}
static inline u32 number(const Half *h, u64 J) { return mix(h, pack(h, J)); }

static int in_extra(const Table *T, u32 h) {
  const u32 *e = (const u32 *)(T->p + (size_t)T->lines * 64);
  u32 lo = 0, hi = T->extra;
  while (lo < hi) {
    u32 mid = (lo + hi) / 2;
    if (e[mid] < h) lo = mid + 1;
    else hi = mid;
  }
  return lo < T->extra && e[lo] == h;
}
static inline const u8 *line_of(const Table *T, const Half *h, u32 x) {
  return T->p + (size_t)((u64)x * T->lines >> h->bits) * 64;
}
/* Is x in this line or, if the line is overfull, in the sorted list? */
__attribute__((always_inline)) static inline int in_line(const Table *T, const u8 *line, int wide, u32 x) {
  if (wide) {
    const u32 *a = (const u32 *)line;
    u32 any = 0;
    for (int i = 0; i < 15; i++) any |= a[i] == x;
    return any || (a[15] && in_extra(T, x));
  }
  const u16 *a = (const u16 *)line;
#ifdef __AVX2__
  const __m256i low = _mm256_set1_epi16((short)x), *v = (const __m256i *)line;
  const u32 m0 = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(v[0], low));
  const u32 m1 = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(v[1], low)) & 0x3FFFFFFFu;
  const u32 any = m0 | m1;
#else
  u16 any = 0;
  for (int i = 0; i < 31; i++) any |= a[i] == (u16)x;
#endif
  return any || (a[31] && in_extra(T, x));
}
static inline int contains(const Table *T, const Half *h, u32 x) {
  return T->lines && in_line(T, line_of(T, h, x), T->wide, x);
}
static int by_value(const void *a, const void *b) {
  u32 x = *(const u32 *)a, y = *(const u32 *)b;
  return (x > y) - (x < y);
}
static void fill(Table *T, const Half *h, const u32 *x, u32 n, u32 **count, u32 *room) {
  *T = (Table){0};
  if (!n) return;
  u32 need = h->bits >= 16 ? (u32)((1ull << h->bits) / 65000) + 1 : 1;
  u32 narrow = n / 23 + 1 > need ? n / 23 + 1 : need, wide = n <= 15 ? 1 : n / 11 + 1;
  T->wide = narrow > wide;
  T->lines = T->wide ? wide : narrow;
  const u32 cap = T->wide ? 15 : 31;
  if (*room < T->lines) *count = resized(*count, (*room = T->lines) * sizeof **count);
  u32 *c = *count;
  memset(c, 0, T->lines * sizeof *c);
  for (u32 i = 0; i < n; i++) T->extra += c[(u64)x[i] * T->lines >> h->bits]++ >= cap;
  size_t size = table_size(T);
  void *p;
  if (posix_memalign(&p, 64, size)) die("out of memory");
  T->p = p;
  table_bytes += (long long)size;
  for (u32 i = 0; i < T->lines; i++) {
    u32 more = c[i] > cap ? c[i] - cap : 0;
    if (T->wide) {
      u32 *a = (u32 *)(T->p + (size_t)i * 64);
      for (int j = 0; j < 15; j++) a[j] = 0xFFFFFFFFu;
      a[15] = more;
    } else {
      /* an empty place holds the first number of the next line, whose low 16 bits no number of
         this line can have */
      u16 *a = (u16 *)(T->p + (size_t)i * 64);
      u64 next = (((u64)(i + 1) << h->bits) + T->lines - 1) / T->lines;
      for (int j = 0; j < 31; j++) a[j] = (u16)next;
      a[31] = (u16)(more < 65535 ? more : 65535);
    }
    c[i] = 0;
  }
  u32 *extra = (u32 *)(T->p + (size_t)T->lines * 64), e = 0;
  for (u32 i = 0; i < n; i++) {
    u32 line = (u32)((u64)x[i] * T->lines >> h->bits), k = c[line]++;
    if (k >= cap) extra[e++] = x[i];
    else if (T->wide) ((u32 *)(T->p + (size_t)line * 64))[k] = x[i];
    else ((u16 *)(T->p + (size_t)line * 64))[k] = (u16)x[i];
  }
  qsort(extra, e, sizeof *extra, by_value);
}
static inline Table *table_at(Half *h, int L) { return h->ring + L % h->nring; }

/* ---------------------------------------------------------------- one move against many positions

   The odd parts J of a half and layer are listed in blocks. A Pass is one move v; it removes from
   the block the positions that v turns into a P position. */

enum { BLOCK = 16384, CHUNK = 16, SAMPLE = 256, MAXGAP = 248 };

typedef struct {
  Half *to;         /* the half A after the move; for GENERAL the smallest it can be */
  const Table *tab; /* the P positions it may reach */
  int kind, v, d, s;
  double score;
} Pass;
enum { BELOW, EVEN4, EVEN2, EVEN1, BELOW_NEW, GENERAL };
/* v = 2g is EVEN1, EVEN2 or EVEN4 when g is 1, 2 or 4 times an odd number. For odd v below t,
   d = (t - v)/2 and s = (t + v)/2: the odd part becomes A u (d + B). BELOW: v is in the half;
   BELOW_NEW: it is not, and s exceeds every gap, so the half becomes A; GENERAL: the half becomes
   A u (s + B), which depends on J. There s is stored as -s if v is in the half, since then B = J. */
static const double cost[] = {1.0, 1.1, 1.3, 1.5, 1.8, 6.0};

typedef union {
  u64 w[CHUNK];
  u8 b[8 * CHUNK];
} Chunk;

static inline void chunk_join(Chunk *x, const Chunk *y) {
  for (int j = 0; j < 8 * CHUNK; j++) x->b[j] = y->b[j] < x->b[j] ? y->b[j] : x->b[j];
}
static inline void chunk_multiples(Chunk *x, int g, int rounds) {
  for (; rounds--; g *= 2) {
    Chunk y;
    int r = 8 * (g & 7);
    u64 c = carry[g];
    for (int j = 0; j < CHUNK; j++) y.w[j] = (x->w[j] << r | x->w[j] >> ((64 - r) & 63)) + c;
    chunk_join(x, &y);
  }
}
static inline void chunk_numbers(const Half *h, const Chunk *x, u32 *out) {
#ifdef __BMI2__
  for (int j = 0; j < CHUNK; j++) out[j] = (u32)_pext_u64(x->w[j], h->mask);
#else
  u64 y[CHUNK] = {0};
  for (int i = 0; i < h->fields; i++) {
    int r = h->shift[i];
    u64 m = h->field[i];
    for (int j = 0; j < CHUNK; j++) y[j] |= x->w[j] >> r & m;
  }
  for (int j = 0; j < CHUNK; j++) out[j] = (u32)y[j];
#endif
  for (int j = 0; j < CHUNK; j++) out[j] = mix(h, out[j]);
}

/* With hits = 0: move the positions that v does not win to the front of st and return how many
   there are. Otherwise leave st alone and set bit i of hits when v wins st[i]. st must have room
   for CHUNK more entries. */
static int run_pass(const Pass *p, u64 *st, int n, u64 *hits) {
  static const int rounds[] = {0, 1, 2, 3, 3};
  const u64 A = p->to->w;
  const int L = (p->v - 3) / 2;
  int out = 0;
  for (int i = 0; i < n; i += CHUNK) {
    int m = smaller(CHUNK, n - i);
    u8 win[CHUNK];
    if (p->kind == GENERAL) {
      for (int j = 0; j < m; j++) {
        u64 B = p->s < 0 ? st[i + j] : with_multiples(st[i + j], p->v);
        u64 Hn = join(A, up_by(B, abs(p->s))), Jn = join(A, up_by(B, p->d));
        Half *a = Hn == A ? p->to : find_half(Hn);
        win[j] = Jn == Hn ? a->pure[L] : (u8)contains(table_at(a, L), a, number(a, Jn));
      }
    } else {
      Chunk x, y;
      u32 h[CHUNK];
      memcpy(x.w, st + i, sizeof x.w);
      chunk_multiples(&x, p->kind == BELOW || p->kind == BELOW_NEW ? p->v : p->v / 2, rounds[p->kind]);
      if (p->kind == BELOW || p->kind == BELOW_NEW) {
        int r = 8 * (p->d & 7);
        u64 c = carry[p->d];
        for (int j = 0; j < CHUNK; j++) y.w[j] = A;
        for (int j = 0; j < CHUNK; j++) x.w[j] = (x.w[j] << r | x.w[j] >> ((64 - r) & 63)) + c;
        chunk_join(&x, &y);
      }
      chunk_numbers(p->to, &x, h);
      const u8 *line[CHUNK];
      for (int j = 0; j < CHUNK; j++) __builtin_prefetch(line[j] = line_of(p->tab, p->to, h[j]));
      if (p->tab->wide)
        for (int j = 0; j < m; j++) win[j] = (u8)in_line(p->tab, line[j], 1, h[j]);
      else
        for (int j = 0; j < m; j++) win[j] = (u8)in_line(p->tab, line[j], 0, h[j]);
    }
    if (hits)
      for (int j = 0; j < m; j++) hits[(i + j) >> 6] |= (u64)win[j] << ((i + j) & 63);
    else
      for (int j = 0; j < m; j++) {
        st[out] = st[i + j];
        out += !win[j];
      }
  }
  return out;
}

/* ---------------------------------------------------------------- one layer of one half */

typedef struct { /* the P positions of the layer under way: open addressing, 0 = empty */
  u32 *a, n, size, room;
} Found;

static inline int found_has(const Found *f, u32 x) {
  u32 m = f->size - 1, i = x * 0x9E3779B1u >> 7 & m;
  while (f->a[i]) {
    if (f->a[i] == x + 1) return 1;
    i = (i + 1) & m;
  }
  return 0;
}
static void found_put(Found *f, u32 x) {
  u32 m = f->size - 1, i = x * 0x9E3779B1u >> 7 & m;
  while (f->a[i]) i = (i + 1) & m;
  f->a[i] = x + 1;
}
static void found_clear(Found *f) {
  if (!f->a) f->a = zeroed((f->room = 1024) * sizeof *f->a);
  else memset(f->a, 0, f->size * sizeof *f->a);
  f->size = 1024;
  f->n = 0;
}

typedef struct {
  int d, v, stays; /* v = t + 2d; stays: the half does not change, whatever J is */
  u64 dH, A;
} UpMove;

typedef struct {
  u64 buf[BLOCK + CHUNK];
  int n;
  Half *h;
  int t, L, blocks, pureP;
  Pass pass[2 * MAXGAP];
  int npass;
  UpMove up[MAXGAP];
  int nup;
  Found found;
  u32 *list, nlist, listroom; /* the same P positions as a list */
  u32 *count, countroom;
  u64 *audit;
  int naudit, auditroom;
  long long until_audit;
  u64 random, states, pstates;
  /* listing of the odd parts */
  int hi[7][8], lo[7][8], sum[7][8], self[7], k[8], sums;
} Worker;

static long long AUDIT;
static int REPLIES; /* with --odd: record replies up to this layer */
static _Atomic ull audits;

static void add_p(Worker *w, u32 x) {
  Found *f = &w->found;
  if (2 * (f->n + 1) > f->size) {
    u32 old = f->size, *a = f->a;
    f->size *= 2;
    if (f->size > f->room) f->room = f->size;
    f->a = zeroed(f->room * sizeof *f->a);
    for (u32 i = 0; i < old; i++)
      if (a[i]) found_put(f, a[i] - 1);
    free(a);
  }
  found_put(f, x);
  f->n++;
  if (w->nlist == w->listroom)
    w->list = resized(w->list, (w->listroom = w->listroom ? 2 * w->listroom : 1024) * sizeof *w->list);
  w->list[w->nlist++] = x;
}

/* Put first the moves that remove the most positions of a sample per unit of work. This changes
   the speed only. */
static void order_passes(Worker *w, int n) {
  int np = w->npass, m = smaller(SAMPLE, larger(64, n / 48));
  if (np < 2) return;
  static _Thread_local u64 hits[2 * MAXGAP][SAMPLE / 64];
  static _Thread_local Pass sorted[2 * MAXGAP];
  u64 sample[SAMPLE + CHUNK] = {0}, left[SAMPLE / 64];
  int total[2 * MAXGAP] = {0};
  for (int i = 0; i < m; i++) sample[i] = w->buf[(u64)i * n / m];
  memset(hits, 0, sizeof hits[0] * (size_t)np);
  for (int p = 0; p < np; p++) {
    run_pass(&w->pass[p], sample, m, hits[p]);
    for (int j = 0; j < SAMPLE / 64; j++) total[p] += __builtin_popcountll(hits[p][j]);
  }
  for (int j = 0; j < SAMPLE / 64; j++)
    left[j] = m >= 64 * (j + 1) ? ~0ull : m > 64 * j ? (1ull << (m - 64 * j)) - 1 : 0;
  int cover = 1;
  for (int k = 0; k < np; k++) {
    int best = -1;
    double score = 0;
    for (int p = 0; p < np; p++) {
      int c = 0;
      if (total[p] < 0) continue;
      if (cover)
        for (int j = 0; j < SAMPLE / 64; j++) c += __builtin_popcountll(hits[p][j] & left[j]);
      else c = total[p] + 1;
      if (c / cost[w->pass[p].kind] > score) score = c / cost[w->pass[p].kind], best = p;
    }
    if (best < 0) { /* the sample is used up: the rest by their totals */
      cover = 0;
      k--;
      continue;
    }
    sorted[k] = w->pass[best];
    total[best] = -1;
    for (int j = 0; j < SAMPLE / 64; j++) left[j] &= ~hits[best][j];
  }
  memcpy(w->pass, sorted, sizeof *sorted * (size_t)np);
}

/* The positions that no Pass wins, in order: try the odd moves above t. What survives is P. */
static void finish(Worker *w, const u64 *st, int n) {
  Half *h = w->h;
  for (int i = 0; i < n; i++) {
    u64 J = st[i];
    int win = 0;
    for (int j = 0; j < w->nup && !win; j++) {
      const UpMove *m = &w->up[j];
      if (has(J, m->d)) continue; /* t + 2d is already in M */
      if (m->stays) win = w->found.n && found_has(&w->found, number(h, join(J, m->dH)));
      else {
        u64 B = m->A == h->w ? J : with_multiples(J, m->v);
        u64 Hn = join(m->A, up_by(B, w->t + m->d)), Jn = join(B, up_by(m->A, m->d));
        if (Hn == h->w) win = w->found.n && found_has(&w->found, number(h, Jn));
        else {
          Half *a = find_half(Hn);
          win = contains(table_at(a, w->L), a, number(a, Jn));
        }
      }
      if (win && j) { /* moves that win often drift to the front */
        UpMove x = w->up[j];
        w->up[j] = w->up[j / 2];
        w->up[j / 2] = x;
      }
    }
    if (!win) {
      add_p(w, number(h, J));
      if (J == h->w) w->pureP = 1;
    }
  }
}

static void flush(Worker *w) {
  int n = w->n;
  w->n = 0;
  if (!n) return;
  w->states += (u64)n;
  if (AUDIT)
    for (w->until_audit -= n; w->until_audit < 0;) {
      if (w->naudit == w->auditroom)
        w->audit = resized(w->audit, (size_t)(w->auditroom = 2 * w->auditroom + 16) * sizeof *w->audit);
      w->audit[w->naudit++] = w->buf[w->until_audit < -n ? 0 : n + w->until_audit];
      w->random ^= w->random << 13;
      w->random ^= w->random >> 7;
      w->random ^= w->random << 17;
      w->until_audit += 1 + (long long)(w->random % (u64)(2 * AUDIT));
    }
  if (n >= 192 && !(w->blocks & (w->blocks + 1))) order_passes(w, n);
  w->blocks++;
  for (int p = 0; p < w->npass && n; p++) n = run_pass(&w->pass[p], w->buf, n, 0);
  finish(w, w->buf, n);
}

/* List every J with H in J, H + J in J and t + J + J in H, larger sets first: choose the bytes of
   the classes order[0], order[1], ... in turn, each from its least possible value. */
static void list_from(Worker *w, int i, u64 J) {
  const int q = w->h->order[i];
  int lo = w->sums ? w->self[i] : 0, hi = level(w->h->w, q);
  for (int j = -1; j < i; j++) {
    int x = j < 0 ? 0 : w->h->order[j], k = w->k[x];
    hi = smaller(hi, k + w->hi[i][x]);
    lo = larger(lo, k - w->lo[i][x]);
    if (w->sums) lo = larger(lo, w->sum[i][x] - k);
  }
  if (lo > hi) return;
  if (i < 6) {
    for (int k = lo; k <= hi; k++) {
      w->k[q] = k;
      list_from(w, i + 1, J + ((u64)k << 8 * q));
    }
    return;
  }
  if (w->n + hi - lo + 1 > BLOCK) flush(w);
  for (int k = lo; k <= hi; k++) w->buf[w->n++] = J + ((u64)k << 8 * q);
}
static void list_odd_parts(Worker *w) {
  const u64 H = w->h->w;
  const int t = w->t;
  w->sums = t <= w->h->F; /* otherwise t + J + J lies in H anyway */
  w->k[0] = 0;
  for (int i = 0; i < 7; i++) {
    int q = w->h->order[i], z = (t + 2 * q) & 7, need = level(H, z) - (t + 2 * q - z) / 8;
    w->self[i] = need > 0 ? (need + 1) / 2 : 0;
    for (int x = 0; x < 8; x++) {
      int a = (q - x) & 7, b = (x - q) & 7, c = (t + x + q) & 7;
      w->hi[i][x] = level(H, a) + (x + a >= 8);
      w->lo[i][x] = level(H, b) + (q + b >= 8);
      w->sum[i][x] = level(H, c) - (t + x + q - c) / 8;
    }
  }
  list_from(w, 0, 0);
}

static void note_odd(Half *h, int L) { /* the move 3 + 2L from the position 2H */
  int v = 3 + 2 * L;
  Half *a = half_with(h, v);
  if (a->pure[L]) {
    if (!h->oddwin) h->oddwin = v;
    h->frozen = smaller(h->frozen, v + 2 * a->F + 2);
  }
}

static void check_from_rules(Worker *w, u64 J, int isP);
static int least_reply(Half *h, int t, u64 J, int L);

static int by_score(const void *a, const void *b) {
  double x = ((const Pass *)a)->score, y = ((const Pass *)b)->score;
  return (x < y) - (x > y);
}
static void do_layer(Worker *w, Half *h, int L) {
  const int t = 3 + 2 * L, F = h->F;
  Table *out = table_at(h, L);
  drop(out);
  if (L > 0) note_odd(h, L - 1);
  if (!has(h->w, t)) return;
  if (t >= h->frozen) {
    if (L < REPLIES) h->reply[L] = (u16)h->oddwin;
    return;
  }
  w->h = h, w->t = t, w->L = L;
  w->n = w->blocks = w->pureP = w->npass = w->nup = w->naudit = 0;
  w->nlist = 0;
  found_clear(&w->found);
  for (int i = 0; i < h->gaps; i++) {
    int g = h->gap[i];
    Half *a = h->with[g];
    const Table *T = table_at(a, L);
    if (T->lines)
      w->pass[w->npass++] =
          (Pass){a, T, g & 1 ? EVEN1 : g & 2 ? EVEN2 : EVEN4, 2 * g, 0, 0, T->lines / (double)(1ull << a->bits)};
  }
  for (int v = t - 2; v >= 3 && t - v <= 2 * F; v -= 2) {
    int d = (t - v) / 2, s = (t + v) / 2;
    Half *a = half_with(h, v);
    if (d > a->F) continue; /* leads to <2H, v>: if that is P, the half is frozen by now */
    if (s > a->F) {
      const Table *T = table_at(a, L - d);
      if (T->lines)
        w->pass[w->npass++] =
            (Pass){a, T, a == h ? BELOW : BELOW_NEW, v, d, s, T->lines / (double)(1ull << a->bits)};
    } else w->pass[w->npass++] = (Pass){a, 0, GENERAL, v, d, a == h ? -s : s, -1};
  }
  qsort(w->pass, (size_t)w->npass, sizeof *w->pass, by_score);
  for (int i = 0; i < h->gaps; i++) {
    int d = h->gap[i], v = t + 2 * d;
    u64 A = has(h->w, v) ? h->w : with_multiples(h->w, v);
    w->up[w->nup++] = (UpMove){d, v, A == h->w && t + d > F, up_by(h->w, d), A};
  }
  list_odd_parts(w);
  flush(w);
  fill(out, h, w->list, w->nlist, &w->count, &w->countroom);
  w->pstates += w->nlist;
  h->pure[L] = (u8)w->pureP;
  if (L < REPLIES && !w->pureP) h->reply[L] = (u16)least_reply(h, t, h->w, L);
  for (int i = 0; i < w->naudit; i++)
    check_from_rules(w, w->audit[i], contains(out, h, number(h, w->audit[i])));
}

/* ---------------------------------------------------------------- moves straight from the rules

   The set M as an array of its members, and naming x as adding x again and again. */

static char *members(const Half *h, int t, u64 J, int *lim) {
  *lim = t + 4 * (h->F + 20);
  char *in = zeroed((size_t)*lim);
  for (int n = 0; 2 * n < *lim; n++) in[2 * n] = (char)has(h->w, n);
  for (int n = 0; t + 2 * n < *lim; n++) in[t + 2 * n] = (char)has(J, n);
  return in;
}
static int leads_to_p(const char *M, int lim, int x, int L) { /* x named; L = the layer of M */
  char *in = resized(0, (size_t)lim);
  int t = 1;
  memcpy(in, M, (size_t)lim);
  for (int n = x; n < lim; n++) in[n] |= in[n - x];
  while (!in[t]) t += 2;
  Half *h = find_half(from_members(in, 2, lim / 2));
  u64 J = from_members(in + t, 2, (lim - t) / 2);
  int Lt = (t - 3) / 2, r;
  free(in);
  if (t < 3) return 0;
  if (J == h->w) r = h->pure[Lt];
  else {
    if (L - Lt > h->F) die("internal: a distant position that is not <2H, v>");
    r = contains(table_at(h, Lt), h, number(h, J));
  }
  return r;
}
static int least_reply(Half *h, int t, u64 J, int L) { /* least winning move, 0 if none */
  int lim, x = 2;
  char *M = members(h, t, J, &lim);
  while (x < lim && (M[x] || !leads_to_p(M, lim, x, L))) x++;
  free(M);
  return x < lim ? x : 0;
}
static void check_from_rules(Worker *w, u64 J, int isP) {
  int x = least_reply(w->h, w->t, J, w->L);
  char s[80];
  if ((x == 0) != isP)
    die("AUDIT FAILED: half %s, least odd number %d, odd part %016llx: computed %s, but by the rules it is %s (%d)",
        generators(w->h->w, 1, s), w->t, (ull)J, isP ? "P" : "N", x ? "N" : "P", x);
  audits++;
}

/* ---------------------------------------------------------------- threads

   A job is one layer of one half. It can start when the previous layer of the half and the same
   layer of every half above it are done. The job with the smallest layer goes first. */

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static u64 *ready; /* a heap of (layer, half) */
static int nready, sleeping, last_layer;
static long long remaining;

static void put_job(int L, const Half *h) {
  u64 x = (u64)L << 32 | (u32)(h - half);
  int i = nready++;
  for (; i && ready[(i - 1) / 2] > x; i = (i - 1) / 2) ready[i] = ready[(i - 1) / 2];
  ready[i] = x;
}
static u64 take_job(void) {
  u64 top = ready[0], x = ready[--nready];
  int i = 0;
  for (;;) {
    int c = 2 * i + 1;
    if (c + 1 < nready && ready[c + 1] < ready[c]) c++;
    if (c >= nready || ready[c] >= x) break;
    ready[i] = ready[c];
    i = c;
  }
  ready[i] = x;
  return top;
}
static int can_start(const Half *h, int L) {
  for (int i = 0; i < h->nover; i++)
    if (h->over[i]->next <= L) return 0;
  return 1;
}
static void *work(void *arg) {
  Worker *w = arg;
  pthread_mutex_lock(&lock);
  for (;;) {
    while (!nready && remaining) {
      sleeping++;
      pthread_cond_wait(&wake, &lock);
      sleeping--;
    }
    if (!remaining) break;
    u64 job = take_job();
    int L = (int)(job >> 32), added = 0;
    Half *h = half + (u32)job;
    pthread_mutex_unlock(&lock);
    do_layer(w, h, L);
    pthread_mutex_lock(&lock);
    h->next = L + 1;
    remaining--;
    if (L + 1 < last_layer && can_start(h, L + 1)) put_job(L + 1, h), added++;
    for (int i = 0; i < h->nunder; i++) {
      Half *u = h->under[i];
      if (u->active && u->next == L && can_start(u, L)) put_job(L, u), added++;
    }
    if (!remaining) pthread_cond_broadcast(&wake);
    for (int i = 1; i < added && i <= sleeping; i++) pthread_cond_signal(&wake);
  }
  pthread_mutex_unlock(&lock);
  return 0;
}
static void run_layers(Worker *w, int threads, int from, int to) {
  pthread_t id[256];
  remaining = 0;
  last_layer = to;
  for (int i = 0; i < halves; i++)
    if (half[i].active) {
      half[i].next = from;
      remaining += to - from;
    }
  for (int i = 0; i < halves; i++)
    if (half[i].active && can_start(half + i, from)) put_job(from, half + i);
  for (int i = 1; i < threads; i++)
    if (pthread_create(&id[i], 0, work, w + i)) die("cannot start a thread");
  work(w);
  for (int i = 1; i < threads; i++) pthread_join(id[i], 0);
  if (nready) die("internal: jobs left over");
}

/* ---------------------------------------------------------------- positions with even numbers only */

static void settle(int t) { /* t: the last odd number done. Larger halves come first. */
  for (int i = 0; i < halves; i++) {
    Half *h = half + i;
    int allN = 1, someP = h->oddwin != 0;
    if (h->status != '?') continue;
    for (int k = 0; k < h->gaps; k++) {
      char s = h->with[h->gap[k]]->status;
      if (s == 'P') someP = 1;
      if (s != 'N') allN = 0;
    }
    if (someP) h->status = 'N';
    else if (allN && h->symmetric && t >= h->F) h->status = 'P'; /* Quiet End Theorem */
  }
}
/* Keep only the halves the answer still depends on: the undecided ones below the given position
   whose odd moves are not all done, and every half above one of those. */
static void choose_active(int t) {
  char *want = zeroed((size_t)halves), *seen = zeroed((size_t)halves);
  int *todo = zeroed((size_t)halves * sizeof *todo), n = 1;
  todo[0] = halves - 1;
  seen[halves - 1] = 1;
  while (n) {
    int i = todo[--n];
    Half *h = half + i;
    if (h->status != '?') continue;
    if (!(h->symmetric && t >= h->F)) want[i] = 1;
    for (int k = 0; k < h->gaps; k++) {
      int a = (int)(h->with[h->gap[k]] - half);
      if (!seen[a]) seen[a] = 1, todo[n++] = a;
    }
  }
  for (int i = halves; i-- > 0;)
    if (want[i])
      for (int k = 0; k < half[i].nover; k++) want[half[i].over[k] - half] = 1;
  for (int i = 0; i < halves; i++) {
    if (want[i] && !half[i].active) die("internal: a half came back");
    if (!want[i] && half[i].active) {
      half[i].active = 0;
      for (int k = 0; k < half[i].nring; k++) drop(half[i].ring + k);
    }
  }
  free(want), free(seen), free(todo);
}

/* ---------------------------------------------------------------- output */

static const char *word(const Half *h) {
  return h->status == 'P' ? "P" : h->status == 'N' ? "N" : "undecided";
}
static const Half *first_p_child(const Half *h, int *g) {
  for (int k = 0; k < h->gaps; k++)
    if (h->with[h->gap[k]]->status == 'P') {
      *g = h->gap[k];
      return h->with[*g];
    }
  return 0;
}
static const char *reason(const Half *h, char *s) {
  int g;
  if (h->cited) return "published";
  if (h->status == 'P') return "every move N";
  if (h->oddwin) sprintf(s, "%d", h->oddwin);
  else if (first_p_child(h, &g)) sprintf(s, "%d", 2 * g);
  else return "-";
  return s;
}
static FILE *open_out(const char *name) {
  FILE *f = fopen(name, "w");
  if (!f) die("cannot write %s", name);
  return f;
}
/* The settled positions the answer rests on. From a P position the proof goes on with every even
   move, from an N position without an odd winning move with its first winning even move. */
static void write_proof(FILE *js, FILE *odd, const char *name, int t, ull states, ull pstates) {
  char s[80], r[24], *seen = zeroed((size_t)halves);
  const Half **todo = zeroed((size_t)halves * sizeof *todo);
  int n = 1, first = 1, g;
  if (js)
    fprintf(js, "{\"position\": \"%s\", \"outcome\": \"%s\", \"layers_to\": %d, \"halves\": %d, \"states\": %llu, \"p_states\": %llu,\n \"proof\": [\n",
            name, word(half + halves - 1), t, halves, states, pstates);
  if (odd) fprintf(odd, "position,odd_move,winning_reply\n");
  todo[0] = half + halves - 1;
  seen[halves - 1] = 1;
  while (n) {
    const Half *h = todo[--n];
    if (js)
      fprintf(js, "%s  {\"position\": %s, \"outcome\": \"%s\", \"by\": \"%s\"}", first ? "" : ",\n",
              generators(h->w, 2, s), word(h), reason(h, r));
    first = 0;
    if (h->cited || h->oddwin || h->status == '?') continue;
    if (odd && h->status == 'P')
      for (int k = 0; k < h->gaps; k++) {
        int v = h->gap[k];
        if (v < 3 || !(v & 1)) continue;
        generators(h->w, 2, s);
        for (char *c = s; *c; c++) *c = *c == ',' ? ' ' : *c == ']' ? 0 : *c;
        int x = h->with[v]->reply[(v - 3) / 2];
        if (!x) die("internal: no reply to the odd move %d", v);
        fprintf(odd, "%s,%d,%d\n", s + 1, v, x);
      }
    if (h->status == 'N') {
      const Half *a = first_p_child(h, &g);
      if (!seen[a - half]) seen[a - half] = 1, todo[n++] = a;
    } else
      for (int k = 0; k < h->gaps; k++) {
        const Half *a = h->with[h->gap[k]];
        if (!seen[a - half]) seen[a - half] = 1, todo[n++] = a;
      }
  }
  if (js) fprintf(js, "\n ]}\n");
  free(seen), free(todo);
}

int main(int argc, char **argv) {
  const int LIM = 8192, BATCH = 8;
  static const int cited[4][4] = {{8, 10, 22, 22}, {8, 10, 12, 14}, {8, 12, 18, 22}, {8, 12, 26, 30}};
  const char *json = 0, *oddfile = 0;
  int U = 2049, threads = 1, g[64], ng = 0, finite, t0 = 1;
  char name[600] = "{", s[80], *p = name + 1;
  init_sets();
  if (argc < 3 || (strcmp(argv[1], "scan") && strcmp(argv[1], "finite")))
    die("usage: solve16 scan|finite G... [options]; see the top of solve16.c");
  finite = !strcmp(argv[1], "finite");
  for (int i = 2; i < argc; i++) {
    const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : "";
    if (a[0] == '-') i++;
    if (!strcmp(a, "--U")) U = atoi(v);
    else if (!strcmp(a, "--threads")) threads = atoi(v);
    else if (!strcmp(a, "--audit")) AUDIT = atoll(v);
    else if (!strcmp(a, "--json")) json = v;
    else if (!strcmp(a, "--odd")) oddfile = v;
    else {
      int x = atoi(a), j = ng;
      if (x <= 0 || x >= LIM || ng == 64 || strspn(a, "0123456789") != strlen(a)) die("bad argument %s", a);
      for (; j && g[j - 1] > x; j--) g[j] = g[j - 1];
      g[j] = x;
      ng++;
    }
  }
  if (threads < 1 || threads > 256 || U < 3 || U > 60000 || AUDIT < 0) die("bad option value");
  for (int i = 0; i < ng; i++) p += sprintf(p, "%s%d", i ? "," : "", g[i]);
  sprintf(p, "}");

  char *in = generated(g, ng, LIM);
  if (!in[16]) die("the position must contain 16");
  while (t0 < LIM && !in[t0]) t0 += 2;
  if (t0 == 1) die("1 has been named");
  if (finite != (t0 < LIM)) die("scan takes even numbers only, finite needs an odd one");
  u64 H0 = from_members(in, 2, LIM / 2), J0 = finite ? from_members(in + t0, 2, (LIM - t0) / 2) : 0;
  int layers = ((finite ? t0 : U) - 3) / 2 + 1, L = 0;
  double start = now(), said = 0;
  build_halves(H0, BATCH, layers, oddfile && !finite);
  Half *root = half + halves - 1;
  if (oddfile && !finite) REPLIES = smaller(layers, larger(0, (root->F - 1) / 2));
  fprintf(stderr, "%s: %d halves\n", name, halves);

  for (int c = 0; !finite && c < 4; c++) {
    char *m = generated(cited[c], 4, LIM);
    int above = 1;
    for (int i = 0; i < ng; i++) above &= m[g[i]];
    if (above) {
      Half *h = find_half(from_members(m, 2, LIM / 2));
      h->status = 'P';
      h->cited = 1;
    }
    free(m);
  }

  Worker *w = zeroed((size_t)threads * sizeof *w);
  ready = zeroed(((size_t)halves + 1) * sizeof *ready);
  for (int i = 0; i < threads; i++) {
    w[i].random = 88172645463325252ull + 7919 * (u64)(i + 1);
    w[i].until_audit = AUDIT / 2;
  }
  long long peak = 0;
  ull states = 0, pstates = 0;
  while (L < layers) {
    int to = smaller(L + BATCH, layers), active = 0;
    run_layers(w, threads, L, to);
    L = to;
    if (table_bytes > peak) peak = table_bytes;
    if (!finite) {
      for (int i = 0; i < halves; i++)
        if (half[i].active) note_odd(half + i, L - 1);
      settle(1 + 2 * L);
    }
    states = pstates = 0;
    for (int i = 0; i < threads; i++) states += w[i].states, pstates += w[i].pstates;
    if (!finite && root->status != '?') break;
    if (!finite) choose_active(1 + 2 * L);
    for (int i = 0; i < halves; i++) active += half[i].active;
    if (now() - said > 20 || L % 16 == 0) {
      said = now();
      fprintf(stderr, "odd numbers to %d done, %.1f s, %llu positions, %llu P, sets %.2f GB, %d halves, %llu audits\n",
              1 + 2 * L, now() - start, states, pstates, table_bytes / 1e9, active, (ull)audits);
    }
  }

  struct rusage ru;
  getrusage(RUSAGE_SELF, &ru);
#ifdef __APPLE__
  double rss = ru.ru_maxrss / 1e9;
#else
  double rss = ru.ru_maxrss * 1024.0 / 1e9;
#endif
  fprintf(stderr, "%.1f s with %d threads, sets at most %.2f GB, memory at most %.2f GB, %llu audits, all agree\n",
          now() - start, threads, peak / 1e9, rss, (ull)audits);

  if (finite) {
    int lim, wins = 0;
    char *M = members(root, t0, J0, &lim);
    printf("%s", name);
    for (int x = 2; x < lim; x++)
      if (!M[x] && leads_to_p(M, lim, x, layers - 1)) printf("%s %d", wins++ ? "" : " N, winning moves", x);
    if (!wins) printf(" P");
    int stored = J0 == root->w ? root->pure[layers - 1] : contains(table_at(root, layers - 1), root, number(root, J0));
    if (stored != !wins) die("internal: the stored outcome and the moves disagree");
    printf("\n  half %s, least odd number %d; %d halves, %llu positions, %llu P\n", generators(H0, 1, s), t0, halves,
           states, pstates);
    return 0;
  }

  int t = 1 + 2 * L;
  char r[24];
  printf("%s %s (odd numbers to %d)\n", name, word(root), t);
  printf("  half %s, largest gap %d, %d gaps, %s; %d halves, %llu positions, %llu P\n", generators(H0, 1, s), root->F,
         root->gaps, root->symmetric ? "symmetric" : "not symmetric", halves, states, pstates);
  if (root->oddwin) printf("  first odd winning move %d\n", root->oddwin);
  else if (root->symmetric && t >= root->F) printf("  no odd move wins\n");
  else printf("  no odd move up to %d wins\n", t);
  for (int k = 0; k < root->gaps; k++) {
    const Half *h = root->with[root->gap[k]];
    printf("  %d %s %s by %s%s\n", 2 * root->gap[k], generators(h->w, 2, s), word(h), reason(h, r),
           h->status == 'N' && !h->oddwin ? " (even)" : "");
  }
  FILE *js = json ? open_out(json) : 0, *odd = oddfile ? open_out(oddfile) : 0;
  write_proof(js, odd, name, t, states, pstates);
  if (js && fclose(js)) die("cannot write %s", json);
  if (odd && fclose(odd)) die("cannot write %s", oddfile);
  return root->status == '?' ? 3 : 0;
}
