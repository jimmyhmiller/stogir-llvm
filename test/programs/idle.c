// Loops that do nothing but come to an end, by steps of any size or along a list, and one that is left by what it calls.
#include <stdio.h>
#include <stdlib.h>
struct v { int *b, *e, *c; };
void clear(struct v *v) { int *e = v->e; while (e != v->b) { --e; } v->e = v->b; }
unsigned long count(unsigned long n) { unsigned long k = 0; for (unsigned long i = 0; i < n; i++) k++; return n; }
int last(int n) { int i; for (i = 0; i < n; i++); return i; }
int chain(struct v *v, int k) { int s = 0; for (int i = 0; i < k; i++) { s += i * i; } (void)s; return k; }
struct n { struct n *next; }; int list(struct n *x) { while (x) x = x->next; return 3; }
void nest(int n, int m) { for (int i = 0; i < n; i++) for (int j = 0; j < m; j++); }
static int left = 5;
__attribute__((noinline)) static void step(void) { if (--left == 0) { puts("left"); exit(0); } }
__attribute__((noinline)) static void on(int c) { while (1) { if (c == 3) break; step(); } }
int main() {
    int a[10]; struct v v = {a, a + 10, a + 10}; clear(&v);
    struct n c = {0}, b = {&c}, d = {&b};
    printf("%d %lu %d %d %d %d\n", v.e == a, count(77), last(9), last(-4), chain(&v, 6), list(&d));
    nest(5, 6); on(3); puts("on"); on(4); puts("never");
}
