// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-06 (S1): a hexadecimal floating token has no integer value. On the eight literal operator
// templates it is a compile error, also when the value is only used at run time.

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers::literals;

int main()
{
    static_cast<void>(0x1.8p1_u64);

    return 0;
}
