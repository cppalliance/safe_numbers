// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Unvalidated item U-01: a bool bit-field does not construct a safe integer, as bool does not.

#include <boost/safe_numbers/signed_integers.hpp>

using namespace boost::safe_numbers;

struct flags
{
    bool set : 1;
};

auto from_flag(const flags& value)
{
    return i64{value.set};
}
