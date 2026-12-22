// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP

#include <boost/safe_numbers/detail/compile_assert.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE
#include <cstdint>
#endif

// The checks of the integer operators. Each one guards on the raw operands, never on the condition,
// which a range known at run time could decide and which GCC 11 to 13 do not always fold.
//
//   BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a)      fires when a is constant
//   BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b)  fires when a and b are constant
//
// __builtin_constant_p is always 0 for a 128-bit class object, so those are named by their two words.
#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a) \
    do { \
        if constexpr (sizeof(a) > sizeof(std::uint64_t)) \
        { \
            const auto ca_a_low {(a).low}; \
            const auto ca_a_high {(a).high}; \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(condition, message, ca_a_low, ca_a_high); \
        } \
        else \
        { \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(condition, message, a); \
        } \
    } while (0)

#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b) \
    do { \
        if constexpr (sizeof(a) > sizeof(std::uint64_t)) \
        { \
            const auto ca_a_low {(a).low}; \
            const auto ca_a_high {(a).high}; \
            const auto ca_b_low {(b).low}; \
            const auto ca_b_high {(b).high}; \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(condition, message, ca_a_low, ca_a_high, ca_b_low, ca_b_high); \
        } \
        else \
        { \
            BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(condition, message, a, b); \
        } \
    } while (0)

#else

#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(condition, message, a)
#define BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(condition, message, a, b)

#endif // BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

#endif // BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_OPERANDS_HPP
