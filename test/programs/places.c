// Assembly with operands in memory: one written, one read, one both, a value that has no address, a word past another,
// and all of it beside code that keeps the same variables in registers.
#include <stdio.h>
#include <stdint.h>
typedef struct { int64_t a, b; } Two;
#if defined(__x86_64__)
#define PUT(to, x) __asm__("movq %1, %0" : "=m"(to) : "r"(x))
#define TAKE(x, from) __asm__("movq %1, %0" : "=r"(x) : "m"(from))
#define MORE(at, n) __asm__ volatile("lock; addq %1, %0" : "+m"(at) : "r"(n) : "cc")
#define SECOND(x, two) __asm__("movq %H1, %0" : "=r"(x) : "m"(two))
#define SMALL(to, x) __asm__("movb %b1, %0" : "=m"(to) : "q"(x))
#else
#define PUT(to, x) __asm__("str %1, %0" : "=m"(to) : "r"(x))
#define TAKE(x, from) __asm__("ldr %0, %1" : "=r"(x) : "m"(from))
#define MORE(at, n) do { int64_t t_; int f_; __asm__ volatile("1: ldxr %0, %2\n\tadd %0, %0, %3\n\tstxr %w1, %0, %2\n\tcbnz %w1, 1b" : "=&r"(t_), "=&r"(f_), "+Q"(at) : "r"(n) : "cc", "memory"); } while (0)
#define SECOND(x, two) __asm__("ldp xzr, %0, %1" : "=r"(x) : "m"(two))
#define SMALL(to, x) __asm__("strb %w1, %0" : "=m"(to) : "r"(x))
#endif
__attribute__((noinline)) static int64_t through(int64_t *p, int64_t n) {
  int64_t x = 0, y = 0, sum = 0;
  for (int64_t i = 0; i < n; i++) { PUT(p[i], i * i); TAKE(x, p[i]); MORE(p[i], (int64_t)3); sum += x + p[i]; PUT(y, sum); sum = y - 1; }
  return sum;
}
__attribute__((noinline)) static int64_t given(int64_t n) { int64_t x; TAKE(x, n); return x + 1; }
int main(void) {
  int64_t all[9]; Two two = {5, 6}; int64_t x; char letter = 'a';
  printf("%lld\n", (long long)through(all, 9)); for (int i = 0; i < 9; i++) printf("%lld ", (long long)all[i]);
  SECOND(x, two); SMALL(letter, 'z'); printf("\n%lld %lld %c\n", (long long)x, (long long)given(41), letter);
  return 0;
}
