// Division of integers wider than two words, which no library has a routine for, and the order of them. Only some
// machines have such integers in C.
#include <stdio.h>
#include <stdint.h>
static uint64_t state = 88172645463325252u;
static uint64_t next(void) { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return state; }
#if __BITINT_MAXWIDTH__ >= 320
#define TRY(W) \
  typedef unsigned _BitInt(W) U##W; typedef _BitInt(W) S##W; \
  __attribute__((noinline)) static U##W uq##W(U##W a, U##W b) { return a / b; } \
  __attribute__((noinline)) static U##W ur##W(U##W a, U##W b) { return a % b; } \
  __attribute__((noinline)) static S##W sq##W(S##W a, S##W b) { return a / b; } \
  __attribute__((noinline)) static S##W sr##W(S##W a, S##W b) { return a % b; } \
  __attribute__((noinline)) static int order##W(U##W a, U##W b) { S##W m = (S##W)a, n = (S##W)b; \
    return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (m < n) << 4 | (m <= n) << 5 | (m > n) << 6 | (m >= n) << 7 | (a == b) << 8; } \
  static uint64_t mix##W(U##W x) { uint64_t h = 0; for (int i = 0; i < W; i += 61) h = h * 0x100000001b3u ^ (uint64_t)(x >> i); return h; } \
  static U##W any##W(void) { U##W x = 0; for (int i = 0; i < W; i += 64) x = (x << (W > 64 ? 63 : 1)) ^ next(); x ^= (U##W)next() << (W - 64); return x >> (next() % W); } \
  static void try##W(void) { \
    uint64_t h = 0; int wrong = 0; \
    for (int i = 0; i < 3000; i++) { \
      U##W a = any##W(), b = any##W(); if (i % 7 == 0) a = -a; if (i % 5 == 0) b = -b; if (i % 11 == 0) b = a; if (b == 0) b = 1; \
      U##W q = uq##W(a, b), r = ur##W(a, b); S##W m = (S##W)a, n = (S##W)b; if (n == -1) n = 3; S##W t = sq##W(m, n), u = sr##W(m, n); \
      if (q * b + r != a || r >= b) wrong++; if ((U##W)t * (U##W)n + (U##W)u != (U##W)m) wrong++; \
      h = h * 31 + (uint64_t)order##W(a, b); h = h * 31 + mix##W(q); h = h * 31 + mix##W(r); h = h * 31 + mix##W((U##W)t); h = h * 31 + mix##W((U##W)u); } \
    printf("%d: %llx, %d wrong; %llu %lld %lld\n", W, (unsigned long long)h, wrong, (unsigned long long)uq##W(~(U##W)0, 10), \
           (long long)sq##W(-(S##W)1000000, 7), (long long)sr##W(-(S##W)1000000, 7)); }
TRY(129) TRY(160) TRY(192) TRY(200) TRY(256) TRY(320)
int main(void) { try129(); try160(); try192(); try200(); try256(); try320(); }
#else
int main(void) { puts("no integers this wide"); }
#endif
