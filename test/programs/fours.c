// Structures of a few numbers, handed about whole and worked on one by one: compared, chosen between, copied, joined
// where ways meet and carried round loops.
#include <math.h>
#include <stdio.h>
#include <string.h>
#define APART __attribute__((noinline))
static unsigned mixed = 2166136261u;
static void mix(const void *p, int n) { const unsigned char *b = p; for (int i = 0; i < n; i++) mixed = (mixed ^ b[i]) * 16777619u; }
static void say(const char *what) { printf("%s %08x\n", what, mixed); mixed = 2166136261u; }

#define FOUR(N, T, M) \
  typedef struct { T x, y, z, w; } N; typedef struct { M x, y, z, w; } N##m; \
  static N N##_add(N a, N b) { return (N){a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; } \
  static N N##_mul(N a, N b) { return (N){a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w}; } \
  static N N##_sub(N a, N b) { return (N){a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w}; } \
  static N N##_pick(N a, N b, N m) { N r; r.x = m.x != 0 ? b.x : a.x; r.y = m.y != 0 ? b.y : a.y; r.z = m.z != 0 ? b.z : a.z; r.w = m.w != 0 ? b.w : a.w; return r; } \
  static N N##_unless(N a, N b, N m) { N r; r.x = m.x == 0 ? b.x : a.x; r.y = m.y == 0 ? b.y : a.y; r.z = m.z == 0 ? b.z : a.z; r.w = m.w == 0 ? b.w : a.w; return r; } \
  static N N##_and(N a, N b) { return (N){a.x != 0 && b.x != 0, a.y != 0 && b.y != 0, a.z != 0 && b.z != 0, a.w != 0 && b.w != 0}; } \
  static N N##_or(N a, N b) { return (N){a.x != 0 || b.x != 0, a.y != 0 || b.y != 0, a.z != 0 || b.z != 0, a.w != 0 || b.w != 0}; } \
  ORDER(N, T, lt, <) ORDER(N, T, le, <=) ORDER(N, T, gt, >) ORDER(N, T, ge, >=) ORDER(N, T, eq, ==) ORDER(N, T, ne, !=) \
  APART void N##_both(N *o, const N *a, const N *b, const N *c) { N m = N##_and(N##_lt_(*a, *b), N##_ge_(*b, *c)); *o = N##_pick(*a, N##_mul(*b, *c), m); } \
  APART void N##_any(N *o, const N *a, const N *b, const N *c) { N m = N##_or(N##_eq_(*a, *b), N##_gt_(*b, *c)); *o = N##_unless(*a, *c, m); } \
  APART void N##_sum(N *o, const N *a, const N *b, int n) { N s = *o; for (int i = 0; i < n; i++) s = N##_add(s, N##_mul(a[i], b[i])); *o = s; } \
  APART void N##_most(N *o, const N *a, int n) { N s = a[0]; for (int i = 1; i < n; i++) s = N##_pick(s, a[i], N##_gt_(a[i], s)); *o = s; } \
  APART void N##_way(N *o, const N *a, const N *b, int k) { N r = *a; if (k & 1) r = N##_add(r, *b); else if (k & 2) r = N##_sub(*b, r); else r.y = 3; if (k & 4) r.w = r.x; *o = r; } \
  APART N N##_turn(N a, int k) { N r = a; while (k-- > 0) { N t = r; r.x = t.y; r.y = t.z; r.z = t.w; r.w = t.x + 1; } return r; } \
  APART void N##_over(N *p) { p[1] = N##_add(p[0], p[1]); p[2] = N##_mul(p[1], p[0]); N t = p[3]; p[3] = p[0]; p[0] = t; } \
  APART void N##_some(N *o, const N *a) { N r = {0}; r.x = a->x; r.z = a->w; N q = r; q.y = r.z * 2; *o = q; } \
  APART T N##_one(const N *a, const N *b, N *o) { N r = N##_mul(*a, *b); *o = r; return r.y; }
#define ORDER(N, T, name, op) \
  static N N##_##name##_(N a, N b) { N r; r.x = a.x op b.x ? 1 : 0; r.y = a.y op b.y ? 1 : 0; r.z = a.z op b.z ? 1 : 0; r.w = a.w op b.w ? 1 : 0; return r; } \
  APART void N##_##name(N *o, const N *a, const N *b, const N *c) { *o = N##_pick(*a, *c, N##_##name##_(*a, *b)); } \
  APART void N##_not_##name(N *o, const N *a, const N *b) { o->x = !(a->x op b->x) ? a->x : b->x; o->y = !(a->y op b->y) ? a->y : b->y; o->z = !(a->z op b->z) ? a->z : b->z; o->w = !(a->w op b->w) ? a->w : b->w; }
FOUR(F, float, int) FOUR(D, double, long) FOUR(I, int, int) FOUR(U, unsigned, int) FOUR(S, short, short) FOUR(B, unsigned char, char)

