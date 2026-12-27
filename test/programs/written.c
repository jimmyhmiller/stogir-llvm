/* Code that a program writes and then runs, as a JIT does. */
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#ifdef __APPLE__
#include <pthread.h>
#define SHARED (MAP_PRIVATE | MAP_ANON | MAP_JIT)
#else
#define SHARED (MAP_PRIVATE | MAP_ANONYMOUS)
#define pthread_jit_write_protect_np(on) ((void)0)
#endif
typedef int (*Code)(void);
/* A function that returns `x`. */
__attribute__((noinline)) static int through(unsigned char *at, unsigned x) {
    pthread_jit_write_protect_np(0);
#if defined(__x86_64__)
    unsigned char code[6] = {0xb8, x, x >> 8, x >> 16, x >> 24, 0xc3};
#else
    unsigned code[2] = {0x52800000u | (x & 0xffff) << 5, 0xd65f03c0u};
#endif
    memcpy(at, code, sizeof code);
    pthread_jit_write_protect_np(1);
    __builtin___clear_cache((char *)at, (char *)at + sizeof code);
    return ((Code)at)();
}
int main(void) {
    unsigned char *at = mmap(0, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, SHARED, -1, 0);
    if (at == MAP_FAILED) { puts("no memory to run code in"); return 1; }
    unsigned sum = 0;
    for (unsigned k = 0; k < 2000; k++) sum = sum * 31 + through(at, k * 7);
    printf("%u\n", sum);
    return 0;
}
