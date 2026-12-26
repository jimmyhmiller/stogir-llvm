/* What is made of the end of one vector of 32 bytes and the start of the next, which is of
   halves of two: with the one before going round a loop, whole or only its high half; read
   whole and a half alone; with stores and calls between where the one is there and the other;
   and halves in every order. */
#if defined(__AVX2__)
#include <immintrin.h>
#include <stdio.h>
#include <string.h>

typedef unsigned char u8;
typedef __m256i v;
static u8 in[4096 + 64], out[8192];
static unsigned long hash;
static void mix(const void *p, int n) { const u8 *b = p; for (int i = 0; i < n; i++) hash = (hash ^ b[i]) * 1099511628211ul; }
static v at(const void *p) { return _mm256_loadu_si256(p); }
static void to(void *p, v x) { _mm256_storeu_si256(p, x); }

#define ACROSS(NAME, N) __attribute__((noinline)) static v NAME(const u8 *p, int n, v before) { \
  v all = _mm256_setzero_si256(); \
  for (int i = 0; i < n; i++, p += 32) { \
    v c = _mm256_xor_si256(at(p), _mm256_set1_epi8(N)); \
    v s = _mm256_alignr_epi8(c, _mm256_permute2x128_si256(before, c, 0x21), 16 - N); \
    all = _mm256_add_epi8(all, _mm256_and_si256(s, c)); before = c; } \
  return all; }
ACROSS(by1, 1) ACROSS(by2, 2) ACROSS(by3, 3) ACROSS(by7, 7) ACROSS(by15, 15)

/* The one before is written out, and its high half alone, before the next is read, which may
   be from where it was written. */
__attribute__((noinline)) static void written(u8 *p, u8 *q, int n) {
  v before = at(p);
  for (int i = 1; i < n; i++) {
    v half = _mm256_slli_epi16(before, 1);
    _mm_storeu_si128((void *)(q + 32 * i + 5), _mm256_extracti128_si256(half, 1));
    v c = at(p + 32 * i);
    v x = _mm256_slli_epi16(_mm256_permute2x128_si256(before, c, 0x21), 1);
    to(q + 32 * i - 32, _mm256_or_si256(x, _mm256_add_epi8(c, half)));
    before = c;
  }
}

__attribute__((noinline)) static void tell(const u8 *p) { mix(p, 16); }
__attribute__((noinline)) static v called(const u8 *p, int n) {
  v before = _mm256_setzero_si256(), sum = before;
  for (int i = 0; i < n; i++) {
    v b4 = _mm256_srli_epi32(before, 3);
    u8 t[16]; _mm_storeu_si128((void *)t, _mm256_extracti128_si256(b4, 1)); tell(t);
    v c = at(p + 32 * i);
    sum = _mm256_xor_si256(sum, _mm256_add_epi32(_mm256_srli_epi32(_mm256_permute2x128_si256(before, c, 0x21), 3), c));
    before = c;
  }
  return sum;
}

/* The next is read only on one way. */
__attribute__((noinline)) static v one_way(const u8 *p, int n) {
  v before = at(p), sum = _mm256_setzero_si256();
  for (int i = 1; i < n; i++) {
    v b1 = _mm256_add_epi8(before, before);
    if (p[i] & 1) {
      v c = at(p + 32 * i);
      sum = _mm256_sub_epi8(sum, _mm256_permute2x128_si256(b1, _mm256_add_epi8(c, c), 0x21));
      before = c;
    } else sum = _mm256_xor_si256(sum, _mm256_zextsi128_si256(_mm256_extracti128_si256(b1, 1)));
  }
  return sum;
}

#define ORDER(K) { v x = _mm256_permute2x128_si256(_mm256_add_epi8(a, b), _mm256_sub_epi8(a, b), K); \
  to(q, _mm256_shuffle_epi8(_mm256_xor_si256(x, a), _mm256_and_si256(_mm256_add_epi8(x, b), _mm256_set1_epi8(15)))); q += 32; }
__attribute__((noinline)) static void orders(const u8 *p, u8 *q) {
  v a = at(p), b = at(p + 32);
  ORDER(0x00) ORDER(0x01) ORDER(0x02) ORDER(0x03) ORDER(0x10) ORDER(0x11) ORDER(0x12) ORDER(0x13)
  ORDER(0x20) ORDER(0x21) ORDER(0x22) ORDER(0x23) ORDER(0x30) ORDER(0x31) ORDER(0x32) ORDER(0x33)
}

/* The high half goes round and is changed there, or comes round as it was. */
__attribute__((noinline)) static v stays(const u8 *p, int n) {
  v before = at(p), sum = before;
  for (int i = 1; i < n; i++) {
    v c = at(p + 32 * i);
    sum = _mm256_add_epi8(sum, _mm256_alignr_epi8(c, _mm256_permute2x128_si256(before, c, 0x21), 11));
    if (p[i] & 2) before = c;
    if (p[i] & 4) before = _mm256_add_epi8(before, sum);
  }
  return sum;
}

int main(void) {
  unsigned x = 1;
  for (unsigned i = 0; i < sizeof in; i++) { x = x * 1103515245 + 12345; in[i] = x >> 16; }
  for (int off = 0; off < 40; off += 13) {
    for (int n = 0; n < 40; n += 7) {
      v first = at(in + n), r[8] = {by1(in + off, n, first), by2(in + off, n, first), by3(in + off, n, first), by7(in + off, n, first),
                                    by15(in + off, n, first), called(in + off, n), one_way(in + off, n), stays(in + off, n)};
      mix(r, sizeof r);
      memset(out, 0, sizeof out); written(in + off, out, n); mix(out, sizeof out);
      memcpy(out, in, sizeof in); written(out + off, out + off, n); mix(out, sizeof out);
      written(out + off, out + off + 32, n); mix(out, sizeof out);
    }
    orders(in + off, out); mix(out, 512);
    printf("%d %016lx\n", off, hash);
  }
}
#else
#include <stdio.h>
int main(void) { puts("no vectors of 32 bytes here"); }
#endif
