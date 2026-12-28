// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-07: there is no type wider than u128, so shl<overflow_policy::widen> rejects it as
// add and mul do.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

void widening_left_shift(const u128 a, const u128 b)
{
    static_cast<void>(shl<overflow_policy::widen>(a, b));
}
