/* Vectors that are constants, where they go to memory: round a loop, and to a call that has no register left for them. */
#include <stdio.h>
typedef long long pair __attribute__((vector_size(16)));
__attribute__((noinline)) static long long many(pair a, pair b, pair c, pair d, pair e, pair f, pair g, pair h, pair i, pair j) {
    pair s = a + 3 * b + 5 * c + 7 * d + 11 * e + 13 * f + 17 * g + 19 * h + 23 * i + 29 * j;
    return s[0] * 1000003 + s[1];
}
int main(void) {
    pair x = {1, 20};
    for (int k = 0; k < 4; k++) {
        printf("%lld %lld\n", x[0], x[1]);
        printf("%lld\n", many(x, x, x, x, x, x, x, x, (pair){300, 4000}, (pair){-5, 60000}));
        x = k == 1 ? (pair){-7, 0x123456789abcdef} : x + (pair){5, 6};
    }
    return 0;
}
