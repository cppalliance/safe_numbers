// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE with exceptions disabled (-fno-exceptions).
//
// Cluster K-30 (S3): the constant-evaluated branches use a raw throw, so no arithmetic operator
// compiles with exceptions disabled. Finding HX-03; reproducer review/verdicts/HX-03/min.cpp.
// Contract C.API.NOEXCEPT (design proposal, examples/strict_arithmetic.cpp:36): the library builds
// with -fno-exceptions, reporting errors through boost::throw_exception. Compile only, so no
// boost::throw_exception definition is needed.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers;

u8 add_u8(const u8 a, const u8 b)
{
    return a + b;
}

i32 mul_i32(const i32 a, const i32 b)
{
    return a * b;
}

sat_u8 add_sat_u8(const sat_u8 a, const sat_u8 b)
{
    return a + b;
}

strict_u32 add_strict_u32(const strict_u32 a, const strict_u32 b)
{
    return a + b;
}
