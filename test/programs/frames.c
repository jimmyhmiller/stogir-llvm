/* Where a function was called from, and where its callers were. */
#include <stdio.h>
__attribute__((noinline)) static int same(void *a, void *b) { return a == b; }
static void *told[3];
__attribute__((noinline)) static int inner(int x) {
    int right = same(__builtin_return_address(1), told[1]) + 2 * same(__builtin_return_address(2), told[0]);
    right += 4 * same(*(void **)__builtin_frame_address(0), __builtin_frame_address(1));
    right += 8 * same(*(void **)__builtin_frame_address(1), __builtin_frame_address(2));
    return right + x;
}
__attribute__((noinline)) static int middle(int x) {
    told[1] = __builtin_return_address(0);
    int y = inner(x * 16);
    return y + same(told[1], __builtin_return_address(0)) * 1000;
}
__attribute__((noinline)) static int outer(int x) {
    told[0] = __builtin_return_address(0);
    int y = middle(x);
    return y + (told[0] != told[1]) * 10000;
}
int main(void) { for (int i = 1; i < 4; i++) printf("%d\n", outer(i)); }
