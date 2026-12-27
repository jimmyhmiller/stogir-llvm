#include <cstdio>
#include <stdexcept>
#define AI __attribute__((always_inline)) inline
struct D { const char*n; ~D(){ std::printf("~%s ", n);} };
AI int leaf(int a, signed char b) { return a * 3 + b; }
AI int branch(int a) { if (a > 5) return a - 5; if (a < 0) return -a; for (int i = 0; i < 3; i++) a += leaf(i, -1); return a; }
AI int mayThrow(int a) { if (a == 2) throw std::runtime_error("two"); return branch(a); }
AI int handles(int a) { D d{"handles"}; try { return mayThrow(a); } catch (std::exception &e) { std::printf("[%s] ", e.what()); return -100; } }
AI int fact(int n);
AI int fact(int n) { return n < 2 ? 1 : n * fact(n - 1); }
AI double mix(double x, float y, long z, int w, char c, short s, long p, long q, long r) { return x + y * z - w + c + s + p + q + r; }
struct Big { long a[5]; };
AI Big make(int k) { Big b; for (int i = 0; i < 5; i++) b.a[i] = k * i; return b; }
AI long sum(Big b) { long s = 0; for (long x : b.a) s += x; return s; }
extern "C" AI int seen(int x) { return x ^ 0x55; }
int (*take)(int) = branch;
__attribute__((noinline)) int outer(int n) {
  D d{"outer"}; int t = 0;
  for (int i = -2; i < n; i++) { t = t * 7 + branch(i) + handles(i); std::printf("%d\n", t); }
  t += fact(5) + (int)mix(1.5, 2.5f, 3, 4, 'a', -7, 1, 2, 3) + (int)sum(make(3)) + seen(t);
  return t;
}
int main() { std::printf("%d\n", outer(9)); std::printf("%d\n", take(8)); try { mayThrow(2); } catch (...) { std::puts("main"); } }
