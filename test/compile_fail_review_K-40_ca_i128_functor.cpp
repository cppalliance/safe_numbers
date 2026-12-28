// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// build, at -O2 as well as at -O3.
//
// Cluster K-40 follow-up: a constant i128 sum in a function object. Clang does not fold the sum by
// words there at -O2, but does fold the overflow status of the operator.

#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <functional>
#include <limits>

using namespace boost::safe_numbers;

i128 functor_overflow()
{
    return std::plus<>{}(std::numeric_limits<i128>::max(), i128{1});
}
