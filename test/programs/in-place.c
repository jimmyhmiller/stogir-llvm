#include <stdio.h>
#define AI static inline __attribute__((always_inline))
AI int twice(int a) { int two = a * 2;
  if (two > 6) printf("big %d\n", two);
  return two; }
AI int quad(int a) { return twice(twice(a)) + 1; }
int main(int c, char **v) { int r = 0;
  for (int i = 0; i < 4; i++)
    r += quad(i);
  printf("%d\n", r); return 0; }
