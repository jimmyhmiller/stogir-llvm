/* Running means and sums of two columns, in one loop for rows that all count and in another for
   those a mask says. What one loop writes at some place of a struct is made like what the other
   does, but no vector may be made of values of both. */
#include <stdio.h>
#include <stdint.h>
struct sums { uint64_t n; double mean, sq; };
struct state { uint64_t n; double mx, my, c; struct sums x, y, u, v; };
static void add(struct sums *s, const double *v) {
  s->n++;
  double d = *v - s->mean, mean = s->mean + d / (double)s->n;
  s->mean = mean;
  s->sq += d * (*v - mean);
}
static void step(struct state *s, const double *x, const double *y) {
  s->n++;
  double n = (double)s->n, dx = *x - s->mx, mx = s->mx + dx / n, dy = *y - s->my, my = s->my + dy / n;
  double c = s->c + dx * (*y - my);
  s->mx = mx; s->my = my; s->c = c;
  add(&s->x, x);
  add(&s->y, y);
  add(&s->u, x);
  add(&s->v, y);
}
__attribute__((noinline)) void run(const double *x, const double *y, struct state **s, const uint32_t *a, const uint32_t *b, const uint32_t *c, const uint64_t *mask, long n) {
  if (mask) { for (long i = 0; i < n; i++) if (mask[a[i] >> 6] >> (a[i] & 63) & 1 && mask[b[i] >> 6] >> (b[i] & 63) & 1) step(s[c[i]], &x[a[i]], &y[b[i]]); }
  else { for (long i = 0; i < n; i++) step(s[c[i]], &x[a[i]], &y[b[i]]); }
}
int main(void) {
  double x[100], y[100]; uint32_t a[100], b[100], c[100]; uint64_t mask[2] = {0x5a5af0f012345678u, 0x9999999999u};
  struct state one[3] = {0}, *s[3] = {&one[0], &one[1], &one[2]};
  for (int i = 0; i < 100; i++) { x[i] = i * 0.5 - 7; y[i] = (i * 37 % 100) * 0.25; a[i] = i * 7 % 100; b[i] = i * 3 % 100; c[i] = i % 3; }
  run(x, y, s, a, b, c, 0, 100);
  run(x, y, s, a, b, c, mask, 100);
  for (int i = 0; i < 3; i++) printf("%lu %.10g %.10g %.10g %.10g %.10g\n", (unsigned long)one[i].n, one[i].mx, one[i].my, one[i].c, one[i].x.sq, one[i].y.sq);
}
