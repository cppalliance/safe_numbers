// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-02 (S1), contract C.CONV.TARGETS.1 (Q-05): bool is not a conversion target, so a safe
// integer is not contextually convertible to bool. Finding L03-F4-02.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

bool is_set(const u8 x)
{
    if (x)
    {
        return true;
    }

    return false;
}
