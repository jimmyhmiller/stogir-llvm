// Empty assembly, by which a benchmark has a value made that nothing else asks for: its
// operands are values, and what lies at an address.
#include <cstdio>
template<class T> static void in(const T& v) { asm volatile("" : : "r,m"(v) : "memory"); }
template<class T> static void both(T& v) { asm volatile("" : "+r,m"(v) : : "memory"); }
template<class T> static void other(T& v) { asm volatile("" : "+m,r"(v) : : "memory"); }
template<class T> static void lies(const T& v) { asm volatile("" : : "m"(v) : "memory"); }
template<class T> static void quiet(T& v) { asm("" : "+m"(v)); }
template<class T> static void out(T& v) { asm volatile("" : "=m"(v)); }
static void at(void* p) { asm volatile("" : : "g"(p) : "memory"); }
struct Four { long a[4]; };
__attribute__((noinline)) static long all(int x, Four s, double d) {
    in(x); both(x); other(x); lies(x); quiet(x);
    in(s); both(s); lies(s); s.a[1] += x; other(s); quiet(s);
    in(d); both(d); d *= 2; other(d); quiet(d);
    at(&s);
    return x + s.a[0] + 10 * s.a[1] + 100 * s.a[3] + (long)d;
}
int main() {
    long sum = 0;
    for (int i = 0; i < 5; i++) { sum = 3 * sum + all(i, {{i, 2 * i, 7, 1}}, i + 0.5); both(sum); int y = 4; out(y); lies(y); }
    printf("%ld\n", sum);
}
