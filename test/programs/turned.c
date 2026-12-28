// Lanes of vectors turned by a number, products of lanes of which half is known to be nothing, a function called through
// a variable, and what a loop carries as vectors and is read as words after it. Each by what the machine may have besides.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
static uint64_t state = 88172645463325252u;
static uint64_t next(void) { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return state; }
typedef uint32_t w4 __attribute__((vector_size(16), aligned(1))); typedef uint32_t w8 __attribute__((vector_size(32), aligned(1)));
typedef uint64_t d2 __attribute__((vector_size(16), aligned(1))); typedef uint64_t d4 __attribute__((vector_size(32), aligned(1)));
typedef uint32_t w2 __attribute__((vector_size(8), aligned(1)));
static uint64_t bytes(const void *p, int n) { uint64_t h = 0; for (int i = 0; i < n; i++) h = h * 0x100000001b3u ^ ((const uint8_t *)p)[i]; return h; }
#define TURN(V, S, N, OP) *(V *)o = (*(V *)a << N) OP (*(V *)a >> (S - N)); h = h * 31 + bytes(o, 32);
#define TURNS(V, S) TURN(V, S, 7, |) TURN(V, S, 8, ^) TURN(V, S, 12, +) TURN(V, S, 13, |) TURN(V, S, 16, |) TURN(V, S, 24, ^) TURN(V, S, 31, |)
// Twelve turned at once, so that some are in the later registers.
#define MANY(V, S) { V v[12]; for (int i = 0; i < 12; i++) v[i] = *(V *)a + i; \
  for (int r = 0; r < 5; r++) for (int i = 0; i < 12; i++) { v[i] += v[(i + 1) % 12]; v[i] = v[i] << (i + 1) | v[i] >> (S - i - 1); } h = h * 31 + bytes(v, sizeof v); }
#define LOW 0xFFFFFFFFu
#define PRODUCTS(V, HALF, ...) { V x = *(V *)a, y = *(V *)b; \
  *(V *)o = (x & LOW) * (y >> 32); h = h * 31 + bytes(o, 32); *(V *)o = (x & LOW) * y; h = h * 31 + bytes(o, 32); \
  *(V *)o = (x >> 32) * (y >> 32); h = h * 31 + bytes(o, 32); *(V *)o = (x >> 31) * (y & 0xFFFFFFFEu); h = h * 31 + bytes(o, 32); \
  *(V *)o = (x & 0x1FFFFFFFFu) * (y & LOW); h = h * 31 + bytes(o, 32); *(V *)o = (x << 32) * (y << 32 >> 32); h = h * 31 + bytes(o, 32); \
  *(V *)o = __builtin_convertvector(__builtin_shufflevector((w8)(d4){a[0], a[1], a[2], a[3]}, (w8)(d4){a[0], a[1], a[2], a[3]}, __VA_ARGS__), V) * (y >> 32); h = h * 31 + bytes(o, 32); }
typedef uint64_t (*step)(uint64_t, uint64_t);
#define KIND(NAME, T) \
  T static inline __attribute__((always_inline)) void round##NAME(uint64_t *acc, const uint64_t *p, const uint64_t *k) { \
    for (int i = 0; i < 8; i += 2) { d2 v = *(d2 *)(p + i), x = v ^ *(d2 *)(k + i); \
      *(d2 *)(acc + i) += __builtin_shufflevector(v, v, 1, 0) + (x & LOW) * (x >> 32); } } \
  T __attribute__((noinline)) static uint64_t carried##NAME(const uint64_t *p, int n) { uint64_t acc[8] = {1, 2, 3, 4, 5, 6, 7, 8}; \
    for (int i = 0; i < n; i++) { for (int j = 0; j < 3; j++) round##NAME(acc, p + i + j, p + j); acc[i % 2 ? 0 : 0] ^= i; } \
    uint64_t h = 0; for (int i = 0; i < 8; i++) h = h * 0x9E3779B97F4A7C15u + acc[i]; return h; } \
  T __attribute__((noinline)) static uint64_t all##NAME(const uint64_t *a, const uint64_t *b) { uint64_t h = 0, o[4] = {0, 0, 0, 0}; \
    TURNS(w4, 32) TURNS(d2, 64) MANY(w4, 32) MANY(d2, 64) PRODUCTS(d2, w2, 0, 2) TURNS(w8, 32) TURNS(d4, 64) MANY(w8, 32) MANY(d4, 64) \
    PRODUCTS(d4, w4, 0, 2, 4, 6) PRODUCTS(d4, w4, 1, 3, 5, 7) PRODUCTS(d4, w4, 0, 1, 2, 3) PRODUCTS(d4, w4, 4, 2, 6, 0) return h; } \
  static void try##NAME(void) { uint64_t h = 0; for (int i = 0; i < 200; i++) { uint64_t v[16]; for (int j = 0; j < 16; j++) v[j] = next(); \
    h = h * 31 + all##NAME(v, v + 4); h = h * 31 + carried##NAME(v, 5); } printf("%llx\n", (unsigned long long)h); }
KIND(plain, )
#ifdef __x86_64__
KIND(sse4, __attribute__((target("sse4.1"))))
KIND(avx2, __attribute__((target("avx2"))))
KIND(avx512, __attribute__((target("avx512f,avx512vl"))))
#endif
static inline __attribute__((always_inline)) uint64_t mixed(uint64_t a, uint64_t b) { return (a ^ b) * 0x9E3779B97F4A7C15u; }
static uint64_t other(uint64_t a, uint64_t b) { return a - 3 * b; }
__attribute__((noinline)) static uint64_t through(uint64_t n, int which) {
  step q = mixed, r = which ? other : mixed; uint64_t h = 1; for (uint64_t i = 0; i < n; i++) h = q(h, i) + r(h, i); return h; }
int main(void) {
  tryplain();
#ifdef __x86_64__
  state = 88172645463325252u; if (__builtin_cpu_supports("sse4.1")) trysse4(); else tryplain();
  state = 88172645463325252u; if (__builtin_cpu_supports("avx2")) tryavx2(); else tryplain();
  state = 88172645463325252u; if (__builtin_cpu_supports("avx512vl")) tryavx512(); else tryplain();
#endif
  printf("%llx %llx\n", (unsigned long long)through(1000, 0), (unsigned long long)through(1000, 1));
}
