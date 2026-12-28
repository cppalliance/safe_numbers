// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-33: the converting constructors are explicit, so a comparison between safe integer
// types of different widths is still rejected.

#include <boost/safe_numbers/signed_integers.hpp>

using namespace boost::safe_numbers;

bool mixed_compare(const i16 lhs, const i32 rhs)
{
    return lhs < rhs;
}
