/* Records of two and four floats that go by the word, in registers and through memory: worked on alike, each part
   otherwise, crossed over, with the word itself still wanted, and with parts that are no numbers. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef struct { float x, y; } two;
typedef struct { float x, y, z, w; } four;
#define ALONE __attribute__((noinline))
static inline two mul2(two a, two b) { return (two){a.x * b.x, a.y * b.y}; }
static inline two cross2(two a, two b) { return (two){a.y * b.x, a.x - b.y}; }
static inline four add4(four a, four b) { return (four){a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; }
static inline four mul4(four a, four b) { return (four){a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w}; }
static inline four less4(four a, four b) { return (four){a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z, a.w < b.w ? a.w : b.w}; }
ALONE void alike(two *r, const two *a, const two *b, const two *c) { *r = mul2(mul2(*a, *b), *c); }
ALONE void crossed(two *r, const two *a, const two *b, const two *c) { *r = cross2(mul2(*a, *b), cross2(*c, *a)); }
ALONE void many(four *r, const four *a, const four *b, const four *c, int n) { for (int i = 0; i < n; i++) r[i] = less4(add4(mul4(a[i], b[i]), c[i]), b[i]); }
ALONE uint64_t word_too(two *r, const two *a, const two *b) { two m = mul2(*a, *b); uint64_t w; memcpy(&w, &m, 8); *r = cross2(m, *a); return w; }
ALONE int64_t high_signed(const two *a, const two *b) { two m = mul2(*a, *b); int64_t w; memcpy(&w, &m, 8); return (w >> 32) + (int32_t)w; }
ALONE two swapped(two a) { return (two){a.y, a.x}; }
static unsigned bits(float f) { unsigned u; memcpy(&u, &f, 4); return f != f ? 0x7FC00000 : u; }
int main(void) {
  float v[24]; unsigned s = 12345;
  for (int round = 0; round < 200; round++) {
    for (int i = 0; i < 24; i++) { s = s * 1103515245 + 12345; v[i] = (float)(int)(s >> 8) / 4096.0f - 2000.0f; }
    if (round % 7 == 0) { unsigned odd[] = {0x7F800000, 0x80000000, 0x7FC00001, 1}; memcpy(v + round % 20, odd, 16); }
    two *t = (two *)v, r; four *f = (four *)v, q[2];
    alike(&r, t, t + 1, t + 2); printf("%08x %08x ", bits(r.x), bits(r.y));
    alike(t + 9, t + 9, t + 9, t + 8); printf("%08x %08x ", bits(t[9].x), bits(t[9].y));
    crossed(&r, t, t + 3, t + 5); printf("%08x %08x ", bits(r.x), bits(r.y));
    many(q, f, f + 2, f + 4, 2); for (int i = 0; i < 2; i++) printf("%08x %08x %08x %08x ", bits(q[i].x), bits(q[i].y), bits(q[i].z), bits(q[i].w));
    if (round % 7) { uint64_t w = word_too(&r, t + 1, t + 4); printf("%016lx %08x %08x %lx ", (unsigned long)w, bits(r.x), bits(r.y), (unsigned long)high_signed(t + 2, t + 6)); }
    r = swapped(t[7]); printf("%08x %08x\n", bits(r.x), bits(r.y));
  }
  return 0;
}
