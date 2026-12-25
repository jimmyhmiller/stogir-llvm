// What clang asks of the math library through LLVM, tables that never change once made, and variables of a thread's own.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
struct Shape { virtual ~Shape() {} virtual double area() const = 0; };
struct Disc : Shape { double r; Disc(double r) : r(r) {} double area() const override { return 3 * r * r; } };
static double ask(double x) {
    static const double TABLE[4] = {std::acos(x), 2, 3, std::atan(x)};
    static const std::vector<double> more(4, x);
    return TABLE[int(x * 10) & 3] + more[int(x * 7) & 3];
}
thread_local struct Count { long all, big; Count() : all(1), big(2) {} } count;
thread_local static struct { long a, b, c; } plain;
template <class T> static void one(T x) {
    int e; T whole, part = std::modf(x * 9, &whole), m = std::frexp(x * 77, &e);
    printf("%.5f %.5f %.5f %.5f %.5f %.5f ", double(std::asin(x)), double(std::acos(x)), double(std::atan(x)), double(std::sinh(x)), double(std::cosh(x)), double(std::tanh(x)));
    printf("%.5f %.5f %.5f %.5f %d ", double(std::atan2(x, T(-2))), double(part), double(whole), double(m), e);
    printf("%ld %lld %ld %lld %.5f\n", std::lround(x * -5), std::llround(x * 25), std::lrint(x * -5), std::llrint(x * 25), double(std::sin(x) + std::cos(x)));
}
// A destructor that is the library's, called here and also told by its address.
static const std::string& said(int n) { static const std::string all = std::string(n, 'x') + " and more than fits in place"; return all; }
int main() {
    printf("%s\n", said(3).c_str());
    for (double x : {0.1, 0.5, 0.9}) { one(x); one(float(x)); count.all += lround(x * 10); plain.b += count.all; count.big += x > 0.4; }
    Shape* s = new Disc(ask(0.3));
    printf("%.5f %ld %ld %ld\n", s->area(), count.all, count.big, plain.b);
    delete s;
}
