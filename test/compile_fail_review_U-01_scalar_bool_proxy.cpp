// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Unvalidated item U-01: an element of std::vector<bool> converts to bool, which did construct a
// safe integer past the ban on bool.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <vector>

using namespace boost::safe_numbers;

auto from_element(std::vector<bool>& flags)
{
    return u32{flags[0]};
}
