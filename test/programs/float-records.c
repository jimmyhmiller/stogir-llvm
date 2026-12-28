// Records of floats handled as vectors are: returned and chosen whole, with numbers that are not numbers among them; more
// vectors at once than there are registers, so that what is worked on with is read from the frame; numbers put in every
// lane; records of vectors copied; and a word's lowest bit taken off. Each by what the machine may have besides.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#pragma STDC FP_CONTRACT OFF
static uint64_t state = 88172645463325252u;
static uint64_t next(void) { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return state; }
static uint64_t bytes(const void *p, int n) { uint64_t h = 0; for (int i = 0; i < n; i++) h = h * 0x100000001b3u ^ ((const uint8_t *)p)[i]; return h; }
// A sum that is not a number may be any such.
static uint64_t reals(const float *p, int n) { uint64_t h = 0; for (int i = 0; i < n; i++) { uint32_t u; memcpy(&u, p + i, 4); h = h * 0x100000001b3u ^ (p[i] == p[i] ? u : 1); } return h; }
typedef struct { float x, y, z, w; } four;
typedef struct { double x, y; } two;
typedef struct { four at, v; } moving;
typedef float f4 __attribute__((vector_size(16), aligned(4))); typedef float f8 __attribute__((vector_size(32), aligned(4)));
typedef double e4 __attribute__((vector_size(32), aligned(8))); typedef int32_t i8v __attribute__((vector_size(32), aligned(4)));
typedef struct { f8 x, y; } pair;
#define EACH4(E, A, B) (four){E(A.x, B.x), E(A.y, B.y), E(A.z, B.z), E(A.w, B.w)}
#define SUM(a, b) ((a) + (b))
#define LESS(a, b) ((a) - (b))
#define TIMES(a, b) ((a) * (b))
#define LEAST(a, b) ((a) < (b) ? (a) : (b))
#define MOST(a, b) ((a) > (b) ? (a) : (b))
#define LEAST_OR(a, b) ((a) <= (b) ? (a) : (b))
#define MOST_LATER(a, b) ((a) < (b) ? (b) : (a))
#define ABOVE(a, b) ((a) > (b) ? 1.0f : 0.0f)
#define SAME(a, b) ((a) == (b) ? 1.0f : 0.0f)
#define KIND(NAME, T) \
  T static inline four sum##NAME(four a, four b) { return EACH4(SUM, a, b); } \
  T static inline four less##NAME(four a, four b) { return EACH4(LESS, a, b); } \
  T static inline four times##NAME(four a, four b) { return EACH4(TIMES, a, b); } \
  T __attribute__((noinline)) static four least##NAME(four a, four b) { return EACH4(LEAST, a, b); } \
  T __attribute__((noinline)) static four most##NAME(four a, four b) { return EACH4(MOST, a, b); } \
  T __attribute__((noinline)) static four leastor##NAME(four a, four b) { return EACH4(LEAST_OR, a, b); } \
  T __attribute__((noinline)) static four later##NAME(four a, four b) { return EACH4(MOST_LATER, a, b); } \
  T static inline four above##NAME(four a, four b) { return EACH4(ABOVE, a, b); } \
  T static inline four same##NAME(four a, four b) { return EACH4(SAME, a, b); } \
  T static inline four chosen##NAME(four a, four b, four m) { return (four){m.x != 0 ? b.x : a.x, m.y != 0 ? b.y : a.y, m.z != 0 ? b.z : a.z, m.w != 0 ? b.w : a.w}; } \
  T __attribute__((noinline)) static void solve##NAME(moving *m, const four *p, float s, int n) { \
    four some = {s, s, s, s}, none = {0, 0, 0, 0}; \
    for (int i = 0; i < n; i++) { moving c = m[i]; \
      four d = less##NAME(p[i], c.at), t = sum##NAME(times##NAME(d, some), c.v); \
      four far = above##NAME(t, some), even = same##NAME(d, none); \
      t = chosen##NAME(t, some, far); t = chosen##NAME(t, none, even); \
      four mass = {n > 7 ? 1.0f : 0.0f, n > 3 ? 1.0f : 0.0f, n > 5 ? 0.5f : 0.0f, n > 1 ? 0.25f : 2.0f}; \
      c.v = times##NAME(t, mass); c.at = sum##NAME(c.at, times##NAME(c.v, some)); m[i] = c; } } \
  T __attribute__((noinline)) static uint64_t words##NAME(two a, two b, int which) { two c = which ? a : b; uint64_t w[2]; memcpy(w, &c, 16); \
    return (w[0] >> 32) * 31 + (uint32_t)w[1] * 7 + (which ? 0x8000000012345678u : 0x7000000000000001u) / 3 + ((which ? 0x8000000012345678u : 5u) >> 33); } \
  T __attribute__((noinline)) static uint64_t bits##NAME(uint64_t x, uint64_t y) { uint64_t h = 0; while (x) { h = h * 5 + (y & ~x); x &= x - 1; } \
    uint32_t s = (uint32_t)y; int n = 0; while (s) { s &= s - 1; n += (s & ~(uint32_t)h) != 0; } return h * 3 + n; }
