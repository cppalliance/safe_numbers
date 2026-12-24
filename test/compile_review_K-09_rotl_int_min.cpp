// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-09 (S1): rotl and rotr negate the int count before the unsigned cast (Boost.Core
// bit.hpp:658, :667; Boost.Int128 bit.hpp:103, :110). Finding L04-F3-02; reproducer
// review/verdicts/L04-F3-02/min.cpp.
// Contract (Q-12 (a)): rotl and rotr are defined for every int count, as std::rotl and std::rotr
// are. INT_MIN is a multiple of every width, so the result is the operand. Today these calls are
// not constant expressions (signed overflow in -s).
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <climits>
#include <cstdint>

using namespace boost::safe_numbers;

static_assert(rotl(u32{0x12U}, INT_MIN) == u32{0x12U});
static_assert(rotr(u32{0x12U}, INT_MIN) == u32{0x12U});
static_assert(rotl(u8{std::uint8_t{0x12U}}, INT_MIN) == u8{std::uint8_t{0x12U}});
static_assert(rotr(u64{0x12U}, INT_MIN) == u64{0x12U});
static_assert(rotl(u128{boost::int128::uint128{0x12U}}, INT_MIN) == u128{boost::int128::uint128{0x12U}});

// Counts at the extremes and beyond the width reduce modulo the width, as std::rotl does
static_assert(rotl(u32{0x12U}, INT_MAX) == u32{0x12U << 31U | 0x12U >> 1U});
static_assert(rotr(u32{0x12U}, INT_MAX) == rotl(u32{0x12U}, 1));
static_assert(rotl(u32{0x12U}, -1) == rotr(u32{0x12U}, 1));
static_assert(rotr(u32{0x12U}, -1) == rotl(u32{0x12U}, 1));
static_assert(rotl(u32{0x12U}, 33) == rotl(u32{0x12U}, 1));
static_assert(rotl(u8{std::uint8_t{0x81U}}, 9) == u8{std::uint8_t{0x03U}});
static_assert(rotr(u8{std::uint8_t{0x81U}}, -9) == u8{std::uint8_t{0x03U}});
static_assert(rotl(u16{std::uint16_t{0x8001U}}, INT_MIN + 1) == u16{std::uint16_t{0x0003U}});
static_assert(rotl(u64{0x8000000000000001ULL}, 65) == u64{0x3U});
static_assert(rotr(u64{0x3U}, INT_MIN + 1) == u64{0x8000000000000001ULL});
static_assert(rotl(u128{boost::int128::uint128{0x12U}}, 128) == u128{boost::int128::uint128{0x12U}});
static_assert(rotl(u128{boost::int128::uint128{1U}}, INT_MAX) == u128{boost::int128::uint128{1U} << 127U});
static_assert(rotr(u128{boost::int128::uint128{1U}}, INT_MIN + 1) == u128{boost::int128::uint128{1U} << 127U});
