/* What kind of number a real is, asked of each kind alone and of some together. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define EACH(X) X(1) X(2) X(4) X(8) X(16) X(32) X(64) X(128) X(256) X(512) X(3) X(96) X(516) X(264) X(144) X(504) X(507) X(1023) X(0)

#define KINDS(name, real, bits)                                        \
  __attribute__((noinline)) static uint32_t name(bits b) {             \
    real x;                                                            \
    uint32_t r = 0;                                                    \
    memcpy(&x, &b, sizeof x);                                          \
    EACH(ONE)                                                          \
    return r;                                                          \
  }
#define ONE(k) r = r << 1 | (__builtin_isfpclass(x, k) != 0);
KINDS(half, _Float16, uint16_t)
KINDS(single, float, uint32_t)
KINDS(real, double, uint64_t)

int main(void) {
  uint64_t sum = 0, at = 1;
  for (uint32_t b = 0; b < 65536; b++) sum = sum * 31 + half(b);
  printf("%016llx\n", (unsigned long long)sum);
  uint32_t s[] = {0, 1, 0x7FFFFF, 0x800000, 0x7F7FFFFF, 0x7F800000, 0x7F800001, 0x7FBFFFFF, 0x7FC00000, 0x7FFFFFFF};
  uint64_t d[] = {0, 1, 0xFFFFFFFFFFFFF, 0x10000000000000, 0x7FEFFFFFFFFFFFFF, 0x7FF0000000000000, 0x7FF0000000000001,
                  0x7FF7FFFFFFFFFFFF, 0x7FF8000000000000, 0x7FFFFFFFFFFFFFFF};
  for (int i = 0; i < 10; i++)
    printf("%05x %05x %05x %05x\n", single(s[i]), single(s[i] | 0x80000000u), real(d[i]), real(d[i] | 0x8000000000000000u));
  for (int i = 0; i < 100000; i++) {
    at = at * 6364136223846793005u + 1442695040888963407u;
    sum = sum * 31 + single(at >> 32) + real(at ^ at >> 13);
  }
  printf("%016llx\n", (unsigned long long)sum);
}
