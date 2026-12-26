// Copies by sixteen, then by four, then by one, of every length: what is left for the
// later loops is known to be little.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

__attribute__((noinline)) static uint8_t *put(uint8_t *d, const uint8_t *s, uint64_t tag) {
  size_t n = tag >> 8;
  while (n >= 16) { memcpy(d, s, 16); d += 16; s += 16; n -= 16; }
  while (n >= 4) { memcpy(d, s, 4); d += 4; s += 4; n -= 4; }
  while (n) { *d++ = *s++; n--; }
  return d;
}

__attribute__((noinline)) static uint32_t sum(const uint32_t *p, unsigned n, unsigned step) {
  uint32_t r = 0;
  for (unsigned i = 0; i < (n & 3); i++) r += p[i] * step;
  for (unsigned i = n & 15; i > 11; i--) r ^= p[i];
  for (int i = 7; i >= (int)(n & 7) - 4; i -= 3) r = r * 31 + p[i + 4];
  for (int i = 0; i < 4; i++) r += p[i] ^ step;
  return r;
}

int main(void) {
  uint8_t from[100], to[120];
  uint32_t words[16];
  for (int i = 0; i < 100; i++) from[i] = i * 7 + 1;
  for (int i = 0; i < 16; i++) words[i] = i * 2654435761u;
  for (int n = 0; n < 80; n++) {
    memset(to, 0xEE, sizeof to);
    uint8_t *end = put(to + 3, from + n % 5, (uint64_t)n << 8 | 0x5A);
    uint32_t h = 0;
    for (int i = 0; i < 120; i++) h = h * 33 + to[i];
    printf("%d %td %08x %08x\n", n, end - to, h, sum(words, n, n * 3));
  }
}
