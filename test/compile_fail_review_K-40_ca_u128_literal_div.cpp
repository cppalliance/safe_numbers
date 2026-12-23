// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build, at -O2 as well as at -O3, on 32-bit targets as well.
//
// Cluster K-40 follow-up: with the conversion from int always inlined, GCC for i686 no longer
// reported a u128 division by a literal zero at -O2.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

u128 literal_division()
{
    return u128{7} / u128{0};
}
