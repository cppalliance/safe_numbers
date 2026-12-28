// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build.
//
// Cluster K-40 (S3): __builtin_constant_p is 0 for a 128-bit class object, so the guards name its
// two 64-bit words. One violation per file: a constant i128 MIN / -1.
// This went undiagnosed before the guard named the words.

#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

i128 min_over_minus_one()
{
    return i128{boost::int128::int128{INT64_MIN, 0U}} / i128{boost::int128::int128{-1}};
}
