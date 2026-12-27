/* What x86-64 has a name for in vectors, up to AVX2: each operation on numbers of every kind, its result all that is said. */
#include <stdio.h>
#if defined(__AVX2__)
#include <immintrin.h>
#include <string.h>
typedef __m128i h; typedef __m256i v; typedef __m256 f; typedef __m256d d;
static unsigned long hash = 1469598103934665603ul, seed = 1;
static unsigned next(void) { seed = seed * 6364136223846793005ul + 1442695040888963407ul; return seed >> 33; }
static void mix(const char *name, const void *p, int n) {
  const unsigned char *b = p;
  for (int i = 0; i < n; i++) hash = (hash ^ b[i]) * 1099511628211ul;
  static const char *last; static int times;
  if (last == name && ++times < 40) return;
  last = name; times = 0; printf("%s %016lx\n", name, hash);
}
#define SAY(NAME, X) do { __typeof__(X) r = (X); mix(NAME, &r, sizeof r); } while (0)
#define V2(N) SAY(#N, _mm256_##N(a, b)); SAY("half " #N, _mm_##N(_mm256_castsi256_si128(a), _mm256_castsi256_si128(b)));
#define F2(N) SAY(#N, _mm256_##N##_ps(x, y)); SAY("double " #N, _mm256_##N##_pd(p, q)); \
  SAY("half " #N, _mm_##N##_ps(_mm256_castps256_ps128(x), _mm256_castps256_ps128(y))); SAY("half double " #N, _mm_##N##_pd(_mm256_castpd256_pd128(p), _mm256_castpd256_pd128(q)));
#define SHIFT(N, K) SAY(#N #K, _mm256_##N(a, K)); SAY("half " #N #K, _mm_##N(_mm256_castsi256_si128(a), K));
#define SHIFTS(N) SHIFT(N, 0) SHIFT(N, 1) SHIFT(N, 7) SHIFT(N, 15) SHIFT(N, 16) SHIFT(N, 31) SHIFT(N, 40) SHIFT(N, 63) SHIFT(N, 64) SHIFT(N, 200) SHIFT(N, k)
#define GATHER(S) SAY("gather d" #S, _mm256_mask_i32gather_epi32(a, (const int *)room, at, b, S)); SAY("gather ps" #S, _mm256_mask_i32gather_ps(x, (const float *)room, at, y, S)); \
  SAY("gather q" #S, _mm256_mask_i64gather_epi64(a, (const long long *)room, far, b, S)); SAY("gather pd" #S, _mm256_mask_i64gather_pd(p, (const double *)room, far, q, S)); \
  SAY("half gather" #S, _mm_mask_i32gather_epi32(_mm256_castsi256_si128(a), (const int *)room, _mm256_castsi256_si128(at), _mm256_castsi256_si128(b), S)); \
  SAY("all gather" #S, _mm256_i32gather_epi32((const int *)room, at, S));
__attribute__((noinline, target("avx2,fma"))) static void each(v a, v b, f x, f y, d p, d q, int k, const char *room) {
  V2(packs_epi16) V2(packs_epi32) V2(packus_epi16) V2(packus_epi32) V2(avg_epu8) V2(avg_epu16) V2(mulhi_epi16) V2(mulhi_epu16)
  V2(hadd_epi16) V2(hadd_epi32) V2(hadds_epi16) V2(hsub_epi16) V2(hsub_epi32) V2(hsubs_epi16)
  SHIFTS(slli_epi16) SHIFTS(slli_epi32) SHIFTS(slli_epi64) SHIFTS(srli_epi16) SHIFTS(srli_epi32) SHIFTS(srli_epi64) SHIFTS(srai_epi16) SHIFTS(srai_epi32)
  v few = _mm256_and_si256(b, _mm256_set1_epi32(63)), some = _mm256_and_si256(b, _mm256_set1_epi64x(127));
  SAY("sllv", _mm256_sllv_epi32(a, few)); SAY("srlv", _mm256_srlv_epi32(a, few)); SAY("srav", _mm256_srav_epi32(a, few)); SAY("sllv q", _mm256_sllv_epi64(a, some)); SAY("srlv q", _mm256_srlv_epi64(a, some));
  SAY("half sllv", _mm_sllv_epi32(_mm256_castsi256_si128(a), _mm256_castsi256_si128(few))); SAY("half srav", _mm_srav_epi32(_mm256_castsi256_si128(a), _mm256_castsi256_si128(b)));
  F2(hadd) F2(hsub) F2(addsub)
  SAY("fmaddsub", _mm256_fmaddsub_ps(x, y, x)); SAY("fmaddsub pd", _mm256_fmaddsub_pd(p, q, p)); SAY("fmsubadd", _mm256_fmsubadd_ps(x, y, y)); SAY("half fmaddsub", _mm_fmaddsub_pd(_mm256_castpd256_pd128(p), _mm256_castpd256_pd128(q), _mm256_castpd256_pd128(p)));
  SAY("pd to ps", _mm256_cvtpd_ps(p)); SAY("half pd to ps", _mm_cvtpd_ps(_mm256_castpd256_pd128(p)));
  SAY("blendv", _mm256_blendv_epi8(a, b, _mm256_xor_si256(a, b))); SAY("blendv ps", _mm256_blendv_ps(x, y, _mm256_castsi256_ps(b))); SAY("blendv pd", _mm256_blendv_pd(p, q, _mm256_castsi256_pd(a)));
  SAY("half blendv", _mm_blendv_epi8(_mm256_castsi256_si128(a), _mm256_castsi256_si128(b), _mm256_extracti128_si256(a, 1))); SAY("half blendv ps", _mm_blendv_ps(_mm256_castps256_ps128(x), _mm256_castps256_ps128(y), _mm256_castps256_ps128(y)));
  SAY("movemask", _mm256_movemask_epi8(a)); SAY("movemask ps", _mm256_movemask_ps(_mm256_castsi256_ps(b))); SAY("movemask pd", _mm256_movemask_pd(_mm256_castsi256_pd(a)));
  SAY("half movemask", _mm_movemask_epi8(_mm256_castsi256_si128(b))); SAY("half movemask ps", _mm_movemask_ps(_mm256_castsi256_ps(a) [0] > 0 ? _mm256_castps256_ps128(x) : _mm256_castps256_ps128(y))); SAY("half movemask pd", _mm_movemask_pd(_mm256_castpd256_pd128(q)));
  v part = _mm256_and_si256(a, b), none = _mm256_setzero_si256();
  SAY("testz", _mm256_testz_si256(a, b) * 4 + _mm256_testz_si256(_mm256_andnot_si256(a, b), a) * 2 + _mm256_testz_si256(none, a));
  SAY("testc", _mm256_testc_si256(a, b) * 4 + _mm256_testc_si256(a, part) * 2 + _mm256_testc_si256(none, a));
  SAY("half testz", _mm_testz_si128(_mm256_castsi256_si128(a), _mm256_castsi256_si128(b)) + 2 * _mm_testc_si128(_mm256_castsi256_si128(a), _mm256_castsi256_si128(part)));
  SAY("permute", _mm256_permutevar8x32_epi32(a, b)); SAY("permute ps", _mm256_permutevar8x32_ps(x, a)); SAY("turned", _mm256_permutevar8x32_ps(x, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0)));
  v at = _mm256_and_si256(a, _mm256_set1_epi32(31)), far = _mm256_and_si256(a, _mm256_set1_epi64x(31));
  GATHER(1) GATHER(2) GATHER(4) GATHER(8)
  SAY("maskload", _mm256_maskload_epi32((const int *)room, a)); SAY("maskload q", _mm256_maskload_epi64((const long long *)(room + 8), b)); SAY("maskload ps", _mm256_maskload_ps((const float *)(room + 3), b)); SAY("half maskload", _mm_maskload_pd((const double *)room, _mm256_castsi256_si128(a)));
  char to[72]; memset(to, k, sizeof to);
  _mm256_maskstore_epi32((int *)to, a, b); _mm256_maskstore_pd((double *)(to + 33), b, p); mix("maskstore", to, sizeof to);
  _mm_maskstore_epi64((long long *)to, _mm256_castsi256_si128(b), _mm256_castsi256_si128(a)); _mm_maskstore_ps((float *)(to + 40), _mm256_castsi256_si128(a), _mm256_castps256_ps128(x)); mix("half maskstore", to, sizeof to);
}
/* All 256 functions of three bits, and those of 64 bytes, where there are such registers. */
#define F1(N) mix("three", (__m512i[]){_mm512_ternarylogic_epi32(x, y, z, N)}, 64);
#define F4(N) F1(N) F1(N + 1) F1(N + 2) F1(N + 3)
#define F16(N) F4(N) F4(N + 4) F4(N + 8) F4(N + 12)
#define F64(N) F16(N) F16(N + 16) F16(N + 32) F16(N + 48)
#define W2(N) mix("wide " #N, (__m512i[]){_mm512_##N(x, y)}, 64);
__attribute__((noinline, target("avx512f,avx512bw,avx512vl"))) static void wide(const void *p) {
  __m512i x = _mm512_loadu_si512(p), y = _mm512_loadu_si512((const char *)p + 64), z = _mm512_loadu_si512((const char *)p + 128);
  F64(0) F64(64) F64(128) F64(192)
  W2(packs_epi16) W2(packus_epi32) W2(avg_epu8) W2(mulhi_epi16) W2(shuffle_epi8) W2(madd_epi16) W2(maddubs_epi16) W2(sad_epu8) W2(sllv_epi32) W2(srlv_epi64)
  mix("wide shift", (__m512i[]){_mm512_slli_epi16(x, 3), _mm512_srai_epi32(y, 9), _mm512_srli_epi64(z, 50)}, 192);
}
__attribute__((noinline, target("avx2,fma"))) static void sums(f x, f y, d p, d q) {
  SAY("fma", _mm256_fmadd_ps(x, y, x)); SAY("fma pd", _mm256_fmsub_pd(p, q, q)); SAY("fnma", _mm256_fnmadd_ps(x, y, y));
  SAY("half fma", _mm_fnmsub_pd(_mm256_castpd256_pd128(p), _mm256_castpd256_pd128(q), _mm256_castpd256_pd128(p)));
}
int main(void) {
  unsigned n[8 * 6]; char room[512];
  for (int i = 0; i < 512; i++) room[i] = next();
  for (int t = 0; t < 40; t++) {
    for (int i = 0; i < 48; i++) n[i] = next() ^ next() << 16;
    if (t % 4 == 1) for (int i = 0; i < 16; i++) n[i] = (int)n[i] >> 20;
    float r[16]; double g[8];
    for (int i = 0; i < 16; i++) r[i] = (int)n[16 + i] / 65536.0f;
    for (int i = 0; i < 8; i++) g[i] = (int)n[32 + i] / 1024.0;
    each(_mm256_loadu_si256((v *)n), _mm256_loadu_si256((v *)(n + 8)), _mm256_loadu_ps(r), _mm256_loadu_ps(r + 8), _mm256_loadu_pd(g), _mm256_loadu_pd(g + 4), t * 2 - (t == 39) * 100, room);
    sums(_mm256_loadu_ps(r), _mm256_loadu_ps(r + 8), _mm256_loadu_pd(g), _mm256_loadu_pd(g + 4));
    if (__builtin_cpu_supports("avx512bw") && __builtin_cpu_supports("avx512vl")) wide(n);
  }
  printf("%016lx\n", hash);
}
#else
int main(void) { puts("no such vectors here"); }
#endif
