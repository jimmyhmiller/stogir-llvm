// Lanes made twice as wide and added, taken away or multiplied, of the lower half and the upper; and an array of vectors
// that is copied whole from step to step, each a value of its own once its loops are written out.
#include <stdio.h>
#include <string.h>
#define APART __attribute__((noinline))
#define V(t, n) __attribute__((vector_size(16))) t
#define LO(x, w) __builtin_convertvector(LOW(x, sizeof(x[0])), w)

typedef signed char vb __attribute__((vector_size(16)));
typedef unsigned char vub __attribute__((vector_size(16)));
typedef short vs __attribute__((vector_size(16)));
typedef unsigned short vus __attribute__((vector_size(16)));
typedef int vi __attribute__((vector_size(16)));
typedef unsigned vu __attribute__((vector_size(16)));
typedef long long vl __attribute__((vector_size(16)));
typedef unsigned long long vul __attribute__((vector_size(16)));
#undef LO
#undef V
static unsigned seed = 7;
static unsigned next(void) { seed = seed * 1664525u + 1013904223u; return seed >> 13; }
static void fill(void *p, int n) { unsigned char *b = p; for (int i = 0; i < n; i++) b[i] = (i % 5 == 0) ? 0x80 : (i % 7 == 0) ? 0xff : (unsigned char)next(); }
static void say(const char *what, const void *p, int n) { unsigned h = 2166136261u; const unsigned char *b = p; for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; printf("%s %08x\n", what, h); }

