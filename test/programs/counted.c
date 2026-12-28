// The machine's own counter, which goes on, and is read each time it is asked for; and the steady one, which neither machine has.
#include <stdio.h>
__attribute__((noinline)) static unsigned long long now(void) { return __builtin_readcyclecounter(); }
int main(void) {
    unsigned long long first = now(), one = __builtin_readcyclecounter(), last = one;
    int back = one < first, on = 0;
    for (int i = 0; i < 1000000 && !on; i++) {
        unsigned long long next = __builtin_readcyclecounter();
        if (next < last) back = 1;
        if (next > first) on = 1;
        last = next;
    }
    printf("%d %d %llu\n", on, back, (unsigned long long)__builtin_readsteadycounter());
}
