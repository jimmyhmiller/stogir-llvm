// Jumps to labels by tables of them: one that says it is never written, one that is
// not, one that is, one with the same label many times over, and one of numbers.
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static int64_t constant(const uint8_t *p, int64_t x) {
  static const void *const to[] = {&&stop, &&up, &&down, &&twice, &&half, &&flip, &&up};
  goto *to[*p++];
up: x += 3; goto *to[*p++];
down: x -= 1; goto *to[*p++];
twice: x *= 2; goto *to[*p++];
half: x /= 2; goto *to[*p++];
flip: x = ~x; goto *to[*p++];
stop: return x;
}

__attribute__((noinline)) static int64_t unwritten(const uint8_t *p, int64_t x) {
  static void *to[] = {&&stop, &&up, &&down, &&twice, &&half, &&flip, &&down};
  goto *to[*p++];
up: x += 5; goto *to[*p++];
down: x -= 7; goto *to[*p++];
twice: x *= 3; goto *to[*p++];
half: x /= 3; goto *to[*p++];
flip: x ^= 0x55; goto *to[*p++];
stop: return x;
}

__attribute__((noinline)) static int64_t written(const uint8_t *p, int64_t x, int swap) {
  static void *to[] = {&&stop, &&up, &&down, &&twice, &&half, &&flip, &&up};
  if (swap) { void *t = to[1]; to[1] = to[2]; to[2] = t; }
  goto *to[*p++];
up: x += 11; goto *to[*p++];
down: x -= 13; goto *to[*p++];
twice: x *= 2; goto *to[*p++];
half: x /= 2; goto *to[*p++];
flip: x = -x; goto *to[*p++];
stop: return x;
}

__attribute__((noinline)) static int64_t filled(const uint8_t *p, int64_t x) {
  static const void *const to[256] = {[0 ... 255] = &&other, [0] = &&stop, [1] = &&up, [40] = &&down, [200] = &&twice};
next:
  goto *to[*p++];
up: x += 1; goto next;
down: x -= 2; goto next;
twice: x *= 2; goto next;
other: x ^= p[-1]; goto next;
stop: return x;
}

__attribute__((noinline)) static int kind(uint8_t c, int x) {
  static const uint8_t kinds[16] = {9, 3, 0, 1, 2, 4, 4, 1, 0, 3, 2, 77, 5, 5, 1, 0};
  switch (kinds[c & 15]) {
  case 0: return x + 1;
  case 1: return x * 3;
  case 2: return x - c;
  case 3: return x ^ c;
  case 4: return -x;
  case 5: return x / 2;
  default: return 1000 - x;
  }
}

// Put in place of its one call, where the first of the jumps is known.
static int64_t once(const uint32_t *p, int64_t x) {
  static const void *const to[256] = {&&stop, &&up, &&down, &&twice, &&half, &&flip};
  goto *to[(uint8_t)*p++];
up: x += 3; goto *to[(uint8_t)*p++];
down: x -= 1; goto *to[(uint8_t)*p++];
twice: x *= 2; goto *to[(uint8_t)*p++];
half: x /= 2; goto *to[(uint8_t)*p++];
flip: x = ~x; goto *to[(uint8_t)*p++];
stop: return x;
}

int main(int n, char **arguments) {
  uint32_t few[] = {1, 2, 0x103, 4, 5, 3, 3, 1, 0};
  few[1] = 1 + n;
  printf("%lld\n", (long long)once(few, n));
  uint8_t code[201], wide[201];
  uint32_t r = 7;
  for (int k = 0; k < 20; k++) {
    for (int i = 0; i < 200; i++) {
      r = r * 1103515245 + 12345;
      code[i] = 1 + (r >> 16) % 6;
      wide[i] = 1 + (r >> 18) % 255;
      if (i % 3 == 0) wide[i] = (uint8_t[]){1, 40, 200}[(r >> 12) % 3];
    }
    code[60 + k] = 0;
    wide[200 - k] = 0;
    int x = k;
    for (int i = 0; i < 100; i++) x = kind(wide[i], x) % 100000;
    printf("%lld %lld %lld %lld %d\n", (long long)constant(code, k), (long long)unwritten(code, k),
           (long long)written(code, k, k == 5 || k == 9), (long long)filled(wide, k), x);
  }
}