APART vs addw_lo_b(vs s, vb a, vb b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs); }
APART vs addw_hi_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) + s; }
APART vs subw_lo_b(vs s, vb a, vb b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs); }
APART vs subw_hi_b(vs s, vb a, vb b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs); }
APART vs back_hi_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) - s; }
APART vs addl_lo_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs) + __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vs); }
APART vs addl_hi_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) + __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vs); }
APART vs subl_lo_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs) - __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vs); }
APART vs subl_hi_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) - __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vs); }
APART vs cross_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs) - __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vs); }
APART vs mull_lo_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vs); }
APART vs mull_hi_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) * __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vs); }
APART vs mlal_hi_b(vs s, vb a, vb b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) * __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vs); }
APART vs mlsl_lo_b(vs s, vb a, vb b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vs); }
APART vs mlsl_hi_b(vs s, vb a, vb b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vs) * __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vs); }
APART vs pairs_b(vs s, vb a, vb b) { return s + (__builtin_convertvector(__builtin_shufflevector(a, a, 0,2,4,6,8,10,12,14), vs) + __builtin_convertvector(__builtin_shufflevector(a, a, 1,3,5,7,9,11,13,15), vs)); }
APART vs both_b(vs s, vb a, vb b) { return (s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs)) ^ __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs); }
APART vs twice_b(vs s, vb a, vb b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs) + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vs); }
APART vus addw_lo_ub(vus s, vub a, vub b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus); }
APART vus addw_hi_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) + s; }
APART vus subw_lo_ub(vus s, vub a, vub b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus); }
APART vus subw_hi_ub(vus s, vub a, vub b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus); }
APART vus back_hi_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) - s; }
APART vus addl_lo_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus) + __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vus); }
APART vus addl_hi_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) + __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vus); }
APART vus subl_lo_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus) - __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vus); }
APART vus subl_hi_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) - __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vus); }
APART vus cross_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus) - __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vus); }
APART vus mull_lo_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vus); }
APART vus mull_hi_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) * __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vus); }
APART vus mlal_hi_ub(vus s, vub a, vub b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) * __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vus); }
APART vus mlsl_lo_ub(vus s, vub a, vub b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3,4,5,6,7), vus); }
APART vus mlsl_hi_ub(vus s, vub a, vub b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 8,9,10,11,12,13,14,15), vus) * __builtin_convertvector(__builtin_shufflevector(b, b, 8,9,10,11,12,13,14,15), vus); }
APART vus pairs_ub(vus s, vub a, vub b) { return s + (__builtin_convertvector(__builtin_shufflevector(a, a, 0,2,4,6,8,10,12,14), vus) + __builtin_convertvector(__builtin_shufflevector(a, a, 1,3,5,7,9,11,13,15), vus)); }
APART vus both_ub(vus s, vub a, vub b) { return (s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus)) ^ __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus); }
APART vus twice_ub(vus s, vub a, vub b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus) + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3,4,5,6,7), vus); }
APART vi addw_lo_s(vi s, vs a, vs b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi); }
APART vi addw_hi_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) + s; }
APART vi subw_lo_s(vi s, vs a, vs b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi); }
APART vi subw_hi_s(vi s, vs a, vs b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi); }
APART vi back_hi_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) - s; }
APART vi addl_lo_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi) + __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vi); }
APART vi addl_hi_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) + __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vi); }
APART vi subl_lo_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi) - __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vi); }
APART vi subl_hi_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) - __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vi); }
APART vi cross_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi) - __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vi); }
APART vi mull_lo_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vi); }
APART vi mull_hi_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) * __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vi); }
APART vi mlal_hi_s(vi s, vs a, vs b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) * __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vi); }
APART vi mlsl_lo_s(vi s, vs a, vs b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vi); }
APART vi mlsl_hi_s(vi s, vs a, vs b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vi) * __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vi); }
APART vi pairs_s(vi s, vs a, vs b) { return s + (__builtin_convertvector(__builtin_shufflevector(a, a, 0,2,4,6), vi) + __builtin_convertvector(__builtin_shufflevector(a, a, 1,3,5,7), vi)); }
APART vi both_s(vi s, vs a, vs b) { return (s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi)) ^ __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi); }
APART vi twice_s(vi s, vs a, vs b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi) + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vi); }
APART vu addw_lo_us(vu s, vus a, vus b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu); }
APART vu addw_hi_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) + s; }
APART vu subw_lo_us(vu s, vus a, vus b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu); }
APART vu subw_hi_us(vu s, vus a, vus b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu); }
APART vu back_hi_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) - s; }
APART vu addl_lo_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu) + __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vu); }
APART vu addl_hi_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) + __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vu); }
APART vu subl_lo_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu) - __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vu); }
APART vu subl_hi_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) - __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vu); }
APART vu cross_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu) - __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vu); }
APART vu mull_lo_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vu); }
APART vu mull_hi_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) * __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vu); }
APART vu mlal_hi_us(vu s, vus a, vus b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) * __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vu); }
APART vu mlsl_lo_us(vu s, vus a, vus b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1,2,3), vu); }
APART vu mlsl_hi_us(vu s, vus a, vus b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 4,5,6,7), vu) * __builtin_convertvector(__builtin_shufflevector(b, b, 4,5,6,7), vu); }
APART vu pairs_us(vu s, vus a, vus b) { return s + (__builtin_convertvector(__builtin_shufflevector(a, a, 0,2,4,6), vu) + __builtin_convertvector(__builtin_shufflevector(a, a, 1,3,5,7), vu)); }
APART vu both_us(vu s, vus a, vus b) { return (s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu)) ^ __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu); }
APART vu twice_us(vu s, vus a, vus b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu) + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1,2,3), vu); }
APART vl addw_lo_i(vl s, vi a, vi b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl); }
APART vl addw_hi_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) + s; }
APART vl subw_lo_i(vl s, vi a, vi b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl); }
APART vl subw_hi_i(vl s, vi a, vi b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl); }
APART vl back_hi_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) - s; }
APART vl addl_lo_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl) + __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vl); }
APART vl addl_hi_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) + __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vl); }
APART vl subl_lo_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl) - __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vl); }
APART vl subl_hi_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) - __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vl); }
APART vl cross_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl) - __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vl); }
APART vl mull_lo_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vl); }
APART vl mull_hi_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) * __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vl); }
APART vl mlal_hi_i(vl s, vi a, vi b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) * __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vl); }
APART vl mlsl_lo_i(vl s, vi a, vi b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vl); }
APART vl mlsl_hi_i(vl s, vi a, vi b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vl) * __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vl); }
APART vl pairs_i(vl s, vi a, vi b) { return s + (__builtin_convertvector(__builtin_shufflevector(a, a, 0,2), vl) + __builtin_convertvector(__builtin_shufflevector(a, a, 1,3), vl)); }
APART vl both_i(vl s, vi a, vi b) { return (s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl)) ^ __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl); }
APART vl twice_i(vl s, vi a, vi b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl) + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vl); }
APART vul addw_lo_u(vul s, vu a, vu b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul); }
APART vul addw_hi_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) + s; }
APART vul subw_lo_u(vul s, vu a, vu b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul); }
APART vul subw_hi_u(vul s, vu a, vu b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul); }
APART vul back_hi_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) - s; }
APART vul addl_lo_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul) + __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vul); }
APART vul addl_hi_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) + __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vul); }
APART vul subl_lo_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul) - __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vul); }
APART vul subl_hi_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) - __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vul); }
APART vul cross_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul) - __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vul); }
APART vul mull_lo_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vul); }
APART vul mull_hi_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) * __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vul); }
APART vul mlal_hi_u(vul s, vu a, vu b) { return s + __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) * __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vul); }
APART vul mlsl_lo_u(vul s, vu a, vu b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul) * __builtin_convertvector(__builtin_shufflevector(b, b, 0,1), vul); }
APART vul mlsl_hi_u(vul s, vu a, vu b) { return s - __builtin_convertvector(__builtin_shufflevector(a, a, 2,3), vul) * __builtin_convertvector(__builtin_shufflevector(b, b, 2,3), vul); }
APART vul pairs_u(vul s, vu a, vu b) { return s + (__builtin_convertvector(__builtin_shufflevector(a, a, 0,2), vul) + __builtin_convertvector(__builtin_shufflevector(a, a, 1,3), vul)); }
APART vul both_u(vul s, vu a, vu b) { return (s + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul)) ^ __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul); }
APART vul twice_u(vul s, vu a, vu b) { return __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul) + __builtin_convertvector(__builtin_shufflevector(a, a, 0,1), vul); }

