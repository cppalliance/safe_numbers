// noexcept table (C.POLICY.NOEXCEPT.1/2, C.HANDLER.NOEXCEPT.1) on the 128-bit forms.
#include <boost/safe_numbers.hpp>
#include "oracle/recording_handler.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

struct nx_handler
{
    template <class T>
    constexpr auto on_error(error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using hu = basic_u128<sn::recording_throw_handler>;
using hi = basic_i128<sn::recording_throw_handler>;
using nu = basic_u128<nx_handler>;
using ni = basic_i128<nx_handler>;

static int fails {0};

#define EXPECT_NX(expr, want) \
    do \
    { \
        if (noexcept(expr) != (want)) \
        { \
            std::printf("VIOLATION: noexcept(%s) is %s, expected %s\n", #expr, noexcept(expr) ? "true" : "false", (want) ? "true" : "false"); \
            ++fails; \
        } \
    } while (0)

template <class T>
void arith_ops(const bool arith, const bool divv, const char* name)
{
    T a {};
    T b {};
    std::printf("-- %s\n", name);
    EXPECT_NX(a + b, arith);
    EXPECT_NX(a - b, arith);
    EXPECT_NX(a * b, arith);
    EXPECT_NX(a / b, divv);
    EXPECT_NX(a % b, divv);
    EXPECT_NX(a += b, arith);
    EXPECT_NX(a -= b, arith);
    EXPECT_NX(a *= b, arith);
    EXPECT_NX(a /= b, divv);
    EXPECT_NX(a %= b, divv);
    EXPECT_NX(++a, arith);
    EXPECT_NX(a++, arith);
    EXPECT_NX(--a, arith);
    EXPECT_NX(a--, arith);
    EXPECT_NX(+a, true);
    EXPECT_NX(a == b, true);
    EXPECT_NX(a < b, true);
    EXPECT_NX(a <=> b, true);
    // named functions
    EXPECT_NX(saturating_add(a, b), true);
    EXPECT_NX(saturating_sub(a, b), true);
    EXPECT_NX(saturating_mul(a, b), true);
    EXPECT_NX(saturating_div(a, b), false);
    EXPECT_NX(saturating_mod(a, b), false);
    EXPECT_NX(overflowing_add(a, b), true);
    EXPECT_NX(overflowing_sub(a, b), true);
    EXPECT_NX(overflowing_mul(a, b), true);
    EXPECT_NX(overflowing_div(a, b), false);
    EXPECT_NX(overflowing_mod(a, b), false);
    EXPECT_NX(checked_add(a, b), true);
    EXPECT_NX(checked_sub(a, b), true);
    EXPECT_NX(checked_mul(a, b), true);
    EXPECT_NX(checked_div(a, b), true);
    EXPECT_NX(checked_mod(a, b), true);
    EXPECT_NX(strict_add(a, b), true);
    EXPECT_NX(strict_sub(a, b), true);
    EXPECT_NX(strict_mul(a, b), true);
    EXPECT_NX(strict_div(a, b), true);
    EXPECT_NX(strict_mod(a, b), true);
    // generic
    EXPECT_NX(add<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(sub<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(mul<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(boost::safe_numbers::div<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(mod<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(add<overflow_policy::saturate>(a, b), true);
    EXPECT_NX(sub<overflow_policy::saturate>(a, b), true);
    EXPECT_NX(mul<overflow_policy::saturate>(a, b), true);
    EXPECT_NX(boost::safe_numbers::div<overflow_policy::saturate>(a, b), false);
    EXPECT_NX(mod<overflow_policy::saturate>(a, b), false);
    EXPECT_NX(add<overflow_policy::overflow_tuple>(a, b), true);
    EXPECT_NX(mul<overflow_policy::overflow_tuple>(a, b), true);
    EXPECT_NX(boost::safe_numbers::div<overflow_policy::overflow_tuple>(a, b), false);
    EXPECT_NX(mod<overflow_policy::overflow_tuple>(a, b), false);
    EXPECT_NX(add<overflow_policy::checked>(a, b), true);
    EXPECT_NX(mul<overflow_policy::checked>(a, b), true);
    EXPECT_NX(boost::safe_numbers::div<overflow_policy::checked>(a, b), true);
    EXPECT_NX(mod<overflow_policy::checked>(a, b), true);
    EXPECT_NX(add<overflow_policy::strict>(a, b), true);
    EXPECT_NX(mul<overflow_policy::strict>(a, b), true);
    EXPECT_NX(boost::safe_numbers::div<overflow_policy::strict>(a, b), true);
    EXPECT_NX(mod<overflow_policy::strict>(a, b), true);
}

template <class T>
void unsigned_only(const bool arith)
{
    T a {};
    T b {};
    EXPECT_NX(a << b, arith);
    EXPECT_NX(a >> b, arith);
    EXPECT_NX(a <<= b, arith);
    EXPECT_NX(a >>= b, arith);
    EXPECT_NX(~a, true);
    EXPECT_NX(a & b, true);
    EXPECT_NX(a | b, true);
    EXPECT_NX(a ^ b, true);
    EXPECT_NX(a &= b, true);
    EXPECT_NX(a |= b, true);
    EXPECT_NX(a ^= b, true);
    EXPECT_NX(saturating_shl(a, b), true);
    EXPECT_NX(saturating_shr(a, b), true);
    EXPECT_NX(overflowing_shl(a, b), true);
    EXPECT_NX(overflowing_shr(a, b), true);
    EXPECT_NX(checked_shl(a, b), true);
    EXPECT_NX(checked_shr(a, b), true);
    EXPECT_NX(strict_shl(a, b), true);
    EXPECT_NX(strict_shr(a, b), true);
    EXPECT_NX(shl<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(shr<overflow_policy::throw_exception>(a, b), false);
    EXPECT_NX(shl<overflow_policy::saturate>(a, b), true);
    EXPECT_NX(shr<overflow_policy::checked>(a, b), true);
}

template <class T>
void signed_only(const bool arith)
{
    T a {};
    EXPECT_NX(-a, arith);
}

int main()
{
    arith_ops<u128>(false, false, "u128");
    unsigned_only<u128>(false);
    arith_ops<i128>(false, false, "i128");
    signed_only<i128>(false);

    arith_ops<sat_u128>(true, false, "sat_u128");
    unsigned_only<sat_u128>(true);
    arith_ops<sat_i128>(true, false, "sat_i128");
    signed_only<sat_i128>(true);

    arith_ops<strict_u128>(true, true, "strict_u128");
    unsigned_only<strict_u128>(true);
    arith_ops<strict_i128>(true, true, "strict_i128");
    signed_only<strict_i128>(true);

    arith_ops<hu>(false, false, "basic_u128<throwing handler>");
    unsigned_only<hu>(false);
    arith_ops<hi>(false, false, "basic_i128<throwing handler>");
    signed_only<hi>(false);

    arith_ops<nu>(true, true, "basic_u128<noexcept handler>");
    unsigned_only<nu>(true);
    arith_ops<ni>(true, true, "basic_i128<noexcept handler>");
    signed_only<ni>(true);

    // conversions
    {
        u128 a {};
        i128 b {};
        EXPECT_NX(static_cast<boost::int128::uint128>(a), true);
        EXPECT_NX(static_cast<boost::int128::int128>(b), true);
        EXPECT_NX(static_cast<std::uint64_t>(a), false);
        EXPECT_NX(static_cast<std::int64_t>(b), false);
    }
    std::printf("fails=%d\n", fails);
    return fails != 0 ? 1 : 0;
}
