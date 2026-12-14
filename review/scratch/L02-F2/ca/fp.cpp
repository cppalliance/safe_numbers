// One guarded operation per build (-DSN_CASE=n). Every function is valid at runtime.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>
using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;

#ifndef SN_CASE
#define SN_CASE 1
#endif

#if SN_CASE == 1
// u128: multiply only when the product fits
[[gnu::always_inline]] inline u128 mul_or_max(const u128 a, const u128 b)
{
    if (b == u128 {} || a <= std::numeric_limits<u128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<u128>::max();
}
[[gnu::noinline]] auto f() { return mul_or_max(u128 {U {UINT64_C(1) << 40, 0U}}, u128 {U {UINT64_C(1) << 40, 0U}}); }
#elif SN_CASE == 2
// u64 twin
[[gnu::always_inline]] inline u64 mul_or_max(const u64 a, const u64 b)
{
    if (b == u64 {} || a <= std::numeric_limits<u64>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<u64>::max();
}
[[gnu::noinline]] auto f() { return mul_or_max(u64 {UINT64_C(1) << 40}, u64 {UINT64_C(1) << 40}); }
#elif SN_CASE == 3
// u128, small divisor (b.high == 0)
[[gnu::always_inline]] inline u128 mul_or_max(const u128 a, const u128 b)
{
    if (b == u128 {} || a <= std::numeric_limits<u128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<u128>::max();
}
[[gnu::noinline]] auto f() { return mul_or_max(std::numeric_limits<u128>::max(), u128 {U {2U}}); }
#elif SN_CASE == 4
// i128: multiply only when the product fits (positive operands)
[[gnu::always_inline]] inline i128 mul_or_max(const i128 a, const i128 b)
{
    if (b == i128 {} || a <= std::numeric_limits<i128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<i128>::max();
}
[[gnu::noinline]] auto f() { return mul_or_max(i128 {I {INT64_C(1) << 62, 0U}}, i128 {I {3}}); }
#elif SN_CASE == 5
// i64 twin of case 4
[[gnu::always_inline]] inline i64 mul_or_max(const i64 a, const i64 b)
{
    if (b == i64 {} || a <= std::numeric_limits<i64>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<i64>::max();
}
[[gnu::noinline]] auto f() { return mul_or_max(i64 {INT64_C(1) << 62}, i64 {3}); }
#elif SN_CASE == 6
// u128: plain if in the caller, no helper
[[gnu::noinline]] auto f()
{
    const u128 a {U {UINT64_C(1) << 40, 0U}};
    const u128 b {U {UINT64_C(1) << 40, 0U}};
    if (a <= std::numeric_limits<u128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<u128>::max();
}
#elif SN_CASE == 7
// u128: guard by checked_mul (no division)
[[gnu::noinline]] auto f()
{
    const u128 a {U {UINT64_C(1) << 40, 0U}};
    const u128 b {U {UINT64_C(1) << 40, 0U}};
    if (checked_mul(a, b).has_value())
    {
        return a * b;
    }
    return std::numeric_limits<u128>::max();
}
#elif SN_CASE == 8
// u128: subtract the remainder only when it is smaller (guard by %)
[[gnu::noinline]] auto f()
{
    const u128 a {U {5U}};
    const u128 m {U {7U}};
    const u128 c {U {6U}};
    if (c % m <= a)
    {
        return a - c;
    }
    return u128 {};
}
#elif SN_CASE == 9
// u64 twin of case 8
[[gnu::noinline]] auto f()
{
    const u64 a {5U};
    const u64 m {7U};
    const u64 c {6U};
    if (c % m <= a)
    {
        return a - c;
    }
    return u64 {};
}
#elif SN_CASE == 10
// u128: shift only when the quotient says there is room (guard by /)
[[gnu::noinline]] auto f()
{
    const u128 a {U {UINT64_C(1) << 60, 0U}};
    const u128 s {U {8U}};
    if (a <= std::numeric_limits<u128>::max() / u128 {U {512U}})
    {
        return a << s;
    }
    return u128 {};
}
#elif SN_CASE == 11
// i128: add only when there is room (guard written with a quotient)
[[gnu::noinline]] auto f()
{
    const i128 a {std::numeric_limits<I>::max()};
    const i128 b {I {10}};
    if (a / b < i128 {I {1000}})
    {
        return a + b;
    }
    return a;
}
#elif SN_CASE == 12
// u128: average of two values, subtracting the smaller half (guard by /)
[[gnu::noinline]] auto f()
{
    const u128 total {U {7U}};
    const u128 parts {U {2U}};
    const u128 used {U {5U}};
    if (total / parts >= used)
    {
        return total / parts - used;
    }
    return u128 {};
}
#elif SN_CASE == 13
// u128: scale by 10 while the value has room (decimal shift), constant start value
[[gnu::noinline]] auto f()
{
    u128 v {std::numeric_limits<U>::max()};
    const u128 ten {U {10U}};
    if (v <= std::numeric_limits<u128>::max() / ten)
    {
        v = v * ten;
    }
    return v;
}
#elif SN_CASE == 14
// u128: a - b * c only when a / b >= c (sufficient for b > 0)
[[gnu::noinline]] auto f()
{
    const u128 a {U {5U}};
    const u128 b {U {2U}};
    const u128 c {U {3U}};
    if (a / b >= c)
    {
        return a - b * c;
    }
    return u128 {};
}
#elif SN_CASE == 15
// u64 twin of case 14
[[gnu::noinline]] auto f()
{
    const u64 a {5U};
    const u64 b {2U};
    const u64 c {3U};
    if (a / b >= c)
    {
        return a - b * c;
    }
    return u64 {};
}
#elif SN_CASE == 16
// u64 with a guard the optimizer cannot see through (out-of-line predicate)
[[gnu::noinline]] bool product_fits(const u64 a, const u64 b)
{
    return b == u64 {} || a <= std::numeric_limits<u64>::max() / b;
}
[[gnu::noinline]] auto f()
{
    const u64 a {UINT64_C(1) << 40};
    const u64 b {UINT64_C(1) << 40};
    if (product_fits(a, b))
    {
        return a * b;
    }
    return std::numeric_limits<u64>::max();
}
#endif

int main()
{
    try
    {
        const auto r {f()};
        static_cast<void>(r);
        std::puts("returned");
    }
    catch (const std::exception& e)
    {
        std::printf("threw %s\n", e.what());
    }
    return 0;
}