// Two floats that are a word to others, and a word that is two floats.
typedef struct { float x, y; } P;
typedef union { P p; unsigned long w; struct { int a, b; } i; } W;
APART unsigned long word(P a, P b) { W w; w.p.x = a.x + b.y; w.p.y = a.y - b.x; return w.w; }
APART P back(unsigned long k) { W w; w.w = k * 3; P r = w.p; r.x = -r.x; return r; }
APART void swap(P *a, P *b) { P t = *a; *a = *b; *b = t; }
APART float halves(const W *w) { W v = *w; return v.p.x * (float)(v.i.b & 255); }
APART void pairs(P *o, const P *a, const P *b, float s) { for (int i = 0; i < 3; i++) { P d = {b[i].x - a[i].x, b[i].y - a[i].y}; P e = d; e.x *= s; o[i] = e.x < e.y ? d : e; } }

int main(void) {
#define RUN(N, T, ...) { static const T from[] = {__VA_ARGS__}; enum { K = sizeof from / sizeof *from }; N v[40], o; \
    for (int i = 0; i < 160; i++) ((T *)v)[i] = from[(i * 7 + i / 5 * 3) % K]; \
    for (int i = 0; i < 36; i++) { const N *a = v + i, *b = v + (i * 5 + 1) % 40, *c = v + (i * 11 + 2) % 40; \
      ALL(N) N##_both(&o, a, b, c); mix(&o, sizeof o); N##_any(&o, a, b, c); mix(&o, sizeof o); o = *c; if (sizeof(T) != 4 || (T)0.5 != 0 || (T)-1 > 0) { N##_sum(&o, v, v + 3, i); if (o.x == o.x && o.y == o.y && o.z == o.z && o.w == o.w) mix(&o, sizeof o); } \
      N##_most(&o, v, i + 1); mix(&o, sizeof o); N##_some(&o, a); if (o.y == o.y) mix(&o, sizeof o); \
    } say(#N); }
#define ONE(N, name) N##_##name(&o, a, b, c); mix(&o, sizeof o); N##_not_##name(&o, a, b); mix(&o, sizeof o);
#define ALL(N) ONE(N, lt) ONE(N, le) ONE(N, gt) ONE(N, ge) ONE(N, eq) ONE(N, ne)
  RUN(F, float, 0.0f, -0.0f, 1.5f, -2.25f, 7, 7, 1e-3f, -8, 100.5f, 3, 3)
  RUN(D, double, 0.0, -0.0, 1.5, -2.25, 7, 7, 1e-3, -8, 100.5, 3, 3)
  RUN(I, int, 0, 1, -1, 2000, -30000, 7, 7, 12345, -8, 3, 3)
  RUN(U, unsigned, 0, 1, 4294967295u, 2147483648u, 2147483647, 7, 7, 12345, 3, 3, 9)
  RUN(S, short, 0, 1, -1, 32767, -32768, 7, 7, 12345, -8, 3, 3)
  RUN(B, unsigned char, 0, 1, 255, 128, 127, 7, 7, 200, 3, 3, 9)
  // What is no number is chosen between too; its bits are not printed, only that it is one.
  { F a = {NAN, 1, NAN, INFINITY}, b = {1, NAN, NAN, -INFINITY}, c = {5, 6, 7, 8}, o;
    #define SAID printf("%d%d%d%d %g %g %g %g\n", o.x != o.x, o.y != o.y, o.z != o.z, o.w != o.w, o.x == o.x ? o.x : 0, o.y == o.y ? o.y : 0, o.z == o.z ? o.z : 0, o.w == o.w ? o.w : 0);
    #define NO(name) F_##name(&o, &a, &b, &c); SAID F_not_##name(&o, &a, &b); SAID
    NO(lt) NO(le) NO(gt) NO(ge) NO(eq) NO(ne) F_both(&o, &a, &b, &c); SAID F_any(&o, &a, &b, &c); SAID }
#define WAYS(N) { N v[4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 1, 2, 3}, {4, 4, 5, 5}}, o; for (int k = 0; k < 8; k++) { N##_way(&o, v, v + 1, k); mix(&o, sizeof o); o = N##_turn(v[k & 3], k); mix(&o, sizeof o); } N##_over(v); mix(v, sizeof v); N##_over(v); mix(v, sizeof v); double r = (double)N##_one(v, v + 1, &o); mix(&r, sizeof r); mix(&o, sizeof o); say("ways " #N); }
  WAYS(F) WAYS(D) WAYS(I) WAYS(U) WAYS(S) WAYS(B)
  P a = {1.5f, -2}, b = {8, 0.25f}, q[3] = {{1, 2}, {3, -4}, {0, 5}}, r[3] = {{2, 2}, {-3, 9}, {7, 7}}, o[3];
  W w = {.p = {2.5f, 3}}; printf("%lx %g\n", word(a, b), halves(&w)); swap(&a, &b); P c = back(0x1400000015000000ul); printf("%g %g %g %g %g %g\n", a.x, a.y, b.x, b.y, c.x, c.y);
  pairs(o, q, r, 0.5f); mix(o, sizeof o); pairs(q, q, r, 2); mix(q, sizeof q); say("pairs");
  return 0;
}
