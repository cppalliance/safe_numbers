// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP

#include <boost/safe_numbers/detail/compile_assert.hpp>
#include <boost/int128/int128.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE
#include <cstdint>
#include <limits>
#include <type_traits>
#endif

// The checks of the integer operators. A check fires only when its operands are constants and the
// condition itself is a constant, so a condition the compiler does not fold can not stop a build.
// Guarding the operands keeps a range known at run time from deciding the condition on its own.
//
//   BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a)
//   BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b)
//
// __builtin_constant_p is always 0 for a 128-bit class object, so those are named by their two words.
//
// BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE marks the internal functions between an operator and its check:
// they are always inlined while the feature is active, so the operands reach the check as constants.
// BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC marks the functions a user calls. Only Clang needs the
// attribute there. GCC would refuse to take their address at -O1, and would report run-time operands
// in a caller that is compiled with optimize("O0").
#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE __attribute__((__always_inline__))
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE inline

#ifdef __clang__
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE
#else
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC
#endif

// Whether a + b, a - b and a * b fit in T, in plain arithmetic on words of 64 bits or less: GCC 13 and
// earlier fold the result of an overflow builtin, or of a 128-bit class, too late for __builtin_constant_p.
// fits is the operator's own answer. It decides where the compiler folds it better than the arithmetic:
// signed 128-bit sums and differences on Clang, and signed 128-bit products.
namespace boost::safe_numbers::detail {

template <typename T>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr bool ca_sum_fits(const T a, const T b, [[maybe_unused]] const bool fits) noexcept
{
    if constexpr (!std::numeric_limits<T>::is_signed)
    {
        return a <= std::numeric_limits<T>::max() - b;
    }
    else if constexpr (sizeof(T) <= sizeof(std::uint64_t))
    {
        return b >= T{0} ? a <= std::numeric_limits<T>::max() - b : a >= std::numeric_limits<T>::min() - b;
    }
    else
    {
        #ifdef __clang__
        return fits;
        #else
        // Overflow when both operands have the sign that the sum does not have
        const auto a_high {static_cast<std::uint64_t>(a.high)};
        const auto b_high {static_cast<std::uint64_t>(b.high)};
        const std::uint64_t low {a.low + b.low};
        const std::uint64_t high {a_high + b_high + static_cast<std::uint64_t>(low < a.low)};
        return (((a_high ^ high) & (b_high ^ high)) >> 63U) == 0U;
        #endif
    }
}

template <typename T>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr bool ca_difference_fits(const T a, const T b, [[maybe_unused]] const bool fits) noexcept
{
    if constexpr (!std::numeric_limits<T>::is_signed)
    {
        return a >= b;
    }
    else if constexpr (sizeof(T) <= sizeof(std::uint64_t))
    {
        return b >= T{0} ? a >= std::numeric_limits<T>::min() + b : a <= std::numeric_limits<T>::max() + b;
    }
    else
    {
        #ifdef __clang__
        return fits;
        #else
        // Overflow when the operands differ in sign and the difference has the sign of b
        const auto a_high {static_cast<std::uint64_t>(a.high)};
        const auto b_high {static_cast<std::uint64_t>(b.high)};
        const std::uint64_t high {a_high - b_high - static_cast<std::uint64_t>(a.low < b.low)};
        return (((a_high ^ b_high) & (a_high ^ high)) >> 63U) == 0U;
        #endif
    }
}

template <typename T, typename Wide>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr bool ca_in_range(const Wide value) noexcept
{
    if constexpr (std::numeric_limits<T>::is_signed)
    {
        return value >= static_cast<Wide>(std::numeric_limits<T>::min()) && value <= static_cast<Wide>(std::numeric_limits<T>::max());
    }
    else
    {
        return value <= static_cast<Wide>(std::numeric_limits<T>::max());
    }
}

#ifndef BOOST_INT128_HAS_INT128

// The absolute value of an operand of any width
struct ca_magnitude
{
    std::uint64_t high;
    std::uint64_t low;
    bool negative;
};

template <typename T>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto ca_split(const T a) noexcept -> ca_magnitude
{
    std::uint64_t high {0U};
    std::uint64_t low {0U};
    bool negative {false};

    if constexpr (sizeof(T) > sizeof(std::uint64_t))
    {
        high = static_cast<std::uint64_t>(a.high);
        low = a.low;
        negative = std::numeric_limits<T>::is_signed && (high >> 63U) != 0U;
    }
    else
    {
        if constexpr (std::numeric_limits<T>::is_signed)
        {
            negative = a < T{0};
        }

        high = negative ? UINT64_MAX : UINT64_C(0);
        low = static_cast<std::uint64_t>(a);
    }

    return negative ? ca_magnitude{~high + static_cast<std::uint64_t>(low == 0U), ~low + 1U, true} : ca_magnitude{high, low, false};
}

// The high word of the product of two words
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto ca_high_word(const std::uint64_t a, const std::uint64_t b) noexcept -> std::uint64_t
{
    constexpr std::uint64_t mask {UINT32_MAX};
    const std::uint64_t middle {(a >> 32U) * (b & mask) + (((a & mask) * (b & mask)) >> 32U)};
    const std::uint64_t cross {(a & mask) * (b >> 32U) + (middle & mask)};
    return (a >> 32U) * (b >> 32U) + (middle >> 32U) + (cross >> 32U);
}

// The product on words, where the compiler has no 128-bit integer
template <typename T>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr bool ca_product_fits_words(const T a, const T b) noexcept
{
    const auto x {ca_split(a)};
    const auto y {ca_split(b)};

    constexpr std::uint64_t top {std::numeric_limits<T>::is_signed ? UINT64_MAX >> 1U : UINT64_MAX};
    constexpr std::uint64_t limit_high {sizeof(T) > sizeof(std::uint64_t) ? top : 0U};
    constexpr std::uint64_t limit_low {sizeof(T) > sizeof(std::uint64_t) ? UINT64_MAX : top};

    // With both high words set the product needs a third word
    const std::uint64_t single {x.high != 0U ? y.low : x.low};
    const std::uint64_t double_high {x.high | y.high};
    const std::uint64_t carry {ca_high_word(x.low, y.low)};
    const bool two_words {(x.high == 0U || y.high == 0U) && ca_high_word(double_high, single) == 0U && double_high * single <= UINT64_MAX - carry};

    const std::uint64_t high {double_high * single + carry};
    const std::uint64_t low {x.low * y.low};
    const bool in_limit {high < limit_high || (high == limit_high && low <= limit_low)};

    // The most negative value has a magnitude of one more than the largest one
    const bool lowest {x.negative != y.negative && low == limit_low + 1U && high == limit_high + static_cast<std::uint64_t>(limit_low == UINT64_MAX)};
    return two_words && (in_limit || lowest);
}

#endif // BOOST_INT128_HAS_INT128

// The exact test of a signed 128-bit product is so large that GCC would not inline the operator
template <typename T>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr bool ca_product_fits(const T a, const T b, [[maybe_unused]] const bool fits) noexcept
{
    constexpr bool is_signed {std::numeric_limits<T>::is_signed};

    if constexpr (sizeof(T) <= sizeof(std::uint32_t))
    {
        using wide = std::conditional_t<is_signed, std::int64_t, std::uint64_t>;
        return ca_in_range<T>(static_cast<wide>(a) * static_cast<wide>(b));
    }
    #ifdef BOOST_INT128_HAS_INT128
    else if constexpr (sizeof(T) == sizeof(std::uint64_t))
    {
        using wide = std::conditional_t<is_signed, int128::detail::builtin_i128, int128::detail::builtin_u128>;
        return ca_in_range<T>(static_cast<wide>(a) * static_cast<wide>(b));
    }
    else if constexpr (is_signed)
    {
        return fits;
    }
    else
    {
        // With one high word clear, the product fits when its part above the low word does
        using wide = int128::detail::builtin_u128;
        const auto carry {(static_cast<wide>(a.low) * b.low) >> 64U};
        const auto upper {static_cast<wide>(a.high) * b.low + static_cast<wide>(b.high) * a.low + carry};
        return (a.high == 0U || b.high == 0U) && ca_in_range<std::uint64_t>(upper);
    }
    #else
    else
    {
        return ca_product_fits_words(a, b);
    }
    #endif
}

} // namespace boost::safe_numbers::detail

