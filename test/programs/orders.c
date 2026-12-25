// Lanes put in another order a byte at a time through memory, one value put in every lane, and lanes turned round.
#include <stdio.h>
#include <string.h>
typedef unsigned char b16 __attribute__((vector_size(16)));
typedef unsigned char b32 __attribute__((vector_size(32)));
typedef unsigned short h8 __attribute__((vector_size(16)));
typedef unsigned u4 __attribute__((vector_size(16)));
typedef unsigned u8 __attribute__((vector_size(32)));
typedef unsigned long long d2 __attribute__((vector_size(16)));
typedef float f4 __attribute__((vector_size(16)));
#define APART __attribute__((noinline))
#define SAY(x) do { __typeof__(x) v_ = (x); unsigned char c_[sizeof v_]; memcpy(c_, &v_, sizeof v_); printf("%s:", #x); for (unsigned i = 0; i < sizeof v_; i++) printf(" %02x", c_[i]); puts(""); } while (0)

#define ORDER(name, T, n, from) \
  APART T name(T x, T y) { unsigned char a[2 * n], b[n], t[n]; memcpy(a, &x, n); memcpy(a + n, &y, n); \
    for (int i = 0; i < n; i++) t[i] = a[(from) % (2 * n)]; \
    for (int i = 0; i < n; i++) b[i] = t[i]; T r; memcpy(&r, b, n); return r; }
ORDER(same, b16, 16, i)
ORDER(second, b16, 16, i + 16)
ORDER(across, b16, 16, i + 5)
ORDER(round32, b16, 16, i / 4 * 4 + (i + 1) % 4)
ORDER(halves32, b16, 16, i ^ 2)
ORDER(halves16, b16, 16, i ^ 1)
ORDER(back64, b16, 16, i ^ 7)
ORDER(words64, b16, 16, i ^ 4)
ORDER(words, b16, 16, (i / 4 * 3 + 2) % 4 * 4 + i % 4)
ORDER(evens, b16, 16, 2 * i)
ORDER(turns, b16, 16, i / 2 + i % 2 * 16)
ORDER(any, b16, 16, (7 * i + 3) % 16)
ORDER(any2, b16, 16, 11 * i + 3)
ORDER(round8, b32, 32, i / 4 * 4 + (i + 1) % 4)
ORDER(any8, b32, 32, (7 * i + 3) % 32)

// What was read before it is written over is what it was; and after, what was written.
APART b16 written_over(b16 x, b16 y) {
  unsigned char a[16], b[16];
  memcpy(a, &x, 16);
  for (int i = 0; i < 8; i++) b[i] = a[i ^ 3];
  memcpy(a, &y, 16);
  for (int i = 8; i < 16; i++) b[i] = a[i ^ 3];
  a[3] = 77;
  b[5] = a[3];
  b[6] = b[7];
  b16 r; memcpy(&r, b, 16); return r;
}
APART b16 let_out(b16 x, unsigned char *p) {
  unsigned char b[16];
  memcpy(p, &x, 16);
  for (int i = 0; i < 16; i++) { b[i] = p[15 - i]; if (i == 6) p[2] = 9; }
  b16 r; memcpy(&r, b, 16); return r;
}
APART u4 words_apart(u4 x, u4 y) { unsigned a[4] = {x[3], y[0], x[1], y[2]}; u4 r; memcpy(&r, a, 16); return r; }
APART d2 parts(u4 x) { unsigned long long k[2]; memcpy(k, &x, 16); d2 r = {(k[0] >> 32) | (k[1] << 32), k[0]}; return r; }

APART u4 every(unsigned k) { u4 r; r[0] = k; r[1] = k; r[2] = k; r[3] = k; return r; }
APART b16 every8(unsigned char k) { b16 r; for (int i = 0; i < 16; i++) r[i] = k; return r; }
APART h8 every16(unsigned short k) { h8 r; for (int i = 0; i < 8; i++) r[i] = k; return r; }
APART f4 everyf(float k) { f4 r; r[0] = k; r[1] = k; r[2] = k; r[3] = k; return r; }
APART u4 all_but(unsigned k, u4 r) { r[0] = k; r[1] = k; r[3] = k; return r; }
APART u4 one_of(u4 x) { u4 r; r[0] = x[2]; r[1] = x[2]; r[2] = x[2]; r[3] = x[2]; return r; }
APART f4 known(f4 x) { f4 r; r[0] = 2.5f; r[1] = 2.5f; r[2] = 2.5f; r[3] = 2.5f; return x * r; }
APART u8 wide(u8 x, unsigned k) { return x * k + 3; }

#define ROUND(name, T, w, k) APART T name(T x) { return (x >> k) | (x << (w - k)); } APART T name##i(T x, T y) { return (x << (w - k)) ^ (y >> k); }
ROUND(r8_4, b16, 8, 4) ROUND(r8_1, b16, 8, 1) ROUND(r16_8, h8, 16, 8) ROUND(r16_15, h8, 16, 15) ROUND(r32_16, u4, 32, 16) ROUND(r32_7, u4, 32, 7)
ROUND(r64_32, d2, 64, 32) ROUND(r64_1, d2, 64, 1) ROUND(r64_63, d2, 64, 63) ROUND(w32_16, u8, 32, 16) ROUND(w32_12, u8, 32, 12)
APART u4 not_round(u4 x) { return (x >> 7) | (x << 24); }
APART u4 twice(u4 x) { x = x << 3; x = x << 9; return x; }
APART u4 all_out(u4 x) { x = x >> 20; x = x >> 12; return x; }
APART u4 up_down(u4 x) { x = x << 20; x = x >> 12; return x; }

int main(void) {
  b16 x, y; b32 z, w; unsigned char room[16];
  for (int i = 0; i < 16; i++) { x[i] = 17 * i + 3; y[i] = 201 - 11 * i; }
  for (int i = 0; i < 32; i++) { z[i] = 7 * i + 3; w[i] = 250 - 5 * i; }
  SAY(same(x, y)); SAY(second(x, y)); SAY(across(x, y)); SAY(round32(x, y)); SAY(halves32(x, y)); SAY(halves16(x, y)); SAY(back64(x, y));
  SAY(words64(x, y)); SAY(words(x, y)); SAY(evens(x, y)); SAY(turns(x, y)); SAY(any(x, y)); SAY(any2(x, y)); SAY(round8(z, w)); SAY(any8(z, w));
  SAY(written_over(x, y)); SAY(let_out(x, room)); SAY(words_apart((u4)x, (u4)y)); SAY(parts((u4)x));
  SAY(every(0x81234567)); SAY(every8(0xfe)); SAY(every16(0xfedc)); SAY(everyf(-1.5f)); SAY(all_but(9, (u4)x)); SAY(one_of((u4)x)); SAY(known((f4){1, -2, 3, 1e9f})); SAY(wide((u8)z, 77));
#define BOTH(f, T) SAY(f((T)x)); SAY(f##i((T)x, (T)y))
  BOTH(r8_4, b16); BOTH(r8_1, b16); BOTH(r16_8, h8); BOTH(r16_15, h8); BOTH(r32_16, u4); BOTH(r32_7, u4); BOTH(r64_32, d2); BOTH(r64_1, d2); BOTH(r64_63, d2);
  SAY(w32_16((u8)z)); SAY(w32_16i((u8)z, (u8)w)); SAY(w32_12((u8)z)); SAY(w32_12i((u8)z, (u8)w));
  SAY(not_round((u4)x)); SAY(twice((u4)x)); SAY(all_out((u4)x)); SAY(up_down((u4)x));
}
