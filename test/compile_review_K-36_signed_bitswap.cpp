// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-36 (S3): bitswap on a signed type calls the unsigned-only bitswap_impl. Finding
// L02-F1-03; reproducer review/verdicts/L02-F1-03/min.cpp.
// Contract C.BIT.BITSWAP.1 (bit.adoc:174): bitswap is declared and works for every non-bounded
// integer type.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

static_assert(bitswap(i8{std::int8_t{1}}) == i8{std::int8_t{-128}});

i32 reverse_i32(const i32 x)
{
    return bitswap(x);
}

i128 reverse_i128(const i128 x)
{
    return bitswap(x);
}

// The result is the bit reversal of the two's-complement pattern, in constant evaluation too
static_assert(bitswap(i8{std::int8_t{-2}}) == i8{std::int8_t{0x7F}});
static_assert(bitswap(i8{std::int8_t{0}}) == i8{std::int8_t{0}});
static_assert(bitswap(i16{std::int16_t{1}}) == i16{std::int16_t{-32768}});
static_assert(bitswap(i32{std::int32_t{1}}) == i32{std::int32_t{INT32_MIN}});
static_assert(bitswap(i32{std::int32_t{-2}}) == i32{std::int32_t{0x7FFFFFFF}});
static_assert(bitswap(i64{std::int64_t{1}}) == i64{std::int64_t{INT64_MIN}});
static_assert(bitswap(i64{std::int64_t{-1}}) == i64{std::int64_t{-1}});
static_assert(bitswap(i128{boost::int128::int128{0, 1U}}) == i128{boost::int128::int128{INT64_MIN, 0U}});
static_assert(bitswap(i128{boost::int128::int128{-1}}) == i128{boost::int128::int128{-1}});
static_assert(bitswap(bitswap(i128{boost::int128::int128{0x0102030405060708ULL, 0x090a0b0c0d0e0f10ULL}})) ==
              i128{boost::int128::int128{0x0102030405060708ULL, 0x090a0b0c0d0e0f10ULL}});

