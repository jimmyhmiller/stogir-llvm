// arm64's own extremes of integers, and products doubled and halved, by a lane of
// another too: of whole registers and of halves, of each size there is.
#include <stdint.h>
#include <stdio.h>

#ifdef __aarch64__
#include <arm_neon.h>

static void show(const char *name, const void *p, int n) {
  printf("%s", name);
  for (int i = 0; i < n; i++) printf(" %02x", ((const uint8_t *)p)[i]);
  puts("");
}

#define EXTREMES(q, t, s, n)                                                      \
  __attribute__((noinline)) static void ext##q##_##s(const void *a, const void *b) { \
    t x = vld1##q##_##s(a), y = vld1##q##_##s(b), r;                              \
    r = vmax##q##_##s(x, y); show("max" #q "_" #s, &r, n);                        \
    r = vmin##q##_##s(x, y); show("min" #q "_" #s, &r, n);                        \
  }
EXTREMES(q, int8x16_t, s8, 16) EXTREMES(q, uint8x16_t, u8, 16) EXTREMES(q, int16x8_t, s16, 16)
EXTREMES(q, uint16x8_t, u16, 16) EXTREMES(q, int32x4_t, s32, 16) EXTREMES(q, uint32x4_t, u32, 16)
EXTREMES(, int8x8_t, s8, 8) EXTREMES(, uint8x8_t, u8, 8) EXTREMES(, int16x4_t, s16, 8)
EXTREMES(, uint16x4_t, u16, 8) EXTREMES(, int32x2_t, s32, 8) EXTREMES(, uint32x2_t, u32, 8)

#define DOUBLED(q, t, s, h, w, last, lastq, n)                                    \
  __attribute__((noinline)) static void dbl##q##_##s(const void *a, const void *b) { \
    t x = vld1##q##_##s(a), r; h y = vld1_##s(b); w z = vld1q_##s(b);             \
    r = vqdmulh##q##_lane_##s(x, y, 0); show("d0" #q "_" #s, &r, n);              \
    r = vqdmulh##q##_lane_##s(x, y, last); show("dl" #q "_" #s, &r, n);           \
    r = vqdmulh##q##_laneq_##s(x, z, lastq); show("dq" #q "_" #s, &r, n);         \
    r = vqrdmulh##q##_lane_##s(x, y, last); show("rl" #q "_" #s, &r, n);          \
    r = vqrdmulh##q##_laneq_##s(x, z, lastq); show("rq" #q "_" #s, &r, n);        \
    r = vqrdmulh##q##_n_##s(x, vget_lane_##s(y, 1)); show("rn" #q "_" #s, &r, n); \
  }
DOUBLED(q, int16x8_t, s16, int16x4_t, int16x8_t, 3, 7, 16)
DOUBLED(q, int32x4_t, s32, int32x2_t, int32x4_t, 1, 3, 16)
DOUBLED(, int16x4_t, s16, int16x4_t, int16x8_t, 3, 6, 8)
DOUBLED(, int32x2_t, s32, int32x2_t, int32x4_t, 1, 2, 8)

int main(void) {
  uint8_t a[16], b[16];
  uint32_t x = 12345;
  for (int k = 0; k < 6; k++) {
    for (int i = 0; i < 16; i++) {
      x = x * 1103515245 + 12345; a[i] = x >> 16;
      x = x * 1103515245 + 12345; b[i] = x >> 16;
      // The least there is, twice: what does not fit is the most there is.
      if (k == 5) a[i] = b[i] = i % 2 ? 0x80 : 0;
    }
    extq_s8(a, b); extq_u8(a, b); extq_s16(a, b); extq_u16(a, b); extq_s32(a, b); extq_u32(a, b);
    ext_s8(a, b); ext_u8(a, b); ext_s16(a, b); ext_u16(a, b); ext_s32(a, b); ext_u32(a, b);
    dblq_s16(a, b); dblq_s32(a, b); dbl_s16(a, b); dbl_s32(a, b);
  }
}
#else
int main(void) { puts("not arm64"); }
#endif
