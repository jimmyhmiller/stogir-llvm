// Counters of 32 bits and fewer that go up and down, from below zero and to the ends of what they hold, used as
// places in memory and as numbers; and sums that do wrap, where the language says they may.
#include <limits.h>
#include <stdio.h>
#include <string.h>
#define APART __attribute__((noinline))
static unsigned seed = 5;
static unsigned next(void) { seed = seed * 1664525u + 1013904223u; return seed >> 9; }
static unsigned mixed = 2166136261u;
static void mix(const void *p, int n) { const unsigned char *b = p; for (int i = 0; i < n; i++) mixed = (mixed ^ b[i]) * 16777619u; }
static void say(const char *what) { printf("%s %08x\n", what, mixed); mixed = 2166136261u; }

#define LOOPS(t, T) \
  APART void up_##T(t *o, const t *z, int n, int m) { for (int i = n; i < m; i++) o[i] = z[i] - z[i - n]; } \
  APART void by_##T(t *o, const t *z, int n, int m, int s) { for (int i = n; i < m; i += s) o[i] = z[i] + (t)i; } \
  APART void down_##T(t *o, const t *z, int n, int m) { for (int i = m - 1; i >= n; i--) o[i] = z[i] * 3 - (t)i; } \
  APART void three_##T(t *o, const t *z, int n, int m) { for (int i = n; i < m; i += 3) { o[i] = z[i + 1]; o[i + 1] = z[i] - 1; o[i + 2] = z[i + 2] + (t)(i * 7); } } \
  APART int find_##T(const t *z, int n, int m, t x) { int i; for (i = n; i < m; i++) if (z[i] == x) break; return i; } \
  APART long sum_##T(const t *z, int n, int m) { long s = 0; for (int i = n; i < m; ++i) { if (z[i] == 9) continue; s += z[i] * (long)(i - 5); } return s; } \
  APART void grid_##T(t *o, const t *z, int w, int h, int c) { for (int y = 0; y < h; y++) for (int x = 1; x < w; x++) for (int k = 0; k < c; k++) o[(y * w + x) * c + k] = z[(y * w + x) * c + k] - z[(y * w + x - 1) * c + k]; } \
  APART int until_##T(const t *z, int i, int m) { do { i++; } while (i < m && z[i] != z[i - 1]); return i; }
LOOPS(unsigned char, b) LOOPS(short, s) LOOPS(int, i) LOOPS(long, l) LOOPS(float, f)

// To the last number there is, and from the first.
APART int ends(int from) { int n = 0; for (int i = from; i < INT_MAX; i++) n += i & 3; return n; }
APART int starts(int to) { int n = 0; for (int i = to; i > INT_MIN; i--) n ^= i; return n; }
APART long wide(int from, int to, int by) { long s = 0; for (int i = from; i <= to - by; i += by) s += (long)i * 4 + 1; return s; }
APART unsigned around(unsigned from, unsigned n) { unsigned s = 0; for (unsigned i = from; i != from + n; i++) s = s * 31 + i / 3; return s; }
APART unsigned long far(const unsigned char *p, unsigned from, unsigned n) { unsigned long s = 0; for (unsigned i = from, k = 0; k < n; i += 0x40000001u, k++) s += p[i & 255] * (unsigned long)i; return s; }
APART long small(const short *p, short n) { long s = 0; for (short i = -4; i < n; i++) s += p[i + 4] * i; return s; }
APART long bytes(const short *p, signed char n) { long s = 0; for (signed char i = -100; i < n; i += 5) s += p[i + 100] ^ i; return s; }
APART int two(const int *z, int n, int m) { unsigned a = 0; for (int i = n, j = m; i < j; i++, j--) a = a * 3 + z[i] - z[j]; return (int)a; }
APART int kept(const int *z, int n, int m) { int last = -7; for (int i = n; i < m; i++) if (z[i] & 1) last = i; return last * 2 + 1; }
APART long products(int a, int b) { int p = a * b, d = a - b, s = a + b; return (long)p + d * 3l - s; }
APART unsigned halves(unsigned a, unsigned b) { return (a + b) / 2 + (a - b) % 7 + (a * b) / 5; }
// Here the language says that what does not fit goes round.
APART int wraps(int a, int b) { int s; if (__builtin_add_overflow(a, b, &s)) return s / 3; return s; }
APART long rounds(unsigned a) { int s = (int)(a + 0x7fffffffu); return (long)s * 2; }

int main(void) {
  static long room[4096], other[4096];
  for (int i = 0; i < 4096; i++) room[i] = (long)next() << 20 ^ next();
#define RUN(t, T) { t *z = (t *)room, *o = (t *)other; if (sizeof(t) == 4) for (int i = 0; i < 4096; i++) z[i] = (t)(int)(next() % 999); \
    for (int n = 0; n < 9; n += 2) for (int m = n; m < 200; m += 1 + m / 3) { \
      up_##T(o + 16, z + 16, n, m); down_##T(o + 300, z + 300, -n, m); by_##T(o + 600, z + 600, -n, m, 1 + n % 4); three_##T(o + 900, z + 900, n - 9, m); grid_##T(o + 1200, z + 1200, m / 4, 3, 1 + n % 4); \
      mix(o, 2000 * sizeof(t)); long x[4] = {find_##T(z + 40, -n, m, z[40 + m / 2]), sum_##T(z + 40, -n, m), until_##T(z + 40, -n, m), 0}; mix(x, sizeof x); } say(#T); }
  RUN(unsigned char, b) RUN(short, s) RUN(int, i) RUN(long, l) RUN(float, f)
  int *w = (int *)room;
  for (int i = 0; i < 4096; i++) w[i] = (int)next() - 3000000;
  printf("%d %d %d\n", ends(INT_MAX - 1000), ends(INT_MAX), starts(INT_MIN + 1000));
  printf("%ld %ld %ld\n", wide(-1000, 1000, 7), wide(INT_MAX - 900, INT_MAX, 33), wide(INT_MIN, INT_MIN + 500, 3));
  printf("%u %u %lu\n", around(0xfffffff0u, 40), around(5, 0), far((unsigned char *)room, 0xfffffff0u, 77));
  printf("%ld %ld %d %d %d\n", small((short *)room, 200), bytes((short *)room, 120), two(w + 9, -9, 300), kept(w + 9, -9, 300), kept(w, 5, 5));
  printf("%ld %ld %u %u\n", products(-46340, 46340), products(1 << 20, -2047), halves(4000000000u, 294967295u), halves(3, 9));
  printf("%d %d %ld %ld\n", wraps(INT_MAX, 7), wraps(-5, 7), rounds(1), rounds(0));
  return 0;
}
