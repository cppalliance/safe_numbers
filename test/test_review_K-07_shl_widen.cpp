// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-07 (S1): shl<overflow_policy::widen> sends its error set to
// BOOST_SAFE_NUMBERS_UNREACHABLE. Finding L04-F2-03; reproducer review/verdicts/L04-F2-03/min.cpp.
// Contract C.POLICY.WIDEN.2 (b) (Q-14): shl<widen> compiles and no call has undefined behavior.
// It returns the type widening_mul returns, computed by the checked left shift of the wider type,
// so an operand that the wider type rejects throws std::overflow_error whatever the policy of
// the operands is.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/config.hpp>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace boost::safe_numbers;
namespace int128 = boost::int128;

// Returns v through a volatile so the optimizer cannot see the operand
BOOST_NOINLINE auto hide(const std::uint8_t v) -> std::uint8_t
{
    volatile std::uint8_t x {v};
    return x;
}

// Calls shl<widen>, discards the result, then reports whether the count was 8 or more
BOOST_NOINLINE auto count_is_8_or_more(const u8 a, const u8 b) -> bool
{
    const auto res {shl<overflow_policy::widen>(a, b)};
    static_cast<void>(res);
    return static_cast<std::uint8_t>(b) >= 8U;
}

int handler_calls {0};

struct counting_handler
{
    template <typename T>
    auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        ++handler_calls;
        return value;
    }
};

// ------------------------------
// Result type and noexcept
// ------------------------------

