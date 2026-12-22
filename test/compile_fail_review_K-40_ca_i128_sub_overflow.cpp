// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build.
//
// Cluster K-40 (S3): __builtin_constant_p is 0 for a 128-bit class object, so the guards name its
// two 64-bit words. One violation per file: a constant i128 subtraction overflow.
// The guard moved from the condition to the operands, which must still fire.

#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

i128 sub_overflow()
{
    return i128{boost::int128::int128{INT64_MAX, UINT64_MAX}} - i128{boost::int128::int128{-1}};
}
