/* Outputs of assembly that are conditions: what it leaves in the machine's flags. */
#include <stdio.h>
#include <stdbool.h>
#if defined(__x86_64__)
__attribute__((noinline)) static long low(long x, bool *none) {
    __asm__("and $3, %k[x]" : [x] "+r"(x), "=@ccz"(*none) : : "cc");
    return x;
}
/* Several at once, in types wider than a flag. */
__attribute__((noinline)) static long order(long a, long b) {
    int less; long below; unsigned char same; unsigned over;
    __asm__("cmp %[b], %[a]" : "=@ccl"(less), "=@ccb"(below), "=@cce"(same), "=@cco"(over) : [a] "r"(a), [b] "r"(b));
    return less + 10 * below + 100 * same + 1000l * over;
}
/* One that is only branched on, and one nobody reads. */
__attribute__((noinline)) static int bit(unsigned long x, int k) {
    bool set, zero;
    __asm__("bt %[k], %[x]" : "=@ccc"(set), "=@ccz"(zero) : [x] "r"(x), [k] "r"((long)k));
    return set ? 7 : k;
}
/* With a way out as well, which is told by a register of its own. */
__attribute__((noinline)) static int out(long x) {
    bool odd;
    __asm__ goto("test $1, %b[x]\n\tjs %l[away]\n\ttest %[x], %[x]\n\tjs %l[away]\n\ttest $1, %b[x]" : "=@ccnz"(odd) : [x] "r"(x) : "cc" : away);
    return odd;
away:
    return -1;
}
#else
__attribute__((noinline)) static long low(long x, bool *none) {
    __asm__("ands %[x], %[x], #3" : [x] "+r"(x), "=@cceq"(*none) : : "cc");
    return x;
}
__attribute__((noinline)) static long order(long a, long b) {
    int less; long below; unsigned char same; unsigned over;
    __asm__("cmp %[a], %[b]" : "=@cclt"(less), "=@cclo"(below), "=@cceq"(same), "=@ccvs"(over) : [a] "r"(a), [b] "r"(b));
    return less + 10 * below + 100 * same + 1000l * over;
}
__attribute__((noinline)) static int bit(unsigned long x, int k) {
    bool set, minus;
    __asm__("lsr x9, %[x], %[k]\n\ttst x9, #1" : "=@ccne"(set), "=@ccmi"(minus) : [x] "r"(x), [k] "r"((long)k) : "x9");
    return set ? 7 : k;
}
__attribute__((noinline)) static int out(long x) {
    bool odd;
    __asm__ goto("tbnz %[x], #63, %l[away]\n\ttst %[x], #1" : "=@ccne"(odd) : [x] "r"(x) : "cc" : away);
    return odd;
away:
    return -1;
}
#endif
int main(void) {
    long some[] = {0, 1, 4, 7, -1, -8, 0x7fffffffffffffff, (long)0x8000000000000000ul};
    for (int i = 0; i < 8; i++) {
        bool none; long x = low(some[i], &none);
        printf("%ld %d %d %d:", x, none, bit(some[i], i), out(some[i]));
        for (int j = 0; j < 8; j++) printf(" %ld", order(some[i], some[j]));
        puts("");
    }
    return 0;
}
