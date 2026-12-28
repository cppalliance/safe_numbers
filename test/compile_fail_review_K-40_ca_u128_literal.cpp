// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build, at -O2 as well as at -O3.
//
// Cluster K-40 follow-up: u128 operands spelled with an int go through a checked conversion, which
// GCC 11 did not inline at -O2.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

u128 literal_underflow()
{
    return u128{1} - u128{2};
}