#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a) \
    do { \
        const bool ca_holds {static_cast<bool>(condition)}; \
        if constexpr (sizeof(a) > sizeof(std::uint64_t)) \
        { \
            const auto ca_a_low {(a).low}; \
            const auto ca_a_high {(a).high}; \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(ca_holds, message, ca_a_low, ca_a_high, ca_holds); \
        } \
        else \
        { \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(ca_holds, message, a, ca_holds); \
        } \
    } while (0)

#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b) \
    do { \
        const bool ca_holds {static_cast<bool>(condition)}; \
        if constexpr (sizeof(a) > sizeof(std::uint64_t)) \
        { \
            const auto ca_a_low {(a).low}; \
            const auto ca_a_high {(a).high}; \
            const auto ca_b_low {(b).low}; \
            const auto ca_b_high {(b).high}; \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(ca_holds, message, ca_a_low, ca_a_high, ca_b_low, ca_b_high, ca_holds); \
        } \
        else \
        { \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(ca_holds, message, a, b, ca_holds); \
        } \
    } while (0)

#else

#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC
#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a)
#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b)

#endif // BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

// The conversion helpers. 32-bit GCC reports fewer 128-bit violations when they are always inlined.
#ifdef __SIZEOF_INT128__
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_CONVERSION BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE
#else
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_CONVERSION
#endif

#endif // BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP
