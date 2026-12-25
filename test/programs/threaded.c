// An interpreter whose every operation goes on to the next itself, by a table of blocks: with bytes that
// name no operation of their own, blocks that share code, and few or many of them.
#include <stdio.h>
#define APART __attribute__((noinline))
APART long run(const unsigned char *code, long x) {
  static const void *const at[256] = {[0 ... 255] = &&unknown, [1] = &&add, [2] = &&sub, [3] = &&mul, [4] = &&dup, [5] = &&swap, [6] = &&loop, [7] = &&push, [8] = &&neg, [9] = &&end, [10] = &&add, [200] = &&drop};
  long s[16] = {x}; int n = 0; long unknowns = 0;
#define NEXT goto *at[*code++]
  NEXT;
add: s[n - 1] += s[n]; n--; NEXT;
sub: s[n - 1] -= s[n]; n--; NEXT;
mul: s[n - 1] *= s[n]; n--; NEXT;
dup: s[n + 1] = s[n]; n++; NEXT;
swap: { long t = s[n]; s[n] = s[n - 1]; s[n - 1] = t; } NEXT;
loop: if (--s[n] > 0) code -= *code; else { n--; code++; } NEXT;
push: s[++n] = *code++; NEXT;
neg: s[n] = -s[n]; NEXT;
drop: n--; NEXT;
unknown: unknowns++; NEXT;
end: return s[n] * 1000 + unknowns;
}
APART int few(const char *p) {
  static void *const at[] = {&&zero, &&one, &&two, &&three, &&four, &&stop};
  int sum = 0;
  goto *at[*p - '0'];
zero: sum += 1; p++; goto *at[*p - '0'];
one: sum *= 3; p++; goto *at[*p - '0'];
two: sum ^= 77; p++; goto *at[*p - '0'];
three: sum -= 5; p++; goto *at[*p - '0'];
four: sum += sum >> 2; p++; goto *at[*p - '0'];
stop: return sum;
}
APART int near(unsigned k) {
  switch (k) { case 3: return 10; case 4: return 7; case 5: return -1; case 6: return 88; case 7: return 1; case 8: puts("8"); return 2; case 9: puts("9"); return 5; default: __builtin_unreachable(); }
}
int main(void) {
  static const unsigned char p[] = {7, 50, 5, 7, 3, 3, 77, 7, 1, 1, 0, 5, 6, 12, 8, 4, 200, 7, 9, 10, 255, 9};
  static const unsigned char q[] = {4, 4, 3, 2, 8, 9};
  printf("%ld %ld %ld\n", run(p, 7), run(q, 12), run(q, -3));
  printf("%d %d\n", few("0012340123444210335"), few("5"));
  for (unsigned k = 3; k < 10; k++) printf("%d ", near(k));
  puts("");
}
