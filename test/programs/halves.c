// Half vectors: a lane in all their places, words loaded into them one by one, numbers known in each lane, and lanes
// cut to half their width, of a sum, a difference or what was moved down.
#include <stdio.h>
#include <string.h>
#define APART __attribute__((noinline))
#define VEC(t, name, n) typedef t name __attribute__((vector_size(n)))
VEC(signed char, b8, 8); VEC(unsigned char, ub8, 8); VEC(short, s4, 8); VEC(unsigned short, us4, 8); VEC(int, i2, 8); VEC(unsigned, u2, 8); VEC(float, f2, 8);
VEC(unsigned char, ub16, 16); VEC(short, s8, 16); VEC(unsigned short, us8, 16); VEC(int, i4, 16); VEC(unsigned, u4, 16); VEC(long long, l2, 16); VEC(unsigned long long, ul2, 16); VEC(float, f4, 16);
static unsigned seed = 11;
static unsigned next(void) { seed = seed * 1664525u + 1013904223u; return seed >> 11; }
static void fill(void *p, int n) { unsigned char *b = p; for (int i = 0; i < n; i++) b[i] = i % 5 == 1 ? 0xff : i % 7 == 2 ? 0x80 : (unsigned char)next(); }
static void say(const char *what, const void *p, int n) { const unsigned char *b = p; printf("%s ", what); for (int i = 0; i < n; i++) printf("%02x", b[i]); puts(""); }
#define SAY(x) do { __typeof__(x) v_ = (x); say(#x, &v_, sizeof v_); } while (0)

APART u4 four(const unsigned char *p) { u4 r = {0, 0, 0, 0}; for (int i = 0; i < 4; i++) { unsigned w; memcpy(&w, p + 32 * i, 4); r[i] = w; } return r; }
APART u4 back(const unsigned char *p) { u4 r = {0, 0, 0, 0}; for (int i = 3; i >= 0; i--) { unsigned w; memcpy(&w, p + 32 * i, 4); r[i] = w; } return r; }
APART u2 two(const unsigned *p, const unsigned *q) { u2 r = {0, 0}; r[0] = *p; r[1] = *q; return r; }
APART u2 owt(const unsigned *p, const unsigned *q) { u2 r = {0, 0}; r[1] = *p; r[0] = *q; return r; }
APART u4 half(const unsigned *p, const unsigned *q) { u4 r = {0, 0, 0, 0}; r[0] = *p; r[1] = *q; return r; }
APART u4 three(const unsigned *p, const unsigned *q) { u4 r = {0, 0, 0, 0}; r[0] = *p; r[1] = *q; r[3] = *p; return r; }
APART u4 most(unsigned x, unsigned y) { u4 r = {x, x, x, y}; return r; }
APART u4 used(const unsigned *p, unsigned *q) { u4 r = {*p, 0, 0, 0}; *q = r[0] + 1; return r + r[0]; }
APART f4 floats(float x, float y) { f4 a = {x, x, x, x}, b = {y, y, x, y}; return a * b - a; }
APART u4 on(u4 x, unsigned y) { u4 r = {y, y, y, y}; r[2] = x[0]; return r ^ x; }
#define FILLS(X) X(b8, signed char, 8) X(ub8, unsigned char, 8) X(s4, short, 4) X(us4, unsigned short, 4) X(i2, int, 2) X(f2, float, 2) X(ub16, unsigned char, 16) X(s8, short, 8) X(i4, int, 4) X(f4, float, 4)
#define FILL(v, t, n) APART v all_##v(t x) { v r; for (int i = 0; i < n; i++) r[i] = x; return r; } APART v lane_##v(v a) { v r; for (int i = 0; i < n; i++) r[i] = a[n - 1]; return r; } \
  APART v low_##v(t x) { v r = {0}; for (int i = 0; i < n / 2; i++) r[i] = x; return r; }
FILLS(FILL)
#define KNOWN(X) X(7) X(0x1200) X(-3) X(0x12ff) X(-256) X(0x8a9) X(0x1212) X(0xff) X(0)
#define NUMBER(x, k) (x + (short)(k))
#define CUT(from, to, name, n, bits) \
  APART to add_##name(from a, from b) { return __builtin_convertvector((a + b) >> bits, to); } \
  APART to sub_##name(from a, from b) { return __builtin_convertvector((a - b) >> bits, to); } \
  APART to one_##name(from a, from b) { return __builtin_convertvector(a >> 1, to); } \
  APART to near_##name(from a, from b) { return __builtin_convertvector(a >> (bits - 1), to); } \
  APART to past_##name(from a, from b) { return __builtin_convertvector((a + b) >> (bits + 1), to); } \
  APART from kept_##name(from a, from b) { from s = (a + b) >> bits; return __builtin_convertvector(__builtin_convertvector(s, to), from) + s; }
#define CUTS(X) X(s8, b8, sb, 8, 8) X(us8, ub8, ub, 8, 8) X(i4, s4, is, 4, 16) X(u4, us4, us, 4, 16) X(l2, i2, li, 2, 32) X(ul2, u2, lu, 2, 32)
CUTS(CUT)

int main(void) {
  unsigned char m[256]; unsigned w[4], q;
  for (int round = 0; round < 3; round++) {
    fill(m, sizeof m); fill(w, sizeof w);
    SAY(four(m)); SAY(back(m)); SAY(four(m + 3)); SAY(two(w, w + 1)); SAY(owt(w, w + 1)); SAY(half(w, w + 2)); SAY(three(w, w + 3)); SAY(most(w[0], w[1])); SAY(used(w, &q)); SAY(q);
    SAY(floats(round + 1.5f, -2.25f)); SAY(on(four(m), w[2]));
#define SAY_FILL(v, t, n) { v x; fill(&x, sizeof x); t y = (t)(int)next(); SAY(all_##v(y)); SAY(low_##v(y)); if (sizeof(t) != 4 || (t)0.5 == 0) SAY(lane_##v(x)); }
    FILLS(SAY_FILL)
    { s4 x; s8 y; fill(&x, 8); fill(&y, 16);
#define SAY_NUMBER(k) SAY(NUMBER(x, k)); SAY(NUMBER(y, k));
      KNOWN(SAY_NUMBER) }
#define SAY_CUT(from, to, name, n, bits) { from a, b; fill(&a, 16); fill(&b, 16); SAY(add_##name(a, b)); SAY(sub_##name(a, b)); SAY(one_##name(a, b)); SAY(near_##name(a, b)); SAY(past_##name(a, b)); SAY(kept_##name(a, b)); }
    CUTS(SAY_CUT)
  }
  return 0;
}
