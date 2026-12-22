/* A fill with zeros may be another routine than one with anything else. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

__attribute__((noinline)) void clear(char *p, size_t n) { memset(p, 0, n); }
__attribute__((noinline)) void *cleared(char *p, size_t n) { return memset(p, 0, n); }
__attribute__((noinline)) void fill(char *p, int c, size_t n) { memset(p, c, n); }
__attribute__((noinline)) void loop(int *p, size_t n) { for (size_t i = 0; i < n; i++) p[i] = 0; }
__attribute__((noinline)) int big(int at) {
    int room[3000];
    memset(room, 0, sizeof room);
    room[at] += 7;
    return room[at] + room[2999 - at];
}
static int sum(const char *p, size_t n) { int r = 0; for (size_t i = 0; i < n; i++) r = r * 3 + p[i]; return r; }

int main(void) {
    static const size_t sizes[] = {0, 1, 7, 16, 100, 4099};
    char *p = malloc(5000);
    for (int k = 0; k < 6; k++) {
        size_t n = sizes[k];
        fill(p, 0x15 + k, 5000); clear(p + 3, n); printf("%d ", sum(p, 5000));
        fill(p, 0x25, 5000); printf("%d ", cleared(p + 1, n) == p + 1); printf("%d ", sum(p, 5000));
        fill(p, 0x35, 5000); loop((int *)p + 1, n / 4); printf("%d\n", sum(p, 5000));
    }
    printf("%d %d\n", big(4), big(2999));
    free(p);
    return 0;
}
