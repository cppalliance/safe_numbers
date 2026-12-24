// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Unvalidated item U-01: a floating point value does not construct a safe integer. Braces were
// already rejected as narrowing; static_cast and parentheses truncated.

// Without this the old truncation would be rejected through a warning
#if defined(__GNUC__)
#  pragma GCC diagnostic ignored "-Wfloat-conversion"
#  pragma GCC diagnostic ignored "-Wconversion"
#endif

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

auto from_floating(const double x)
{
    return static_cast<u32>(x);
}
