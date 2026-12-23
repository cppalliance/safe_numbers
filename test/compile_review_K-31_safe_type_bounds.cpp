// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-31 (S3): the safe integer types are not structural (private basis_), so they cannot
// be used as bounds. Finding L06-F1-01; reproducer review/verdicts/L06-F1-01/min.cpp.
// Contract C.BOUNDED.BOUNDTYPES.1 (Q-15): safe integer types are valid bounds of bounded_uint and
// bounded_int.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

using unsigned_bounds = bounded_uint<u8{std::uint8_t{0U}}, u8{std::uint8_t{100U}}>;
using signed_bounds = bounded_int<i8{std::int8_t{-5}}, i8{std::int8_t{5}}>;

static_assert(static_cast<std::uint8_t>(unsigned_bounds{std::uint8_t{42U}}) == 42U);
static_assert(static_cast<std::int8_t>(signed_bounds{std::int8_t{-3}}) == -3);
