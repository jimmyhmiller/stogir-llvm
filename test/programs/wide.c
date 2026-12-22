/* Multiplication that says whether it fits, of 65 to 127 bits, at the edges. */
#include <stdio.h>
#define TRY(W)                                                                                     \
    __attribute__((noinline)) static void s##W(__int128 a, __int128 b) {                           \
        _BitInt(W) x = (_BitInt(W))a, y = (_BitInt(W))b, r;                                        \
        int o = __builtin_mul_overflow(x, y, &r);                                                  \
        __int128 w = r;                                                                            \
        printf("%d:%016llx%016llx ", o, (unsigned long long)(w >> 64), (unsigned long long)w);     \
    }                                                                                              \
    __attribute__((noinline)) static void u##W(__int128 a, __int128 b) {                           \
        unsigned _BitInt(W) x = (unsigned _BitInt(W))a, y = (unsigned _BitInt(W))b, r;             \
        int o = __builtin_mul_overflow(x, y, &r);                                                  \
        unsigned __int128 w = r;                                                                   \
        printf("%d:%016llx%016llx\n", o, (unsigned long long)(w >> 64), (unsigned long long)w);    \
    }
TRY(65) TRY(96) TRY(127)
int main(void) {
    __int128 one = 1;
    __int128 v[] = {0, 1, -1, 2, -2, 3, 1000000000, one << 31, one << 32, (one << 48) - 1, one << 63, -(one << 63), one << 64,
                    (one << 64) - 1, one << 94, -(one << 95), (one << 95) - 1, one << 95, one << 125, -(one << 126), (one << 126) - 1};
    int n = sizeof v / sizeof *v;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) { s65(v[i], v[j]); u65(v[i], v[j]); s96(v[i], v[j]); u96(v[i], v[j]); s127(v[i], v[j]); u127(v[i], v[j]); }
    return 0;
}
