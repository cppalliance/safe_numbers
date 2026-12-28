// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-33: the converting constructors are explicit, so arithmetic between safe integer types
// of different widths is still rejected.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

auto mixed_add(const u32 lhs, const u16 rhs)
{
    return lhs + rhs;
}