template <typename Safe>
consteval auto check_signature() -> bool
{
    using shifted = decltype(shl<overflow_policy::widen>(std::declval<Safe>(), std::declval<Safe>()));
    using multiplied = decltype(widening_mul(std::declval<Safe>(), std::declval<Safe>()));

    static_assert(std::is_same_v<shifted, multiplied>);
    static_assert(!noexcept(shl<overflow_policy::widen>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(!noexcept(shl<overflow_policy::throw_exception>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shl<overflow_policy::saturate>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shl<overflow_policy::overflow_tuple>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shl<overflow_policy::checked>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shl<overflow_policy::strict>(std::declval<Safe>(), std::declval<Safe>())));

    static_assert(!noexcept(shr<overflow_policy::throw_exception>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shr<overflow_policy::saturate>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shr<overflow_policy::overflow_tuple>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shr<overflow_policy::checked>(std::declval<Safe>(), std::declval<Safe>())));
    static_assert(noexcept(shr<overflow_policy::strict>(std::declval<Safe>(), std::declval<Safe>())));

    return true;
}

static_assert(check_signature<u8>() && check_signature<u16>() && check_signature<u32>() && check_signature<u64>());
static_assert(check_signature<sat_u8>() && check_signature<sat_u64>());
static_assert(check_signature<strict_u8>() && check_signature<strict_u32>());
static_assert(check_signature<basic_u8<counting_handler>>() && check_signature<basic_u64<counting_handler>>());

static_assert(std::is_same_v<decltype(shl<overflow_policy::widen>(u8{}, u8{})), u16>);
static_assert(std::is_same_v<decltype(shl<overflow_policy::widen>(u64{}, u64{})), u128>);
static_assert(std::is_same_v<decltype(shl<overflow_policy::widen>(sat_u8{}, sat_u8{})), sat_u16>);

// Operands of two widths are still rejected
template <typename Left, typename Right>
concept can_widen_shift = requires (Left a, Right b) { shl<overflow_policy::widen>(a, b); };

static_assert(can_widen_shift<u8, u8>);
static_assert(!can_widen_shift<u8, u16> && !can_widen_shift<u32, u8> && !can_widen_shift<sat_u8, u8>);

// ------------------------------
// Constant evaluation
// ------------------------------

static_assert(shl<overflow_policy::widen>(u8{3U}, u8{7U}) == u16{384U});
static_assert(shl<overflow_policy::widen>(u8{1U}, u8{8U}) == u16{256U});
static_assert(shl<overflow_policy::widen>(u32{1U}, u32{62U}) == u64{UINT64_C(1) << 62});
static_assert(shl<overflow_policy::widen>(u64{1U}, u64{126U}) == u128{int128::uint128{1U} << 126});
static_assert(shl<overflow_policy::widen>(strict_u16{1U}, strict_u16{30U}) == strict_u32{UINT32_C(1) << 30});

template <auto Source>
concept constant_shift = requires { typename std::bool_constant<(static_cast<void>(Source()), true)>; };

static_assert(constant_shift<[] { return shl<overflow_policy::widen>(u8{1U}, u8{14U}); }>);
static_assert(!constant_shift<[] { return shl<overflow_policy::widen>(u8{1U}, u8{15U}); }>);
static_assert(!constant_shift<[] { return shl<overflow_policy::widen>(u8{0U}, u8{16U}); }>);

// ------------------------------
// Every pair of u8 against an integer model
// ------------------------------

// The error set of the left shift, applied to the digits of the wider type
auto model_bit_width(int128::uint128 value) -> int
{
    int width {0};
    while (value != int128::uint128{0U})
    {
        value >>= 1;
        ++width;
    }

    return width;
}

auto model_overflows(const int128::uint128 lhs, const int128::uint128 count, const int digits) -> bool
{
    return count >= int128::uint128{static_cast<std::uint32_t>(digits)} ||
           model_bit_width(lhs) + static_cast<int>(count) >= digits;
}

void test_exhaustive_u8()
{
    int failures {0};

    for (std::uint32_t a {0U}; a < 256U; ++a)
    {
        for (std::uint32_t b {0U}; b < 256U; ++b)
        {
            const u8 lhs {static_cast<std::uint8_t>(a)};
            const u8 rhs {static_cast<std::uint8_t>(b)};
            const auto overflows {model_overflows(int128::uint128{a}, int128::uint128{b}, 16)};

            try
            {
                const auto res {shl<overflow_policy::widen>(lhs, rhs)};
                if (overflows || static_cast<std::uint16_t>(res) != static_cast<std::uint16_t>(a << b))
                {
                    ++failures;
                }
            }
            catch (const std::overflow_error&)
            {
                if (!overflows)
                {
                    ++failures;
                }
            }
        }
    }

    BOOST_TEST_EQ(failures, 0);
}

// ------------------------------
// Boundaries of the wider types
// ------------------------------

template <typename Safe>
void test_boundaries()
{
    using basis = typename Safe::basis_type;
    using widened = decltype(shl<overflow_policy::widen>(Safe{}, Safe{}));
    using wide_basis = typename widened::basis_type;

    constexpr auto digits {static_cast<int>(sizeof(basis)) * 8};
    constexpr auto wide_digits {2 * digits};
    constexpr auto max {std::numeric_limits<basis>::max()};

    const std::array<basis, 6> values {{basis{0U}, basis{1U}, basis{2U}, basis{3U}, static_cast<basis>(max - 1U), max}};
    const std::array<basis, 13> counts {{basis{0U}, basis{1U}, static_cast<basis>(digits - 1), static_cast<basis>(digits),
                                         static_cast<basis>(digits + 1), static_cast<basis>(wide_digits - digits - 1),
                                         static_cast<basis>(wide_digits - 2), static_cast<basis>(wide_digits - 1),
                                         static_cast<basis>(wide_digits), static_cast<basis>(wide_digits + 1),
                                         static_cast<basis>(200U), static_cast<basis>(max - 1U), max}};

    for (const auto a : values)
    {
        for (const auto b : counts)
        {
            if (model_overflows(int128::uint128{a}, int128::uint128{b}, wide_digits))
            {
                BOOST_TEST_THROWS(static_cast<void>(shl<overflow_policy::widen>(Safe{a}, Safe{b})), std::overflow_error);
            }
            else
            {
                const auto expected {static_cast<wide_basis>(int128::uint128{a} << static_cast<int>(b))};
                BOOST_TEST(static_cast<wide_basis>(shl<overflow_policy::widen>(Safe{a}, Safe{b})) == expected);
            }
        }
    }
}

// The policy of the call wins over the policy of the operands
template <typename Safe>
void test_operand_policy()
{
    BOOST_TEST_THROWS(static_cast<void>(shl<overflow_policy::widen>(Safe{1U}, Safe{16U})), std::overflow_error);
    BOOST_TEST(static_cast<std::uint16_t>(shl<overflow_policy::widen>(Safe{3U}, Safe{7U})) == 384U);
}

int main()
{
    // Outside the error set the exact value comes back
    BOOST_TEST_EQ(static_cast<std::uint64_t>(shl<overflow_policy::widen>(u8{hide(3U)}, u8{hide(5U)})), 96U);

    // 3 << 7 is 384: return 384 or report an error
    {
        auto ok {false};

        try
        {
            const auto res {shl<overflow_policy::widen>(u8{hide(3U)}, u8{hide(7U)})};
            ok = static_cast<std::uint64_t>(res) == 384U;
        }
        catch (const std::overflow_error&)
        {
            ok = true;
        }

        BOOST_TEST(ok);
    }

    // After a call with count 200 returns normally, 200 >= 8 must still be true
    {
        auto ok {false};

        try
        {
            ok = count_is_8_or_more(u8{hide(1U)}, u8{hide(200U)});
        }
        catch (const std::overflow_error&)
        {
            ok = true;
        }

        BOOST_TEST(ok);
    }

    test_exhaustive_u8();
    test_boundaries<u8>();
    test_boundaries<u16>();
    test_boundaries<u32>();
    test_boundaries<u64>();

    test_operand_policy<sat_u8>();
    test_operand_policy<strict_u8>();
    test_operand_policy<basic_u8<counting_handler>>();
    BOOST_TEST_EQ(handler_calls, 0);

    return boost::report_errors();
}