typedef struct { vs v[16]; } tile;
static inline __attribute__((always_inline)) tile step(tile t, const signed char *q, int sign) {
  for (int i = 0; i < 16; i += 2) {
    vb x; memcpy(&x, q + 8 * i, 16);
    vs lo = __builtin_convertvector(__builtin_shufflevector(x, x, 0, 1, 2, 3, 4, 5, 6, 7), vs), hi = __builtin_convertvector(__builtin_shufflevector(x, x, 8, 9, 10, 11, 12, 13, 14, 15), vs);
    if (sign > 0) { t.v[i] += lo; t.v[i + 1] += hi; } else { t.v[i] -= lo; t.v[i + 1] -= hi; }
  }
  return t;
}
static inline __attribute__((always_inline)) tile steps(tile t, const signed char *w, const unsigned short *ix, int n, int sign) { for (int i = 0; i < n; i++) t = step(t, w + 1024 * ix[i], sign); return t; }
APART void tiles(short *to, const short *from, const signed char *w, const unsigned short *out, int outs, const unsigned short *in, int ins) {
  for (int j = 0; j < 1024; j += 128) {
    tile t;
    for (int i = 0; i < 16; i++) memcpy(&t.v[i], from + j + 8 * i, 16);
    for (int i = 0; i < 2; i++) t = step(t, w + j + 1024 * i, i ? 1 : -1);
    t = steps(t, w + j, out, outs, -1);
    tile u = t;
    u = steps(u, w + j, in, ins, 1);
    if (ins > 2) u.v[3] ^= t.v[4];
    for (int i = 0; i < 16; i++) memcpy(to + j + 8 * i, &u.v[i], 16);
  }
}
// What is read of the copy is what was there when it was made.
APART vs kept(const vs *p, int k) { tile t, u; for (int i = 0; i < 16; i++) t.v[i] = p[i]; u = t; for (int i = 0; i < 16; i++) t.v[i] += p[(i + 1) & 15]; if (k) u = t; t.v[2] = p[0]; return u.v[2] - t.v[2] + u.v[15]; }

