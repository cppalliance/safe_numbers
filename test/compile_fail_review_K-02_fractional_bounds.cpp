// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-02 (S1): floating point values are not integer bounds. Before the fix the bounds
// truncated, so bounded_int<0.5, 1.5> admitted 0. Finding L10-F4-01.

// GCC would otherwise reject these bounds through a conversion warning in the header
#if defined(__GNUC__)
#  pragma GCC diagnostic ignored "-Wfloat-conversion"
#endif

#include <boost/safe_numbers/bounded_integers.hpp>

using namespace boost::safe_numbers;

auto zero_in_fraction_bounds()
{
    return bounded_int<0.5, 1.5>{i8{0}};
}
