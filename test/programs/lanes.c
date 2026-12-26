// Four contacts worked on at once, lane by lane, as Box2D does it where it is told of no vectors:
// read from four bodies each, tested, divided where that may be done, written back to the bodies,
// and here and there one lane read alone. All of it goes in vectors, with the same results.
#include <stdio.h>

#pragma STDC FP_CONTRACT OFF

typedef struct { float x, y, z, w; } Wide;
typedef struct { float vx, vy, spin; int flags; float dx, dy, c, s; } Body;
typedef struct {
    int first[4], second[4];
    Wide nx, ny, ax, ay, mass, inertia, apart, impulse, total, friction, turned, rolling;
} Contact;

#define EACH(op) (Wide){op(x), op(y), op(z), op(w)}
static inline Wide add(Wide a, Wide b) {
#define OP(l) a.l + b.l
    return EACH(OP);
#undef OP
}
static inline Wide sub(Wide a, Wide b) {
#define OP(l) a.l - b.l
    return EACH(OP);
#undef OP
}
static inline Wide mul(Wide a, Wide b) {
#define OP(l) a.l * b.l
    return EACH(OP);
#undef OP
}
static inline Wide neg(Wide a) {
#define OP(l) -a.l
    return EACH(OP);
#undef OP
}
static inline Wide most(Wide a, Wide b) {
#define OP(l) a.l >= b.l ? a.l : b.l
    return EACH(OP);
#undef OP
}
static inline Wide least(Wide a, Wide b) {
#define OP(l) a.l <= b.l ? a.l : b.l
    return EACH(OP);
#undef OP
}
static inline Wide where_more(Wide t, Wide a, Wide b) {
#define OP(l) t.l > 0 ? a.l : b.l
    return EACH(OP);
#undef OP
}
static inline Wide over(Wide a, Wide b) {
#define OP(l) b.l > 0 ? a.l / b.l : 0
    return EACH(OP);
#undef OP
}
static inline Wide all(float a) { return (Wide){a, a, a, a}; }
static inline int nothing(Wide a) { return a.x == 0 && a.y == 0 && a.z == 0 && a.w == 0; }

#define GATHER(f, from) (Wide){bodies[c->from[0]].f, bodies[c->from[1]].f, bodies[c->from[2]].f, bodies[c->from[3]].f}

// A body may be none of those there are; it stands still then.
static inline void scatter(Body *bodies, const int *to, Wide vx, Wide vy, Wide spin) {
    if (to[0]) { bodies[to[0]].vx = vx.x; bodies[to[0]].vy = vx.x + vy.x; bodies[to[0]].spin = spin.x; }
    if (to[1]) { bodies[to[1]].vx = vx.y; bodies[to[1]].vy = vx.y + vy.y; bodies[to[1]].spin = spin.y; }
    if (to[2]) { bodies[to[2]].vx = vx.z; bodies[to[2]].vy = vx.z + vy.z; bodies[to[2]].spin = spin.z; }
    if (to[3]) { bodies[to[3]].vx = vx.w; bodies[to[3]].vy = vx.w + vy.w; bodies[to[3]].spin = spin.w; }
}

static __attribute__((noinline)) float solve(Body *bodies, Contact *contacts, int n, float rate, float limit) {
    float seen = 0;
    for (int i = 0; i < n; i++) {
        Contact *c = contacts + i;
        Wide vx = GATHER(vx, first), vy = GATHER(vy, first), spin = GATHER(spin, first);
        Wide ox = GATHER(vx, second), oy = GATHER(vy, second), turn = GATHER(spin, second);
        Wide dx = sub(GATHER(dx, second), GATHER(dx, first)), dy = sub(GATHER(dy, second), GATHER(dy, first));
        Wide apart = add(add(mul(dx, c->nx), mul(dy, c->ny)), c->apart);
        Wide bias = where_more(apart, mul(apart, all(8)), most(mul(apart, all(rate)), all(-limit)));
        Wide scale = where_more(apart, all(1), all(.75f));
        Wide arm = sub(mul(c->ax, c->ny), mul(c->ay, c->nx));
        Wide speed = add(add(mul(sub(ox, vx), c->nx), mul(sub(oy, vy), c->ny)), mul(arm, sub(turn, spin)));
        Wide push = most(neg(mul(mul(c->mass, scale), add(speed, bias))), neg(c->impulse));
        c->impulse = add(c->impulse, push);
        c->total = add(c->total, push);
        Wide roll = mul(push, arm);
        if (!nothing(c->rolling)) {
            Wide by = over(sub(spin, add(turn, roll)), c->inertia);
            Wide bound = mul(c->rolling, c->impulse);
            Wide was = c->turned;
            c->turned = most(neg(bound), least(add(was, by), bound));
            roll = add(roll, sub(c->turned, was));
        }
        Wide slide = mul(c->friction, c->impulse);
        seen += slide.z;
        if (slide.x > limit) seen -= roll.y;
        Wide px = mul(push, c->nx), py = add(mul(push, c->ny), slide);
        scatter(bodies, c->first, sub(vx, mul(c->mass, px)), sub(vy, mul(c->mass, py)), sub(spin, mul(c->inertia, roll)));
        scatter(bodies, c->second, add(ox, mul(c->mass, px)), add(oy, mul(c->mass, py)), add(turn, mul(c->inertia, roll)));
    }
    return seen;
}

static unsigned seed = 7;
static float next(void) {
    seed = seed * 1103515245 + 12345;
    return (float)((int)(seed >> 20) - 2048) / 256;
}

int main(void) {
    static Body bodies[33];
    static Contact contacts[8];
    for (int i = 1; i < 33; i++) bodies[i] = (Body){next(), next(), next(), i, next(), next(), next(), next()};
    for (int i = 0; i < 8; i++) {
        Contact *c = contacts + i;
        for (int k = 0; k < 4; k++) {
            c->first[k] = (i * 4 + k) % 29 + (i != 3);
            c->second[k] = (i * 4 + k + 13) % 32;
        }
        float *all = &c->nx.x;
        for (int k = 0; k < 48; k++) all[k] = next() / 8;
        if (i % 3 == 1) c->rolling = (Wide){0, 0, 0, 0};
    }
    for (int round = 0; round < 3; round++) printf("%a\n", solve(bodies, contacts, 8, .25f, 3));
    for (int i = 0; i < 33; i++) printf("%a %a %a %d\n", bodies[i].vx, bodies[i].vy, bodies[i].spin, bodies[i].flags);
    for (int i = 0; i < 8; i++) {
        float *all = &contacts[i].nx.x;
        for (int k = 28; k < 48; k++) printf("%a ", all[k]);
        puts("");
    }
    return 0;
}