int main(void) {
  static signed char w[8 * 1024]; static short from[1024], to[1024]; unsigned short out[5] = {3, 1, 7, 2, 2}, in[4] = {0, 6, 5, 4};
  fill(w, sizeof w); fill(from, sizeof from);
  for (int o = 0; o < 6; o += 1) for (int i = 0; i < 5; i += 2) { tiles(to, from, w, out, o, in, i); say("tiles", to, sizeof to); }
  for (int k = 0; k < 2; k++) { vs r = kept((const vs *)from, k); say("kept", &r, 16); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_lo_b(s, a, b); } say("addw_lo_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_hi_b(s, a, b); } say("addw_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_lo_b(s, a, b); } say("subw_lo_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_hi_b(s, a, b); } say("subw_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = back_hi_b(s, a, b); } say("back_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_lo_b(s, a, b); } say("addl_lo_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_hi_b(s, a, b); } say("addl_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_lo_b(s, a, b); } say("subl_lo_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_hi_b(s, a, b); } say("subl_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = cross_b(s, a, b); } say("cross_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_lo_b(s, a, b); } say("mull_lo_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_hi_b(s, a, b); } say("mull_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlal_hi_b(s, a, b); } say("mlal_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_lo_b(s, a, b); } say("mlsl_lo_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_hi_b(s, a, b); } say("mlsl_hi_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = pairs_b(s, a, b); } say("pairs_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = both_b(s, a, b); } say("both_b", r, sizeof r); }
  { vs s, r[4]; vb a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = twice_b(s, a, b); } say("twice_b", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_lo_ub(s, a, b); } say("addw_lo_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_hi_ub(s, a, b); } say("addw_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_lo_ub(s, a, b); } say("subw_lo_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_hi_ub(s, a, b); } say("subw_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = back_hi_ub(s, a, b); } say("back_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_lo_ub(s, a, b); } say("addl_lo_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_hi_ub(s, a, b); } say("addl_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_lo_ub(s, a, b); } say("subl_lo_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_hi_ub(s, a, b); } say("subl_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = cross_ub(s, a, b); } say("cross_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_lo_ub(s, a, b); } say("mull_lo_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_hi_ub(s, a, b); } say("mull_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlal_hi_ub(s, a, b); } say("mlal_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_lo_ub(s, a, b); } say("mlsl_lo_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_hi_ub(s, a, b); } say("mlsl_hi_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = pairs_ub(s, a, b); } say("pairs_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = both_ub(s, a, b); } say("both_ub", r, sizeof r); }
  { vus s, r[4]; vub a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = twice_ub(s, a, b); } say("twice_ub", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_lo_s(s, a, b); } say("addw_lo_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_hi_s(s, a, b); } say("addw_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_lo_s(s, a, b); } say("subw_lo_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_hi_s(s, a, b); } say("subw_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = back_hi_s(s, a, b); } say("back_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_lo_s(s, a, b); } say("addl_lo_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_hi_s(s, a, b); } say("addl_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_lo_s(s, a, b); } say("subl_lo_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_hi_s(s, a, b); } say("subl_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = cross_s(s, a, b); } say("cross_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_lo_s(s, a, b); } say("mull_lo_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_hi_s(s, a, b); } say("mull_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlal_hi_s(s, a, b); } say("mlal_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_lo_s(s, a, b); } say("mlsl_lo_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_hi_s(s, a, b); } say("mlsl_hi_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = pairs_s(s, a, b); } say("pairs_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = both_s(s, a, b); } say("both_s", r, sizeof r); }
  { vi s, r[4]; vs a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = twice_s(s, a, b); } say("twice_s", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_lo_us(s, a, b); } say("addw_lo_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_hi_us(s, a, b); } say("addw_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_lo_us(s, a, b); } say("subw_lo_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_hi_us(s, a, b); } say("subw_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = back_hi_us(s, a, b); } say("back_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_lo_us(s, a, b); } say("addl_lo_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_hi_us(s, a, b); } say("addl_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_lo_us(s, a, b); } say("subl_lo_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_hi_us(s, a, b); } say("subl_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = cross_us(s, a, b); } say("cross_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_lo_us(s, a, b); } say("mull_lo_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_hi_us(s, a, b); } say("mull_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlal_hi_us(s, a, b); } say("mlal_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_lo_us(s, a, b); } say("mlsl_lo_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_hi_us(s, a, b); } say("mlsl_hi_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = pairs_us(s, a, b); } say("pairs_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = both_us(s, a, b); } say("both_us", r, sizeof r); }
  { vu s, r[4]; vus a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = twice_us(s, a, b); } say("twice_us", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_lo_i(s, a, b); } say("addw_lo_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_hi_i(s, a, b); } say("addw_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_lo_i(s, a, b); } say("subw_lo_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_hi_i(s, a, b); } say("subw_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = back_hi_i(s, a, b); } say("back_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_lo_i(s, a, b); } say("addl_lo_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_hi_i(s, a, b); } say("addl_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_lo_i(s, a, b); } say("subl_lo_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_hi_i(s, a, b); } say("subl_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = cross_i(s, a, b); } say("cross_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_lo_i(s, a, b); } say("mull_lo_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_hi_i(s, a, b); } say("mull_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlal_hi_i(s, a, b); } say("mlal_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_lo_i(s, a, b); } say("mlsl_lo_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_hi_i(s, a, b); } say("mlsl_hi_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = pairs_i(s, a, b); } say("pairs_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = both_i(s, a, b); } say("both_i", r, sizeof r); }
  { vl s, r[4]; vi a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = twice_i(s, a, b); } say("twice_i", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_lo_u(s, a, b); } say("addw_lo_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addw_hi_u(s, a, b); } say("addw_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_lo_u(s, a, b); } say("subw_lo_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subw_hi_u(s, a, b); } say("subw_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = back_hi_u(s, a, b); } say("back_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_lo_u(s, a, b); } say("addl_lo_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = addl_hi_u(s, a, b); } say("addl_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_lo_u(s, a, b); } say("subl_lo_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = subl_hi_u(s, a, b); } say("subl_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = cross_u(s, a, b); } say("cross_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_lo_u(s, a, b); } say("mull_lo_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mull_hi_u(s, a, b); } say("mull_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlal_hi_u(s, a, b); } say("mlal_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_lo_u(s, a, b); } say("mlsl_lo_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = mlsl_hi_u(s, a, b); } say("mlsl_hi_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = pairs_u(s, a, b); } say("pairs_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = both_u(s, a, b); } say("both_u", r, sizeof r); }
  { vul s, r[4]; vu a, b; for (int i = 0; i < 4; i++) { fill(&s, 16); fill(&a, 16); fill(&b, 16); r[i] = twice_u(s, a, b); } say("twice_u", r, sizeof r); }
  return 0;
}
