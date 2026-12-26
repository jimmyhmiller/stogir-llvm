// Exceptions through functions that are put in place of their calls: what is cleaned up on the way and in which
// order, and which of the handlers, now all in one function, each comes to.
#include <cstdio>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#define APART __attribute__((noinline))
#define INTO inline __attribute__((always_inline))
static char told[4096];
static int at;
static void tell(char c) { if (at < 4000) told[at++] = c; }
static void say(const char *what, long n) { told[at] = 0; printf("%s %ld %s\n", what, n, told); at = 0; }
struct Leaves { char c; Leaves(char c) : c(c) { tell(c); } ~Leaves() { tell(c - 'a' + 'A'); } };
struct A { int n; virtual ~A() {} A(int n) : n(n) {} };
struct B : A { using A::A; };
struct C { long a, b, c; };
APART int may(int n) {
    switch (n % 8) { case 1: throw n; case 2: throw A(n); case 3: throw B(n); case 4: throw C{n, 2, 3}; case 5: throw std::runtime_error("five"); case 6: throw (const char *)"six"; case 7: throw 7.5; }
    return n;
}

// Only cleaned up within, and caught outside of it.
INTO int cleaned(int n) { Leaves a('a'); int r = may(n); Leaves b('b'); return r + may(n + 8); }
// Caught within if it is an int, or else on to whoever called.
INTO int ints(int n) { Leaves c('c'); try { Leaves d('d'); return cleaned(n); } catch (int x) { tell('1'); return 100 + x; } }
INTO int bases(int n) { try { Leaves e('e'); return ints(n) + 1; } catch (const A &a) { tell('2'); return 200 + a.n; } }
INTO int derived(int n) { try { return ints(n) + 2; } catch (const B &b) { tell('3'); return 300 + b.n; } }
APART int deep(int n) { try { Leaves f('f'); return bases(n) + 3; } catch (const C &c) { tell('4'); return 400 + (int)c.a; } catch (const std::exception &e) { tell('5'); return 500 + e.what()[0]; } }
APART int order(int n) { try { return derived(n); } catch (const A &a) { tell('6'); return 600 + a.n; } catch (...) { tell('7'); return 700; } }
// All of it goes through one that says nothing of exceptions.
APART int plain(int n) { return bases(n) * 2 + derived(n); }
// No handler here at all: only what is put in it has some.
APART int bare(int n) { return ints(n) + ints(n + 16); }

// Thrown again, and another thrown while one is handled.
INTO int again(int n) { try { return may(n); } catch (int) { Leaves g('g'); throw; } catch (const A &a) { Leaves h('h'); throw C{a.n, 0, 0}; } }
APART int twice(int n) { try { try { return again(n); } catch (const C &c) { tell('8'); throw (int)c.a; } } catch (int x) { tell('9'); return 800 + x; } }

// What says it throws nothing may still have handlers, and calls that throw within them.
INTO int quiet(int n) noexcept { try { return cleaned(n); } catch (int x) { return x; } catch (...) { tell('0'); return -1; } }
APART int quiets(int n) { Leaves i('i'); int r = 0; for (int k = 0; k < 9; k++) r = r * 3 + quiet(n + k); return r; }

// In a loop, with values that change before the call and are wanted after it is thrown from.
APART long rounds(int n) {
    long sum = 0; int caught = 0; double d = 1;
    for (int i = 0; i < n; i++) { sum += i; d *= 1.5; try { sum += ints(i); caught ^= i; } catch (const A &a) { sum = sum * 3 + a.n; d -= 1; } catch (...) { sum ^= caught; if (i % 5 == 4) continue; } sum += (long)d & 7; }
    return sum;
}
// Out of a lambda, a container and what owns memory.
template <class F> INTO int within(F f, int n) { auto p = std::make_unique<int>(n); std::string s = "a string that is long enough to be apart " + std::to_string(n); try { return f(*p) + (int)s.size(); } catch (const char *t) { return t[0] + *p; } }
APART int lambdas(int n) { std::vector<std::string> v; try { return within([&](int k) { v.push_back(std::to_string(k)); int r = cleaned(k); v.push_back("x"); return r; }, n) + (int)v.size() * 1000; } catch (int x) { return x + (int)v.size() * 10000; } catch (const std::exception &e) { return (int)v.size() * 20000 + e.what()[1]; } }
APART int sizes(std::vector<int> &v, int k) { try { return v.at(k) + v.at(k + 1); } catch (const std::out_of_range &) { tell('o'); return -k; } }

// Constructed in part: only what was is ended.
struct Parts { Leaves j{'j'}; int n; Leaves k{'k'}; Parts(int n) : n(may(n)) {} };
INTO int parts(int n) { Parts p(n); return p.n; }
APART int partly(int n) { Leaves l('l'); try { return parts(n) + parts(n / 8); } catch (int x) { return x; } }

struct Late { ~Late() { tell(std::uncaught_exceptions() ? 'u' : 'n'); try { may(1); } catch (int) { tell('w'); } } };
INTO int late(int n) { Late z; return may(n); }
APART int lates(int n) { try { return late(n); } catch (int x) { return x; } catch (const A &) { return -2; } }

template <class F> void all(const char *what, F f) { for (int n = 0; n < 24; n++) { long r; try { r = f(n); } catch (int x) { tell('!'); r = x; } catch (const A &a) { tell('?'); r = a.n; } catch (const C &c) { tell('#'); r = c.a; } catch (const std::exception &) { tell('%'); r = -5; } catch (...) { tell('*'); r = -9; } say(what, r); } }
int main() {
    all("deep", deep); all("order", order); all("plain", plain); all("bare", bare); all("twice", twice); all("quiets", quiets);
    all("rounds", rounds); all("lambdas", lambdas); all("partly", partly); all("lates", lates);
    std::vector<int> v{1, 2, 3, 4}; for (int k = 0; k < 6; k++) say("sizes", sizes(v, k));
}
