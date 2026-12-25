// Words and floats taken out of vectors and put into others, by lane and through memory, and what one lane multiplies.
#include <stdio.h>
#include <string.h>
typedef unsigned u4 __attribute__((vector_size(16)));
typedef float f4 __attribute__((vector_size(16)));
typedef double d2 __attribute__((vector_size(16)));
#define APART __attribute__((noinline))
#define SAY(x) do { __typeof__(x) v_ = (x); unsigned c_[4]; memcpy(c_, &v_, 16); printf("%s: %08x %08x %08x %08x\n", #x, c_[0], c_[1], c_[2], c_[3]); } while (0)
#define FROM(name, A, i, B, j, C, k, D, l) \
  APART u4 name##_u(u4 x, u4 y, u4 z) { unsigned v[4] = {A[i], B[j], C[k], D[l]}; u4 r; memcpy(&r, v, 16); return r; } \
  APART f4 name##_f(f4 x, f4 y, f4 z) { f4 r = {A[i], B[j], C[k], D[l]}; return r; } \
  APART u4 name##_64(u4 x, u4 y, u4 z) { unsigned long long v[2] = {A[i] | (unsigned long long)B[j] << 32, C[k] | (unsigned long long)D[l] << 32}; u4 r; memcpy(&r, v, 16); return r; }
#define ALL(X) X(s0, x, 0, x, 0, x, 0, x, 0) X(s3, x, 3, x, 3, x, 3, x, 3) X(id, x, 0, x, 1, x, 2, x, 3) X(rev, x, 3, x, 2, x, 1, x, 0) \
  X(rot, x, 1, x, 2, x, 3, x, 0) X(swap, x, 1, x, 0, x, 3, x, 2) X(zl, x, 0, y, 0, x, 1, y, 1) X(zh, x, 2, y, 2, x, 3, y, 3) \
  X(ev, x, 0, x, 2, y, 0, y, 2) X(od, x, 1, x, 3, y, 1, y, 3) X(te, x, 0, y, 0, x, 2, y, 2) X(to, x, 1, y, 1, x, 3, y, 3) \
  X(mix, x, 1, y, 0, x, 2, y, 3) X(put, y, 0, x, 1, y, 2, y, 3) X(put2, x, 3, y, 1, y, 2, y, 3) X(lohi, x, 0, x, 1, y, 2, y, 3) \
  X(hilo, x, 2, x, 3, y, 0, y, 1) X(three, x, 0, y, 0, z, 0, x, 0) X(three2, x, 1, y, 2, z, 3, z, 1) X(three3, z, 2, y, 2, x, 1, z, 1) X(two2, x, 3, x, 1, y, 2, y, 0) X(dbl, x, 0, x, 1, x, 0, x, 1) X(tail, x, 3, y, 0, y, 1, y, 2)
ALL(FROM)

APART f4 of_floats(float a, float b, float c, float d) { f4 r = {a, b, c, d}; return r; }
APART f4 of_three(float a, float b, f4 c) { f4 r = {a, b, a, c[1]}; return r; }
APART f4 of_table(const float *t, const unsigned char *i) { float v[4] = {t[i[0]], t[i[1]], t[i[2]], t[i[3]]}; f4 r; memcpy(&r, v, 16); return r; }
APART f4 mixed(float a, unsigned b, f4 c) { unsigned v[4]; memcpy(v, &a, 4); v[1] = b; memcpy(v + 2, (float *)&c + 3, 4); v[3] = 5; f4 r; memcpy(&r, v, 16); return r; }
APART f4 lane_in(f4 x, float a, f4 y) { x[2] = a; x[0] = y[3]; return x; }
APART f4 by_lane(f4 x, f4 y) { f4 r = {y[2], y[2], y[2], y[2]}; return x * r; }
APART f4 by_lane_on(f4 x, f4 y, f4 z) { f4 r = {y[3], y[3], y[3], y[3]}, s = {y[1], y[1], y[1], y[1]}; return x * r + z * s - r; }
APART f4 by_one(f4 x, float k) { f4 r = {k, k, k, k}; return x * r + r; }
APART d2 by_two(d2 x, double k, d2 y) { d2 r = {k, k}, s = {y[1], y[1]}; return x * r + s * y; }
APART u4 above(f4 x, f4 y) { u4 m = (u4)(x > 0); u4 r = {m[1], m[1], m[1], m[1]}; return r & (u4)y; }
APART u4 either(u4 a, u4 b, u4 m) { return (a & m) | (b & ~m); }
APART u4 either2(u4 a, u4 b, u4 m) { u4 n = (~m & a) | (m & b); return n + m; }
APART f4 added(f4 x) { return x + 2.5f; }
APART f4 scaled(f4 x) { return x * 255.0f - 1e-10f; }
APART d2 halved(d2 x) { return x * 0.5 + 0.1; }
APART u4 repeated(u4 x) { return (x ^ 0x12345678u) + 0xffff0001u; }
APART float across(f4 x) { float v[4]; memcpy(v, &x, 16); return (v[0] + v[2]) + (v[1] + v[3]); }

int main(void) {
  u4 x = {0x3f812345, 0xc0a00001, 0x41234567, 0x3e000003}, y = {0x40490fdb, 0xbf123456, 0x42c80000, 0x3dcccccd}, z = {0x44000001, 0x45000002, 0xc6000003, 0x47000004};
#define TRY(name, ...) SAY(name##_u(x, y, z)); SAY(name##_f((f4)x, (f4)y, (f4)z)); SAY(name##_64(x, y, z));
  ALL(TRY)
  float t[256]; for (int i = 0; i < 256; i++) t[i] = i * 1.25f - 7;
  SAY(of_floats(1, -2, 3.5f, 1e9f)); SAY(of_three(7, 8, (f4)x)); SAY(of_table(t, (const unsigned char *)"q z!")); SAY(mixed(1.5f, 77, (f4)y)); SAY(lane_in((f4)x, 9, (f4)y));
  SAY(by_lane((f4)x, (f4)y)); SAY(by_lane_on((f4)x, (f4)y, (f4)z)); SAY(by_one((f4)x, 3)); SAY(by_two((d2){1.5, -7}, 3, (d2){2, 11}));
  SAY(above((f4)x, (f4)y)); SAY(either(x, y, z)); SAY(either2(x, y, z)); SAY(added((f4)x)); SAY(scaled((f4)x)); SAY(halved((d2){3, 1e300})); SAY(repeated(x));
  printf("%a\n", across((f4)x));
}
