// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP

#include <boost/safe_numbers/detail/compile_assert.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE
#include <cstdint>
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
// BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE marks every function between an operator and its check: they are
// always inlined while the feature is active, so the operands reach the check as constants.
#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE __attribute__((__always_inline__))
#define BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE inline

// True when both high words of two 128-bit values are set, so their product certainly overflows
namespace boost::safe_numbers::detail {

template <typename T>
BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr bool ca_high_words_set(const T& a, const T& b) noexcept
{
    if constexpr (sizeof(T) > sizeof(std::uint64_t))
    {
        return a.high != 0U && b.high != 0U;
    }
    else
    {
        static_cast<void>(a);
        static_cast<void>(b);
        return false;
    }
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
#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a)
#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b)

#endif // BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

#endif // BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP
