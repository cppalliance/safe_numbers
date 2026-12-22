// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build,
// at -O1 as well as at -O3.
//
// Cluster K-40, K-48 follow-up: no valid constant operation may stop a build, at any width, with any
// operator, under throw_exception or strict. A check whose condition the compiler does not fold
// was once reported as a violation: signed 32-bit products at -O1, 128-bit sums at -O1 or under
// UBSan, and 128-bit products on a 32-bit target.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

#define BOOST_SAFE_NUMBERS_TEST_VALUE(type, value) type{static_cast<typename type::basis_type>(value)}
#define BOOST_SAFE_NUMBERS_TEST_MAX(type) std::numeric_limits<typename type::basis_type>::max()
#define BOOST_SAFE_NUMBERS_TEST_MIN(type) std::numeric_limits<typename type::basis_type>::min()
#define BOOST_SAFE_NUMBERS_TEST_DIGITS(type) std::numeric_limits<typename type::basis_type>::digits

#define BOOST_SAFE_NUMBERS_TEST_OP(name, type, op, a, b) \
    type name() { return BOOST_SAFE_NUMBERS_TEST_VALUE(type, a) op BOOST_SAFE_NUMBERS_TEST_VALUE(type, b); }

#define BOOST_SAFE_NUMBERS_TEST_COMPOUND(name, type) \
    type name() \
    { \
        auto x {BOOST_SAFE_NUMBERS_TEST_VALUE(type, 7)}; \
        x += BOOST_SAFE_NUMBERS_TEST_VALUE(type, 3); \
        x -= BOOST_SAFE_NUMBERS_TEST_VALUE(type, 2); \
        x *= BOOST_SAFE_NUMBERS_TEST_VALUE(type, 5); \
        x /= BOOST_SAFE_NUMBERS_TEST_VALUE(type, 4); \
        x %= BOOST_SAFE_NUMBERS_TEST_VALUE(type, 6); \
        return x; \
    }

#define BOOST_SAFE_NUMBERS_TEST_UNSIGNED(type) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_1, type, +, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_2, type, +, BOOST_SAFE_NUMBERS_TEST_MAX(type) - 1U, 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_3, type, +, 0, BOOST_SAFE_NUMBERS_TEST_MAX(type)) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_1, type, -, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_2, type, -, BOOST_SAFE_NUMBERS_TEST_MAX(type), BOOST_SAFE_NUMBERS_TEST_MAX(type)) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_3, type, -, BOOST_SAFE_NUMBERS_TEST_MAX(type), 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_1, type, *, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_2, type, *, BOOST_SAFE_NUMBERS_TEST_MAX(type) / 3U, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_3, type, *, BOOST_SAFE_NUMBERS_TEST_MAX(type), 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_div_1, type, /, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_div_2, type, /, BOOST_SAFE_NUMBERS_TEST_MAX(type), BOOST_SAFE_NUMBERS_TEST_MAX(type)) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mod_1, type, %, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mod_2, type, %, BOOST_SAFE_NUMBERS_TEST_MAX(type), 2) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_shl_1, type, <<, 1, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_shl_2, type, <<, 3, BOOST_SAFE_NUMBERS_TEST_DIGITS(type) - 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_shl_3, type, <<, 0, BOOST_SAFE_NUMBERS_TEST_DIGITS(type) - 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_shr_1, type, >>, 64, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_shr_2, type, >>, BOOST_SAFE_NUMBERS_TEST_MAX(type), BOOST_SAFE_NUMBERS_TEST_DIGITS(type) - 1) \
    BOOST_SAFE_NUMBERS_TEST_COMPOUND(type##_compound, type)

#define BOOST_SAFE_NUMBERS_TEST_SIGNED(type) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_1, type, +, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_2, type, +, -7, -3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_3, type, +, BOOST_SAFE_NUMBERS_TEST_MAX(type) - 1, 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_add_4, type, +, BOOST_SAFE_NUMBERS_TEST_MIN(type) + 1, -1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_1, type, -, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_2, type, -, -7, -3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_3, type, -, BOOST_SAFE_NUMBERS_TEST_MIN(type) + 1, 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_sub_4, type, -, BOOST_SAFE_NUMBERS_TEST_MAX(type) - 1, -1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_1, type, *, 7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_2, type, *, -7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_3, type, *, BOOST_SAFE_NUMBERS_TEST_MAX(type) / 2, -2) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mul_4, type, *, BOOST_SAFE_NUMBERS_TEST_MIN(type), 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_div_1, type, /, 7, -3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_div_2, type, /, BOOST_SAFE_NUMBERS_TEST_MIN(type), 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_div_3, type, /, BOOST_SAFE_NUMBERS_TEST_MAX(type), -1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mod_1, type, %, -7, 3) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mod_2, type, %, BOOST_SAFE_NUMBERS_TEST_MIN(type), 1) \
    BOOST_SAFE_NUMBERS_TEST_OP(type##_mod_3, type, %, BOOST_SAFE_NUMBERS_TEST_MAX(type), -1) \
    BOOST_SAFE_NUMBERS_TEST_COMPOUND(type##_compound, type)

BOOST_SAFE_NUMBERS_TEST_UNSIGNED(u8)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(u16)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(u32)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(u64)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(u128)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(strict_u8)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(strict_u16)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(strict_u32)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(strict_u64)
BOOST_SAFE_NUMBERS_TEST_UNSIGNED(strict_u128)
BOOST_SAFE_NUMBERS_TEST_SIGNED(i8)
BOOST_SAFE_NUMBERS_TEST_SIGNED(i16)
BOOST_SAFE_NUMBERS_TEST_SIGNED(i32)
BOOST_SAFE_NUMBERS_TEST_SIGNED(i64)
BOOST_SAFE_NUMBERS_TEST_SIGNED(i128)
BOOST_SAFE_NUMBERS_TEST_SIGNED(strict_i8)
BOOST_SAFE_NUMBERS_TEST_SIGNED(strict_i16)
BOOST_SAFE_NUMBERS_TEST_SIGNED(strict_i32)
BOOST_SAFE_NUMBERS_TEST_SIGNED(strict_i64)
BOOST_SAFE_NUMBERS_TEST_SIGNED(strict_i128)

// div_ceil, next_multiple_of and abs_diff share the same checks
u32 utilities_u32()
{
    return div_ceil(u32{7U}, u32{3U}) + next_multiple_of(u32{7U}, u32{3U}) + abs_diff(u32{3U}, u32{7U});
}

i128 utilities_i128()
{
    return div_ceil(i128{boost::int128::int128{-7}}, i128{boost::int128::int128{3}}) +
           next_multiple_of(i128{boost::int128::int128{7}}, i128{boost::int128::int128{3}});
}
