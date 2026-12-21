// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-06 (S1): _u128 and _i128 parse only decimal digits and ignore a partial parse.
// Finding L03-F1-01; reproducer review/verdicts/L03-F1-01/min.cpp.
// Contract C.CONV.LIT.3: a token that is not a plain digit string returns its language value or
// throws std::invalid_argument; a token with no integer value throws std::invalid_argument.
// Decided (plan 2.3, K-06 with K-22): every integer literal is a raw operator over one parser;
// hex, binary, octal and digit separators give the language value, a floating form throws
// std::invalid_argument and an out of range token throws std::overflow_error.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <stdexcept>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

using int128_t = boost::int128::int128;
using uint128_t = boost::int128::uint128;

constexpr auto uint128_max {uint128_t{UINT64_MAX, UINT64_MAX}};
constexpr auto int128_max {int128_t{INT64_MAX, UINT64_MAX}};

int main()
{
    // Controls: plain digit strings
    BOOST_TEST_EQ(255_u128, u128{uint128_t{255U}});
    BOOST_TEST_EQ(1000_i128, i128{int128_t{1000}});

    // Hexadecimal, binary, octal and digit separators give the language value
    BOOST_TEST_EQ(0xFF_u128, u128{uint128_t{255U}});
    BOOST_TEST_EQ(0XFF_u128, u128{uint128_t{255U}});
    BOOST_TEST_EQ(0xff_u128, u128{uint128_t{255U}});
    BOOST_TEST_EQ(0b101_u128, u128{uint128_t{5U}});
    BOOST_TEST_EQ(0B101_u128, u128{uint128_t{5U}});
    BOOST_TEST_EQ(017_u128, u128{uint128_t{15U}});
    BOOST_TEST_EQ(0_u128, u128{uint128_t{0U}});
    BOOST_TEST_EQ(1'000_u128, u128{uint128_t{1000U}});
    BOOST_TEST_EQ(1'000'000_u128, u128{uint128_t{1000000U}});
    BOOST_TEST_EQ(0xFF_i128, i128{int128_t{255}});
    BOOST_TEST_EQ(0b101_i128, i128{int128_t{5}});
    BOOST_TEST_EQ(017_i128, i128{int128_t{15}});
    BOOST_TEST_EQ(1'000_i128, i128{int128_t{1000}});
    BOOST_TEST_EQ(0xFF'FF_u128, u128{uint128_t{65535U}});

    // The same grammar for the narrower literals
    BOOST_TEST_EQ(0xFF_u8, u8{std::uint8_t{255U}});
    BOOST_TEST_EQ(0b1111'0000_u8, u8{std::uint8_t{240U}});
    BOOST_TEST_EQ(0377_u8, u8{std::uint8_t{255U}});
    BOOST_TEST_EQ(0xFFFF_u16, u16{std::uint16_t{65535U}});
    BOOST_TEST_EQ(4'294'967'295_u32, u32{4294967295U});
    BOOST_TEST_EQ(0xFFFF'FFFF_u32, u32{4294967295U});
    BOOST_TEST_EQ(0xFFFF'FFFF'FFFF'FFFF_u64, u64{UINT64_MAX});
    BOOST_TEST_EQ(0x7F_i8, i8{std::int8_t{127}});
    BOOST_TEST_EQ(0x7FFF_i16, i16{std::int16_t{32767}});
    BOOST_TEST_EQ(0x7FFF'FFFF_i32, i32{2147483647});
    BOOST_TEST_EQ(0x7FFF'FFFF'FFFF'FFFF_i64, i64{INT64_MAX});

    // Wide limits
    BOOST_TEST_EQ(0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF_u128, u128{uint128_max});
    BOOST_TEST_EQ(340282366920938463463374607431768211455_u128, u128{uint128_max});
    BOOST_TEST_EQ(0x7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF_i128, i128{int128_max});
    BOOST_TEST_EQ(170141183460469231731687303715884105727_i128, i128{int128_max});

    // Constant evaluation
    static_assert(0xFF_u128 == u128{uint128_t{255U}}, "hex in a constant expression");
    static_assert(1'000_i128 == i128{int128_t{1000}}, "separator in a constant expression");
    static_assert(0b11_u8 == u8{std::uint8_t{3U}}, "binary in a constant expression");

    // Floating forms have no integer value
    BOOST_TEST_THROWS(static_cast<void>(1.5_u128), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(.5_i128), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1e3_u128), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1E3_i128), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(0x1p3_u128), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1.5_u8), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1.0_u16), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1e3_u32), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(0x1.8p1_u64), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1.5_i8), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(2e2_i32), std::invalid_argument);
    BOOST_TEST_THROWS(static_cast<void>(1.5_i64), std::invalid_argument);

    // Out of range, including tokens far beyond 2^128
    BOOST_TEST_THROWS(static_cast<void>(256_u8), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0x100_u8), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0400_u8), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0b1'0000'0000_u8), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(18446744073709551616_u64), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0x1'0000'0000'0000'0000_u64), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(128_i8), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0x80_i8), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(9223372036854775808_i64), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(340282366920938463463374607431768211456_u128), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0x1'0000'0000'0000'0000'0000'0000'0000'0000_u128), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(170141183460469231731687303715884105728_i128), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(0x80000000000000000000000000000000_i128), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(99999999999999999999999999999999999999999999999999999999999999_u128), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(99999999999999999999999999999999999999999999999999999999999999_i128), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(99999999999999999999999999999999999999999999999999999999999999_u8), std::overflow_error);

    return boost::report_errors();
}
