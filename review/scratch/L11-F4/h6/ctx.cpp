// The page's first example (u32{10} / u32{0}) and its second (u8{200} + u8{100}) in different
// code contexts. Each must be a build error with the macro on GCC.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <stdexcept>
#include <vector>
#include <string>
#include <functional>

using namespace boost::safe_numbers;

#ifndef SN_OP
#define SN_OP 1
#endif
#if SN_OP == 1
#define BAD (u32 {10} / u32 {0})
using R = u32;
#elif SN_OP == 2
#define BAD (u8 {200} + u8 {100})
using R = u8;
#elif SN_OP == 3
#define BAD (u32 {1} << u32 {40})
using R = u32;
#elif SN_OP == 4
#define BAD (i32 {INT32_MIN} / i32 {-1})
using R = i32;
#endif

#if SN_CASE == 1
// directly in main
int main() { const auto r {BAD}; return r == R {} ? 0 : 1; }
#elif SN_CASE == 2
// in main inside try / catch (the shape of a test that expects the exception)
int main()
{
    try { const auto r {BAD}; static_cast<void>(r); }
    catch (const std::exception&) { return 0; }
    return 1;
}
#elif SN_CASE == 3
// dynamic initializer of a namespace-scope variable
const R g_value {BAD};
int main() { return g_value == R {} ? 0 : 1; }
#elif SN_CASE == 4
// a cold function
[[gnu::cold]] R report() { return BAD; }
int main(int argc, char**) { return argc > 5 ? (report() == R {} ? 0 : 1) : 0; }
#elif SN_CASE == 5
// a catch handler
[[gnu::noinline]] void may_throw(int v) { if (v > 100) { throw std::runtime_error("x"); } }
[[gnu::noinline]] R handler(int v)
{
    try { may_throw(v); }
    catch (const std::runtime_error&) { return BAD; }
    return R {};
}
int main(int argc, char**) { return handler(argc) == R {} ? 0 : 1; }
#elif SN_CASE == 6
// a lambda called once
int main(int argc, char**)
{
    const auto f {[] { return BAD; }};
    return argc > 5 ? (f() == R {} ? 0 : 1) : 0;
}
#elif SN_CASE == 7
// a lambda stored in std::function
int main(int argc, char**)
{
    const std::function<R()> f {[] { return BAD; }};
    return argc > 5 ? (f() == R {} ? 0 : 1) : 0;
}
#elif SN_CASE == 8
// a constructor
struct config
{
    R value;
    config() : value {BAD} {}
};
int main() { const config c; return c.value == R {} ? 0 : 1; }
#elif SN_CASE == 9
// default member initializer
struct config
{
    R value {BAD};
};
int main() { const config c; return c.value == R {} ? 0 : 1; }
#elif SN_CASE == 10
// static local
R& cached() { static R v {BAD}; return v; }
int main() { return cached() == R {} ? 0 : 1; }
#elif SN_CASE == 11
// an unlikely branch
[[gnu::noinline]] R pick(int v)
{
    if (v > 100) [[unlikely]] { return BAD; }
    return R {};
}
int main(int argc, char**) { return pick(argc) == R {} ? 0 : 1; }
#elif SN_CASE == 12
// a member function of a class template
template <class T>
struct box
{
    T v;
    [[nodiscard]] T bad() const { return BAD; }
};
int main(int argc, char**) { const box<R> b {R {}}; return argc > 5 ? (b.bad() == R {} ? 0 : 1) : 0; }
#elif SN_CASE == 13
// a function with live locals that have destructors
[[gnu::noinline]] R with_locals(const char* s)
{
    std::string name {s};
    std::vector<int> v {1, 2, 3};
    const auto r {BAD};
    std::printf("%s %zu\n", name.c_str(), v.size());
    return r;
}
int main(int, char** argv) { return with_locals(argv[0]) == R {} ? 0 : 1; }
#elif SN_CASE == 14
// a noexcept function
[[gnu::noinline]] R quiet() noexcept { return BAD; }
int main() { return quiet() == R {} ? 0 : 1; }
#elif SN_CASE == 15
// a static (internal) function called from two places
static R twice() { return BAD; }
int main(int argc, char**) { return (argc > 5 ? twice() : twice() + R {}) == R {} ? 0 : 1; }
#elif SN_CASE == 16
// an inline function that is never called (no code is emitted for it)
inline R never_called() { return BAD; }
int main() { return 0; }
#endif