#define WIDE(NAME, T) \
  T __attribute__((noinline)) static uint64_t many##NAME(const float *p, const float *k, int n) { f8 v[20], o; pair s = {{0}, {1}}, r[3]; \
    for (int i = 0; i < 20; i++) v[i] = *(const f8 *)(p + i); \
    for (int q = 0; q < n; q++) { f8 every = (f8){} + k[q]; e4 wide = (e4){} + (double)k[q + 1]; \
      for (int i = 0; i < 20; i++) { v[i] = v[i] * 0.25f + v[(i + 7) % 20]; v[i] = v[(i + 3) % 20] - v[i] * every; } \
      f8 m = (f8)((i8v)v[q % 20] & (i8v)(v[3] < v[4])); r[q % 3] = s; s.x = r[(q + 1) % 3 > q ? 0 : (q + 1) % 3].y * 0.5f + m; s.y = s.x * every + *(const f8 *)(p + q); \
      e4 z = *(const e4 *)(p + 2 * q) * 0 + wide * 3.0; s.y[q % 8] += (float)z[q % 4]; } \
    uint64_t h = reals((float *)&s, 16); for (int i = 0; i < 20; i++) { o = v[i]; h = h * 31 + reals((float *)&o, 8); } return h; }
#define TRY(NAME, MANY) \
  static void try##NAME(void) { uint64_t h = 0; for (int i = 0; i < 300; i++) { moving m[8]; four p[8]; float k[40]; \
    for (int j = 0; j < 40; j++) k[j] = (float)(int64_t)(next() % 2001 - 1000) / 256; \
    for (int j = 0; j < 8; j++) { memcpy(&m[j], k + j * 2, sizeof m[j]); memcpy(&p[j], k + (j & 1 ? j * 2 : j + 11), sizeof p[j]); } \
    solve##NAME(m, p, k[i % 40], i % 9); h = h * 31 + reals((float *)m, 64); \
    static const float odd[] = {0.0f, -0.0f, __builtin_nanf("1"), __builtin_inff(), -__builtin_inff(), -__builtin_nanf("7"), 1, 2}; \
    four a, b; float *x = (float *)&a, *y = (float *)&b; for (int j = 0; j < 4; j++) { uint64_t r = next(); x[j] = r & 1 ? odd[r >> 1 & 7] : k[j]; y[j] = r & 16 ? odd[r >> 5 & 7] : k[j + 4]; } \
    four c = least##NAME(a, b), d = most##NAME(a, b), e = leastor##NAME(a, b), f = later##NAME(a, b); \
    h = (((h * 31 + bytes(&c, 16)) * 31 + bytes(&d, 16)) * 31 + bytes(&e, 16)) * 31 + bytes(&f, 16); \
    h = h * 31 + words##NAME((two){k[1], k[2]}, (two){k[3], k[4]}, i & 1); h = h * 31 + bits##NAME(next(), next()); MANY } \
    printf("%llx\n", (unsigned long long)h); }
#define ALSO(NAME) h = h * 31 + many##NAME(k, k + 5, i % 6);
KIND(plain, ) WIDE(plain, ) TRY(plain, ALSO(plain))
#ifdef __x86_64__
KIND(sse4, __attribute__((target("sse4.1")))) TRY(sse4, )
KIND(avx, __attribute__((target("avx")))) WIDE(avx, __attribute__((target("avx")))) TRY(avx, ALSO(avx))
KIND(avx2, __attribute__((target("avx2,bmi,bmi2")))) WIDE(avx2, __attribute__((target("avx2,bmi,bmi2")))) TRY(avx2, ALSO(avx2))
#endif
int main(void) {
  tryplain();
#ifdef __x86_64__
  trysse4(); if (__builtin_cpu_supports("avx")) tryavx(); if (__builtin_cpu_supports("avx2") && __builtin_cpu_supports("bmi2")) tryavx2();
#endif
  return 0;
}
