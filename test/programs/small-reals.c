// Reals of 16 bits: every one of them as a single and a double, and singles and doubles rounded to them, by the bits,
// near where one becomes the next, at the least and the greatest, and what is no number.
#include <stdio.h>
#include <string.h>
#define APART __attribute__((noinline))
#pragma STDC FP_CONTRACT OFF
typedef unsigned short u16; typedef unsigned u32; typedef unsigned long long u64;
APART static _Float16 of(u16 b) { _Float16 h; memcpy(&h, &b, 2); return h; }
APART static u16 bits(_Float16 h) { u16 b; memcpy(&b, &h, 2); return b; }
APART static float single(_Float16 h) { return h; }
APART static double both(_Float16 h) { return h; }
APART static _Float16 from_single(float x) { return x; }
APART static _Float16 from_double(double x) { return x; }
APART static _Float16 sum(_Float16 a, _Float16 b) { return a * b + a; }
APART static int less(_Float16 a, _Float16 b) { return a < b; }
APART static int whole(_Float16 a) { return (int)a; }
// The other of 16 bits, that is the first half of a single.
APART static __bf16 brain(u16 b) { __bf16 h; memcpy(&h, &b, 2); return h; }
APART static u16 brain_bits(__bf16 h) { u16 b; memcpy(&b, &h, 2); return b; }
APART static float brain_single(__bf16 h) { return h; }
APART static double brain_double(__bf16 h) { return h; }
APART static __bf16 brain_from_single(float x) { return x; }
APART static __bf16 brain_from_double(double x) { return x; }
APART static __bf16 brain_from_int(int x) { return x; }
APART static __bf16 brain_sum(__bf16 a, __bf16 b) { return a * b - a; }
APART static __bf16 brain_less(__bf16 a, __bf16 b) { return a < b ? -a : b; }
static void brains(void) {
  u64 all = 0; u32 back = 0, seed = 7;
  for (u32 k = 0; k < 65536; k++) {
    __bf16 h = brain((u16)k); float f = brain_single(h); double d = brain_double(h); u32 a; u64 b;
    if (f != f) { back += d != d; continue; }
    memcpy(&a, &f, 4); memcpy(&b, &d, 8);
    all = all * 1099511628211u + a; all = all * 1099511628211u + b;
    back += brain_bits(brain_from_single(f)) == k && brain_bits(brain_from_double(d)) == k;
    // Halfway to the next, and a little to either side: too little for a single to have.
    if ((k & 0x7fff) < 0x7f7f) for (int j = -1; j <= 1; j++) {
      double middle = (d + brain_double(brain((u16)(k + 1)))) / 2, near = middle * (1 + j * 0x1p-45);
      all = all * 31 + brain_bits(brain_from_double(near)); all = all * 31 + brain_bits(brain_from_single((float)(middle * (1 + j * 0x1p-20))));
    }
    seed = seed * 1664525u + 1013904223u;
    all = all * 31 + brain_bits(brain_from_int((int)seed >> (k & 31)));
    __bf16 s = brain_sum(h, brain((u16)(k ^ 0x155))), l = brain_less(h, brain((u16)(k * 7 & 0x7f7f)));
    if (brain_single(s) == brain_single(s)) all = all * 31 + brain_bits(s);
    all = all * 31 + brain_bits(l);
  }
  printf("%llx %u\n", all, back);
  printf("%x %x %x\n", brain_bits(brain_from_double(1e300)), brain_bits(brain_from_double(-1e-300)), brain_bits(brain_from_double(0x1.ffp127)));
}
int main(void) {
  brains();
  u64 all = 0; u32 back = 0;
  for (u32 k = 0; k < 65536; k++) {
    _Float16 h = of((u16)k); float f = single(h); double d = both(h); u32 a; u64 b;
    if (f != f) { back += d != d; continue; }
    memcpy(&a, &f, 4); memcpy(&b, &d, 8);
    all = all * 1099511628211u + a; all = all * 1099511628211u + b;
    back += bits(from_single(f)) == k && bits(from_double(d)) == k;
    if ((k & 0x7fff) < 0x7c00) for (int j = -1; j <= 1; j++) {
      double next = both(of((u16)(k + 1))), middle = next - next == 0 ? (d + next) / 2 : d * 1.00025;
      double near = middle * (1 + j * 0x1p-40); float close = (float)(middle * (1 + j * 0x1p-20));
      all = all * 31 + bits(from_double(near)); all = all * 31 + bits(from_single(close));
    }
    if ((k & 0x7fff) < 0x7000) all = all * 31 + bits(sum(h, of((u16)(k ^ 0x155)))) + less(h, of((u16)(k * 7 & 0x7bff))) + whole(h);
  }
  printf("%llx %u\n", all, back);
  printf("%x %x %x %x\n", bits(from_double(1e300)), bits(from_single(-1e30f)), bits(from_double(65519.99)), bits(from_double(65520)));
  return 0;
}
