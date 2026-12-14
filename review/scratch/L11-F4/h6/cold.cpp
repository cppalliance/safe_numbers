// The page's examples in code GCC treats as executed once or cold (main, a namespace-scope
// initializer, a [[gnu::cold]] function, a catch handler), next to SN_USES other uses of the same
// operator on runtime values elsewhere in the translation unit.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>

using namespace boost::safe_numbers;

#if SN_OP == 1
using T = u32;
#define OP /
#define BAD (u32{10} / u32{0})
#elif SN_OP == 2
using T = u8;
#define OP +
#define BAD (u8{200} + u8{100})
#elif SN_OP == 3
using T = u32;
#define OP <<
#define BAD (u32{1} << u32{40})
#elif SN_OP == 4
using T = i32;
#define OP /
#define BAD (i32{INT32_MIN} / i32{-1})
#elif SN_OP == 5
using T = i32;
#define OP +
#define BAD (i32{INT32_MAX} + i32{1})
#elif SN_OP == 6
using T = u32;
#define OP *
#define BAD (u32{65536} * u32{65536})
#endif

#ifndef SN_USES
#define SN_USES 1
#endif
#if SN_USES >= 1
T use1(T a, T b) { return a OP b; }
#endif
#if SN_USES >= 2
T use2(T a, T b, T c) { return (a OP b) OP c; }
T use3(T a, T b) { return b OP a; }
#endif

#if SN_CTX == 1
int main()
{
    try { const auto r {BAD}; static_cast<void>(r); }
    catch (const std::exception& e) { std::printf("threw %s\n", e.what()); return 1; }
    return 0;
}
#elif SN_CTX == 2
int main() { const auto r {BAD}; return r == T {} ? 0 : 1; }
#elif SN_CTX == 3
const T g_value {BAD};
int main() { return g_value == T {} ? 0 : 1; }
#elif SN_CTX == 4
[[gnu::cold]] T report() { return BAD; }
int main(int argc, char**) { return argc > 5 ? (report() == T {} ? 0 : 1) : 0; }
#elif SN_CTX == 5
[[gnu::noinline]] void may_throw(int v) { if (v > 100) { throw std::runtime_error("x"); } }
T handler(int v)
{
    try { may_throw(v); }
    catch (const std::runtime_error&) { return BAD; }
    return T {};
}
int main(int argc, char**) { return handler(argc) == T {} ? 0 : 1; }
#elif SN_CTX == 6
T pick(int v)
{
    if (__builtin_expect(v > 100, 0)) { return BAD; }
    return T {};
}
int main(int argc, char**) { return pick(argc) == T {} ? 0 : 1; }
#elif SN_CTX == 7
// a test in the style the CAUTION of the page describes, in main
int main()
{
    int failures {0};
    const T x {};
    try { static_cast<void>(x OP x); } catch (const std::exception&) { }
    try { static_cast<void>(BAD); ++failures; } catch (const std::exception&) { }
    return failures;
}
#endif
