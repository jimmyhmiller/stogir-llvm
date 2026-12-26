// Values whose highest bits say what they are, as interpreters box them; what only some ways of a
// step want, with no loop about it; many loops in the arms of a switch that all go round as often as
// one number says; and products of bytes with four that are the same throughout.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#if defined(__ARM_FEATURE_DOTPROD)
#include <arm_neon.h>
#endif

typedef uint64_t V;
#define ALONE __attribute__((noinline))
#define TAG(v) ((v) >> 48)
#define BODY(v) ((v) & 0xffffffffffffull)

ALONE uint64_t kind(V v) { return TAG(v) == 0xfff9 ? 1 : TAG(v) == 0xfff8 ? 2 : TAG(v) < 0xfff8 ? 3 : TAG(v) > 0xfffb ? 4 : 5; }
ALONE uint64_t near(V v) { return (TAG(v) < 0xf001) + 2 * (TAG(v) >= 0xf001) + 4 * (TAG(v) == 0xf001) + 8 * (TAG(v) <= 0xf000) + 16 * (TAG(v) != 0xffff); }
ALONE uint64_t top(V v) { return ((v >> 32) == 0xfffffff0u) + 2 * ((v >> 32) < 0xfffff001u) + 4 * ((uint32_t)v >> 16 == 0xfffe) + 8 * ((uint32_t)v >> 16 > 0xfff0); }

ALONE uint64_t step(V a, V b, uint64_t *slots, uint32_t at) {
    uint64_t body = BODY(a), line = body & ~0xffffull, bit = a >> 5, next = at + 1;
    if (TAG(b) == 0xfff8) return slots[at & 7];
    if (TAG(a) < 0xfff8) { slots[at & 7] = a; return 0; }
    if (TAG(a) == 0xfff9) { if (a & 8) { slots[next & 7] = line + bit; return body; } slots[at & 7] = b; return bit ^ next; }
    if (a & 1) return line ^ bit;
    slots[(next + 1) & 7] += body;
    return line + next;
}

ALONE long arms(int which, const unsigned char *p, unsigned few, unsigned more) {
    long sum = which;
    unsigned i;
    switch (which) {
    case 0: for (i = 1; i <= few; i++) { if (*p == 0) return sum; sum += *p++; } break;
    case 1: for (i = 1; i <= few; i++) { if (*p == 1) return sum; sum ^= *p++; } break;
    case 2: for (i = 1; i <= few; i++) { if (*p == 2) return sum; sum += *p++ * 3; } break;
    case 3: for (i = 1; i <= few; i++) { if (*p == 3) return sum; sum -= *p++; } break;
    case 4: for (i = 1; i <= few; i++) { if (*p == 4) return sum; sum = sum * 5 + *p++; } break;
    case 5: for (i = 1; i <= few; i++) { if (*p == 5) return sum; sum += *p++ << 2; } break;
    case 6: for (i = 1; i <= few; i++) { if (*p == 6) return sum; sum |= *p++; } break;
    default: for (i = 1; i <= few; i++) { if (*p == 7) return sum; sum += ~*p++; } break;
    }
    for (; i <= more; i++) sum = sum * 3 + *p++;
    return sum;
}

#if defined(__ARM_FEATURE_DOTPROD)
ALONE int dots(const int8_t *a, const int8_t *b) {
    int32x4_t s = vdupq_n_s32(1);
    uint32x4_t u = vdupq_n_u32(2);
    int8x16_t x = vld1q_s8(b);
    for (int i = 0; i < 4; i++) {
        s = vdotq_laneq_s32(s, vld1q_s8(a + 16 * i), x, 0);
        s = vdotq_laneq_s32(s, vld1q_s8(a + 16 * i), x, 3);
        u = vdotq_laneq_u32(u, vld1q_u8((const uint8_t *)a + 16 * i), vreinterpretq_u8_s8(x), 1);
        u = vdotq_laneq_u32(u, vld1q_u8((const uint8_t *)a + 16 * i), vreinterpretq_u8_s8(x), 2);
    }
    return vaddvq_s32(s) ^ (int)vaddvq_u32(u);
}
#endif

int main(void) {
    uint64_t x = 88172645463325252ull, h = 0, slots[8] = {0};
    unsigned char text[128];
    for (int i = 0; i < 128; i++) text[i] = (unsigned char)(i * 37 + 11);
    for (int i = 0; i < 40000; i++) {
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        V v = x, w = x * 31;
        if (i & 1) v |= 0xfff0000000000000ull;
        if (i & 2) w |= 0xfff8000000000000ull;
        if (i % 5 == 0) v = (v & 0xffffffffull) | 0xfffffff000000000ull;
        if (i % 7 == 0) v = (v & 0x0000ffffffffffffull) | ((uint64_t)(0xf000 + i % 3) << 48);
        h = h * 31 + kind(v) + 7 * near(v) + 1000 * top(v) + top(v << 32 | v >> 32);
        h = h * 31 + step(v, w, slots, (uint32_t)i);
        h = h * 31 + (uint64_t)arms(i & 7, text + i % 50, i % 9, i % 23);
    }
    for (int i = 0; i < 8; i++) h = h * 31 + slots[i];
    printf("%llx\n", (unsigned long long)h);
#if defined(__ARM_FEATURE_DOTPROD)
    printf("%d\n", dots((const int8_t *)text, (const int8_t *)text + 60));
#endif
    return 0;
}
