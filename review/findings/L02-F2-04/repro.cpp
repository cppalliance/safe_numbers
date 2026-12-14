// L02-F2-04: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, valid code that guards a u128 / i128
// operation with a quotient or remainder test does not build when the operands are constants
// that fail the guard. The guarded operation is never executed, and the 64-bit twin builds.
//
// One case per build: -DSN_CASE=<1..5>, -DSN_TWIN=1 for the 64-bit twin, 0 for the 128-bit form.
// The program runs the function, checks that no exception is thrown and that the value is the
// one the guard selects, and returns 0. The violation is that the 128-bit form does not build
// with the checks on (see run.sh).

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

#ifndef SN_CASE
#  define SN_CASE 1
#endif
#ifndef SN_TWIN
#  define SN_TWIN 0
#endif

#if SN_TWIN
using uns = u64;
using sig = i64;
// 2^40, 2^62
inline constexpr uns big_u {std::uint64_t {1} << 40};
inline constexpr sig big_s {std::int64_t {1} << 62};
#else
using uns = u128;
using sig = i128;
// 2^104, 2^126
inline constexpr uns big_u {boost::int128::uint128 {std::uint64_t {1} << 40, 0U}};
inline constexpr sig big_s {boost::int128::int128 {std::int64_t {1} << 62, 0U}};
#endif

template <class T>
constexpr T lit(const int v)
{
    return T {static_cast<typename T::basis_type>(v)};
}

#if SN_CASE == 1

// The product when it fits, otherwise the maximum. The guard is the documented overflow test
// (verification.adoc: overflow exactly when b != 0 and a > floor(MAX / b)).
template <class T>
[[gnu::always_inline]] inline T mul_or_max(const T a, const T b)
{
    if (b == T {} || a <= std::numeric_limits<T>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<T>::max();
}

[[gnu::noinline]] uns operation()
{
    return mul_or_max(big_u, big_u); // the square does not fit: the guard is false
}

constexpr auto expected {std::numeric_limits<uns>::max()};

#elif SN_CASE == 2

// Append a decimal zero while there is room.
[[gnu::noinline]] uns operation()
{
    auto v {std::numeric_limits<uns>::max()};
    const auto ten {lit<uns>(10)};
    if (v <= std::numeric_limits<uns>::max() / ten)
    {
        v = v * ten;
    }
    return v;
}

constexpr auto expected {std::numeric_limits<uns>::max()};

#elif SN_CASE == 3

// a - b * c, only when a / b >= c (which implies a >= b * c for b > 0).
[[gnu::noinline]] uns operation()
{
    const auto a {lit<uns>(5)};
    const auto b {lit<uns>(2)};
    const auto c {lit<uns>(3)};
    if (a / b >= c)
    {
        return a - b * c;
    }
    return uns {};
}

constexpr auto expected {uns {}};

#elif SN_CASE == 4

// Signed product of two positive values when it fits, otherwise the maximum.
template <class T>
[[gnu::always_inline]] inline T mul_or_max(const T a, const T b)
{
    if (b == T {} || a <= std::numeric_limits<T>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<T>::max();
}

[[gnu::noinline]] sig operation()
{
    return mul_or_max(big_s, lit<sig>(3)); // 3 * 2^126 (3 * 2^62 for the twin) does not fit
}

constexpr auto expected {std::numeric_limits<sig>::max()};

#elif SN_CASE == 5

// Case 1 written without a template, with the operands spelled at the call.
[[gnu::always_inline]] inline uns mul_or_max(const uns a, const uns b)
{
    if (b == uns {} || a <= std::numeric_limits<uns>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<uns>::max();
}

#if SN_TWIN
[[gnu::noinline]] auto operation() { return mul_or_max(u64 {UINT64_C(1) << 40}, u64 {UINT64_C(1) << 40}); }
#else
[[gnu::noinline]] auto operation()
{
    return mul_or_max(u128 {boost::int128::uint128 {UINT64_C(1) << 40, 0U}}, u128 {boost::int128::uint128 {UINT64_C(1) << 40, 0U}});
}
#endif

constexpr auto expected {std::numeric_limits<uns>::max()};

#else
#  error "SN_CASE must be 1..5"
#endif

int main()
{
    try
    {
        const auto r {operation()};
        if (r == expected)
        {
            std::printf("case %d (%s): no error at runtime, the guard selects the expected value\n", SN_CASE, SN_TWIN ? "64-bit twin" : "128-bit");
            return 0;
        }
        std::printf("case %d (%s): unexpected value\n", SN_CASE, SN_TWIN ? "64-bit twin" : "128-bit");
        return 2;
    }
    catch (const std::exception& e)
    {
        std::printf("case %d (%s): unexpected exception \"%s\"\n", SN_CASE, SN_TWIN ? "64-bit twin" : "128-bit", e.what());
        return 2;
    }
}
