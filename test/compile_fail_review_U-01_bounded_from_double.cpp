// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster U-01: the integer constructors of the bounded types take integer types only. A double
// argument selects a deleted constructor instead of converting to the basis type.

#include <boost/safe_numbers/bounded_integers.hpp>

using namespace boost::safe_numbers;

int from_double()
{
    const bounded_int<-100, 100> value (1.5);
    return static_cast<int>(static_cast<signed char>(value));
}
