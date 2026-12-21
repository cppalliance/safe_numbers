// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// A literal above the maximum of i128 overflows, which is a compile error in a constant expression.

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers::literals;

int main()
{
    constexpr auto value {999999999999999999999999999999999999999_i128};
    static_cast<void>(value);

    return 0;
}
