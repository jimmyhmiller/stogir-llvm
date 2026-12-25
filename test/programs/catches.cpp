// Which handler an exception comes to, where the calls that throw are alike, are copied by
// the optimizer, or are near others that have none.
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
struct Base { int n; explicit Base(int n) : n(n) {} virtual ~Base() {} };
struct Derived : Base { using Base::Base; };
struct Other { std::string said; };
static int ended;
struct Guard { int by; explicit Guard(int by) : by(by) {} ~Guard() { ended += by; } };
__attribute__((noinline)) int may(int n) {
    switch (n % 7) {
        case 1: throw n;
        case 2: throw Derived(n);
        case 3: throw Base(n);
        case 4: throw Other{"other " + std::to_string(n)};
        case 5: throw std::out_of_range("out");
        case 6: throw (const char*)"text";
    }
    return n;
}
// The same call under handlers of different types: they are not one call.
static int alike(int n, int which) {
    if (which == 0) { try { return may(n); } catch (int x) { return 1000 + x; } }
    if (which == 1) { try { return may(n); } catch (const Derived& d) { return 2000 + d.n; } }
    if (which == 2) { try { return may(n); } catch (const Base& b) { return 3000 + b.n; } }
    if (which == 3) { try { return may(n); } catch (const Other& o) { return 4000 + (int)o.said.size(); } }
    try { return may(n); } catch (const std::exception& e) { return 5000 + e.what()[0]; } catch (const char* s) { return 6000 + s[0]; }
}
static int outer(int n, int which) {
    Guard g(1);
    try { return alike(n, which); }
    catch (int x) { return -x; }
    catch (Base& b) { return -100 - b.n; }
    catch (...) { return -200; }
}
// A short loop of a known length, which is unrolled, with a handler inside it.
static int loop() {
    int sum = 0;
    for (int i = 0; i < 6; i++) {
        Guard g(100);
        try { sum += may(i); } catch (const Derived& d) { sum += 10 * d.n; continue; } catch (int x) { sum += 100 * x; } catch (const Other&) { sum += 7; }
        catch (const std::runtime_error&) { sum += 1; } catch (const std::logic_error&) { sum += 2; } catch (Base&) { sum += 5; }
    }
    return sum;
}
static int again(int n) {
    try {
        try { may(n); } catch (Base& b) { b.n += 50; throw; }
        may(0);
    } catch (Derived& d) { return d.n; } catch (Base& b) { return -b.n; } catch (int) { return 77; } catch (...) { return 88; }
    return 0;
}
// One that cleans up only, between two that catch.
static std::string through(int n) {
    std::string a = "a long enough string that it has memory of its own";
    std::vector<std::string> all(3, a);
    try { Guard g(10000); all.push_back(std::to_string(may(n))); return all.back(); }
    catch (const Other& o) { return o.said + std::to_string(all.size()); }
}
static int quiet(int n) noexcept { try { return may(n); } catch (...) { return n; } }
int main() {
    for (int n = 0; n < 14; n++) {
        for (int which = 0; which < 5; which++) printf("%d ", outer(n, which));
        printf("again %d quiet %d ", again(n), quiet(n));
        try { printf("%s\n", through(n).c_str()); } catch (const char* s) { printf("%s\n", s); } catch (const std::logic_error& e) { printf("%s\n", e.what()); } catch (int x) { printf("int %d\n", x); } catch (const Base& b) { printf("base %d\n", b.n); }
    }
    printf("%d %d\n", loop(), ended);
}
