// Numbers without signs divided by numbers that are known, many of them even: the quotient, and what is left.
#include <stdio.h>
typedef unsigned long long u;
#define APART __attribute__((noinline))
#define ALL(X) X(6) X(7) X(10) X(12) X(14) X(18) X(20) X(22) X(24) X(26) X(28) X(36) X(38) X(40) X(44) X(48) X(49) X(50) X(52) X(54) X(56) X(60) X(72) X(76) X(80) X(88) X(98) X(100) X(104) X(108) X(112) X(144) X(152) X(176) X(196) X(200) X(208) X(216) X(250) X(304) X(392) X(400) X(432) X(500) X(641) X(768) X(784) X(1000) X(1280) X(1282) X(1792) X(2000) X(2304) X(2564) X(2816) X(3328) X(3600) X(4864) X(5128) X(6400) X(6912) X(10000) X(10256) X(12544) X(32000) X(86400) X(164096) X(1000000) X(13400834) X(26801668) X(53603336) X(107206672) X(1000000000) X(1715306752) X(2000000014) X(4000000028) X(4294967294) X(8000000056) X(8589934588) X(16000000112) X(17179869176) X(34359738352) X(256000001792) X(549755813632) X(1000000000000) X(562949953421282) X(1000000000000000) X(1125899906842564) X(2251799813685128) X(4503599627370256) X(72057594037924096) X(1000000000000000000) X(4611686018427387902) X(4611686018427387906) X(6917529027641081856) X(9223372036854775806)
#define ONE(k) APART u q##k(u x) { return x / k##ull; } APART u r##k(u x) { return x % k##ull; } APART u n##k(u x) { return (x >> 9) / k##ull; } APART unsigned w##k(unsigned x) { return x / (unsigned)(k##ull & 0xffffffffull | 1ull << 20); }
ALL(ONE)
static u slow(u n, u d) { u q = 0, r = 0; for (int i = 63; i >= 0; i--) { int over = r >> 63; r = r << 1 | (n >> i & 1); if (over || r >= d) { r -= d; q |= 1ull << i; } } return q; }
static u seed = 88172645463325252ull;
static u next(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed; }
static int wrong = 0;
static void ask(u k, u x, u q, u r, u n, unsigned w) {
  volatile u v = k; u s = slow(x, v), t = slow(x >> 9, v), z = slow((unsigned)x, (v & 0xffffffffull) | 1ull << 20);
  if (q != s || r != x - s * v || n != t || w != (unsigned)z) { if (wrong++ < 5) printf("%llu / %llu: %llu %llu %llu %u\n", x, k, q, r, n, w); }
}
int main(void) {
  u h = 0;
#define TRY(k) for (int i = 0; i < 400; i++) { u d = k##ull, m = ~0ull / d, x = i < 64 ? ~0ull - i : i < 128 ? (1ull << (i - 64)) - 1 : i < 192 ? m * d - (i - 128) : i < 256 ? (m >> (i & 31)) * d - (i & 1) : i < 320 ? (next() % (m + 1)) * d - (i & 1) : next() >> (i & 63); \
    ask(d, x, q##k(x), r##k(x), n##k(x), w##k((unsigned)x)); h = h * 31 + q##k(x) + r##k(x) + n##k(x) + w##k((unsigned)x); }
  ALL(TRY)
  printf("%d wrong, %llx\n", wrong, h);
  return wrong != 0;
}
