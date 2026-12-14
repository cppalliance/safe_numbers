// gcc-ca false-positive probes: valid 128-bit code with constant operands, guarded or looped.
// Every function is valid at runtime (no operation fails), so the TU must build and return 0.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <limits>
using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;

[[gnu::always_inline]] inline u128 guarded_sub(const u128 a, const u128 b)
{
    if (a >= b)
    {
        return a - b;
    }
    return b - a;
}

[[gnu::always_inline]] inline u128 guarded_mul(const u128 a, const u128 b)
{
    if (b == u128 {} || a <= std::numeric_limits<u128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<u128>::max();
}

[[gnu::always_inline]] inline u128 guarded_shl(const u128 a, const u128 s)
{
    if (s < u128 {U {128U}} && u128 {U {static_cast<unsigned>(bit_width(a))}} + s < u128 {U {128U}})
    {
        return a << s;
    }
    return u128 {};
}

[[gnu::always_inline]] inline i128 guarded_add(const i128 a, const i128 b)
{
    if (b > i128 {} && a > std::numeric_limits<i128>::max() - b)
    {
        return std::numeric_limits<i128>::max();
    }
    if (b < i128 {} && a < std::numeric_limits<i128>::min() - b)
    {
        return std::numeric_limits<i128>::min();
    }
    return a + b;
}

[[gnu::always_inline]] inline i128 guarded_neg_mul(const i128 a)
{
    // (-1) * a overflows only for MIN
    if (a == std::numeric_limits<i128>::min())
    {
        return std::numeric_limits<i128>::max();
    }
    return a * i128 {I {-1}};
}

[[gnu::noinline]] u128 t1() { return guarded_sub(u128 {U {1U}}, u128 {U {2U}}); }
[[gnu::noinline]] u128 t2() { return guarded_mul(u128 {U {UINT64_C(1) << 40, 0U}}, u128 {U {UINT64_C(1) << 40, 0U}}); }
[[gnu::noinline]] u128 t3() { return guarded_shl(u128 {U {1U}}, u128 {U {200U}}); }
[[gnu::noinline]] u128 t4() { return guarded_shl(u128 {std::numeric_limits<U>::max()}, u128 {U {0U}}); }
[[gnu::noinline]] i128 t5() { return guarded_add(std::numeric_limits<i128>::max(), i128 {I {1}}); }
[[gnu::noinline]] i128 t6() { return guarded_add(std::numeric_limits<i128>::min(), i128 {I {-1}}); }
[[gnu::noinline]] i128 t7() { return guarded_neg_mul(std::numeric_limits<i128>::min()); }

// 33! is the largest factorial below 2^128
[[gnu::noinline]] u128 t8()
{
    u128 f {U {1U}};
    for (unsigned i {2}; i <= 33; ++i)
    {
        f *= u128 {U {i}};
    }
    return f;
}

// 2^126 by repeated doubling, then down again
[[gnu::noinline]] i128 t9()
{
    i128 p {I {1}};
    for (int i {0}; i < 126; ++i)
    {
        p *= i128 {I {2}};
    }
    for (int i {0}; i < 126; ++i)
    {
        p -= p / i128 {I {2}};
    }
    return p;
}

// countdown to exactly zero
[[gnu::noinline]] u128 t10()
{
    u128 n {U {10U}};
    while (n != u128 {})
    {
        n -= u128 {U {1U}};
    }
    return n;
}

[[gnu::noinline]] u128 t11(const bool flag)
{
    const u128 big {flag ? std::numeric_limits<U>::max() : U {1U}};
    const u128 factor {flag ? U {1U} : U {1000U}};
    return big * factor;
}

int main()
{
    const auto a {t1()};
    const auto b {t2()};
    const auto c {t3()};
    const auto d {t4()};
    const auto e {t5()};
    const auto f {t6()};
    const auto g {t7()};
    const auto h {t8()};
    const auto i {t9()};
    const auto j {t10()};
    const auto k {t11(true)};
    const auto l {t11(false)};
    const bool ok {a == u128 {U {1U}} && b == std::numeric_limits<u128>::max() && c == u128 {} && d == u128 {} &&
                   e == std::numeric_limits<i128>::max() && f == std::numeric_limits<i128>::min() && g == std::numeric_limits<i128>::max() &&
                   h == u128 {U {UINT64_C(0x688589CC0E9505E2), UINT64_C(0xF2FEE5580000000)}} && i == i128 {I {1}} && j == u128 {} &&
                   k == std::numeric_limits<u128>::max() && l == u128 {U {1000U}}};
    std::printf(ok ? "all valid\n" : "VALUE MISMATCH\n");
    return ok ? 0 : 1;
}
