// Loops that ask of each index whether it is within bounds: which one is not, and all that was done before it.
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static jmp_buf out;
static uint64_t failed;
__attribute__((noinline, noreturn, cold)) static void beyond(uint64_t i) { failed = i; longjmp(out, 1); }

typedef struct { uint8_t *at; uint64_t many; } Bytes;
typedef struct { uint32_t *at; uint64_t many; } Words;

__attribute__((noinline)) static void mix(Bytes to, Bytes from) {
    for (uint64_t i = 0; i < 100; i++) {
        if (i >= to.many) beyond(i);
        if (i >= from.many) beyond(i + 1000);
        to.at[i] ^= from.at[i];
    }
}
// Written before the second question: the last round is half done.
__attribute__((noinline)) static uint64_t halfway(Bytes to, Bytes from, uint64_t upto) {
    uint64_t sum = 0;
    for (uint64_t i = 0; i < upto; i++) {
        if (i >= to.many) beyond(i);
        to.at[i] = (uint8_t)(i * 3);
        if (i >= from.many) beyond(i + 1000);
        sum += from.at[i];
    }
    return sum;
}
// From a place that may be beyond already, and no other end.
__attribute__((noinline)) static uint64_t from_here(Words a, Words b, uint64_t i, uint32_t stop) {
    uint64_t sum = 0;
    for (;; i++) {
        if (i >= a.many) return sum + 7;
        if (i >= b.many) return sum + 9;
        sum += a.at[i] * (uint64_t)b.at[i] + stop;
    }
}
// What is left of it is read afterwards.
__attribute__((noinline)) static uint64_t find_end(Words a, Words b, uint64_t *where) {
    uint64_t i = 0; uint32_t last = 5;
    while (i < a.many && i < b.many) { last = a.at[i] - b.at[i] + (last >> 1); i++; }
    *where = i;
    return last;
}

int main(void) {
    static const uint64_t sizes[] = {0, 1, 2, 7, 15, 16, 17, 31, 33, 63, 64, 65, 99, 100, 101, 128};
    enum { N = sizeof sizes / sizeof *sizes };
    uint64_t h = 1469598103934665603u;
    for (int x = 0; x < N; x++) for (int y = 0; y < N; y++) for (int k = 0; k < 6; k++) {
        uint8_t a[160], b[160]; uint32_t c[160], d[160]; volatile uint64_t r = 0; uint64_t at = 0;
        for (int i = 0; i < 160; i++) { a[i] = i * 7; b[i] = i * 13 + 1; c[i] = i * 2654435761u; d[i] = i * 40503u + 9; }
        failed = ~0ull;
        if (!setjmp(out)) switch (k) {
            case 0: mix((Bytes){a, sizes[x]}, (Bytes){b, sizes[y]}); break;
            case 1: r = halfway((Bytes){a, sizes[x]}, (Bytes){b, sizes[y]}, 90); break;
            case 2: r = halfway((Bytes){a, sizes[x]}, (Bytes){a + 5, sizes[y]}, sizes[(x + y) % N]); break;
            case 3: r = from_here((Words){c, sizes[x]}, (Words){d, sizes[y]}, sizes[(x * y) % N], x); break;
            case 4: r = from_here((Words){c, sizes[x]}, (Words){d, sizes[y]}, ~0ull - y, x); break;
            case 5: r = find_end((Words){c, sizes[x]}, (Words){d, sizes[y]}, &at); break;
        }
        for (int i = 0; i < 160; i++) h = (h ^ a[i]) * 1099511628211u;
        h = (h ^ r ^ at ^ failed) * 1099511628211u;
        if (x == y) printf("%d %d %llu %llu %llx\n", x, k, (unsigned long long)failed, (unsigned long long)at, (unsigned long long)h);
    }
    printf("%llx\n", (unsigned long long)h);
}
