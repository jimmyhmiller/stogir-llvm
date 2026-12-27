/* Records that are to lie at a multiple of 64, passed as copies: to a function that is put in place of its call and to one
   that is not, changed there and not here, and looked at for where they are. */
#include <stdio.h>
#include <stdint.h>
typedef struct { _Alignas(64) int x[10]; } big;
typedef struct { _Alignas(32) long x[5]; } less;
static inline __attribute__((always_inline)) long summed(big b) { long s = 0; for (int i = 0; i < 10; i++) s = s * 3 + b.x[i]; b.x[2] = 7; return s + b.x[2]; }
static inline __attribute__((always_inline)) long of_both(less a, big b, int k);
static inline __attribute__((always_inline)) int off(big b) { volatile uintptr_t at = (uintptr_t)&b; return at % 64; }
__attribute__((noinline)) static int off_there(less a, big b) { volatile uintptr_t at = (uintptr_t)&b, to = (uintptr_t)&a; return at % 64 + to % 32; }
static inline long of_both(less a, big b, int k) { a.x[k & 3] += b.x[k]; b.x[k] = 1; return a.x[0] + 5 * a.x[1] + 25 * a.x[2] + 125 * a.x[3] + a.x[4] + b.x[k]; }
int main(void) {
  big b; less a;
  for (int i = 0; i < 10; i++) b.x[i] = i * i - 5;
  for (int i = 0; i < 5; i++) a.x[i] = 1000 * i + 3;
  for (int k = 0; k < 6; k++) {
    printf("%ld %ld %d %d\n", summed(b), of_both(a, b, k), off(b), off_there(a, b));
    b.x[k] += k; a.x[k % 5] -= k;
  }
  return 0;
}
