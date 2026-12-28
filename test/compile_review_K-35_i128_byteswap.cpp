// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-35 (S3): byteswap on i128 calls boost::core::byteswap, which rejects int128, so
// byteswap, to_be, from_be, to_be_bytes and from_be_bytes do not compile for i128. Finding
// L02-F1-01; reproducer review/verdicts/L02-F1-01/min.cpp.
// Contract C.BIT.BYTESWAP.1: byteswap is declared and works for every non-bounded integer type.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

using namespace boost::safe_numbers;

i128 swap_i128(const i128 x)
{
    return byteswap(x);
}

i128 big_endian_i128(const i128 x)
{
    return to_be(x);
}

// The swap is the byte reversal of the two's-complement pattern, in constant evaluation too
static_assert(byteswap(i128{boost::int128::int128{0, 0x0102U}}) == i128{boost::int128::int128{0x0201000000000000ULL, 0U}});
static_assert(byteswap(i128{boost::int128::int128{-1}}) == i128{boost::int128::int128{-1}});
static_assert(byteswap(byteswap(i128{boost::int128::int128{0x0102030405060708ULL, 0x090a0b0c0d0e0f10ULL}})) ==
              i128{boost::int128::int128{0x0102030405060708ULL, 0x090a0b0c0d0e0f10ULL}});
static_assert(byteswap(i32{std::int32_t{0x01020304}}) == i32{std::int32_t{0x04030201}});
static_assert(byteswap(i32{std::int32_t{-2}}) == i32{std::int32_t{-16777217}});

auto from_be_i128(const std::span<const std::byte, 16> bytes) -> i128
{
    return from_be_bytes<i128>(bytes);
}

auto to_be_bytes_i128(const i128 x) -> std::array<std::byte, 16>
{
    return to_be_bytes(x);
}

