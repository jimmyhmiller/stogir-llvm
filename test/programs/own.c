// Variables of each thread's own, asked for once in a function however often they are named: in loops,
// across calls, where they are seldom wanted, and by two threads.
#include <pthread.h>
#include <stdio.h>
#define APART __attribute__((noinline))
__thread long a = 5;
static __thread struct { long x, y, z; int n[8]; } vm;
APART void out(void) { vm.x += 3; a ^= vm.x; }
APART long twice(void) { return a + vm.x; }
APART void loop(int k) { for (int i = 0; i < k; i++) { vm.x += i; vm.y ^= vm.x; vm.n[i & 7]++; } }
APART long rare(long q) { if (__builtin_expect(q > 100, 0)) return vm.z + q; return q; }
APART long across(void) { vm.x++; out(); vm.x++; return vm.x; }
APART long either(int k) { long *p = k & 1 ? &a : &vm.z; *p += k; for (int i = 0; i < 3; i++) if (k >> i & 1) out(); return *p + a; }
APART long *where(void) { return &vm.y; }
static void *work(void *with) {
  long *r = with;
  vm.z = r[0];
  for (int i = 0; i < 100; i++) { loop(i + (int)r[0]); r[1] += twice() + rare(i * 3) + across() + either(i); }
  r[2] = *where(); r[3] = vm.n[3]; r[4] = (long)where();
  return 0;
}
int main(void) {
  long r[3][5] = {{1}, {2}, {40}};
  pthread_t t[2];
  for (int k = 0; k < 2; k++) pthread_create(&t[k], 0, work, r[k]);
  for (int k = 0; k < 2; k++) pthread_join(t[k], 0);
  printf("%ld %ld\n", a, vm.x);
  work(r[2]);
  for (int k = 0; k < 3; k++) printf("%ld %ld %ld\n", r[k][1], r[k][2], r[k][3]);
  printf("%ld %ld %d\n", a, vm.x, r[2][4] == (long)&vm.y);
}
