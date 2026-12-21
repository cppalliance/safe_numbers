// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster U-01: a bit-field of type bool is rejected like any other bool.

#include <boost/safe_numbers/bounded_integers.hpp>

using namespace boost::safe_numbers;

struct bit_field
{
    bool flag : 1;
};

int from_bool_bit_field()
{
    bit_field field {true};
    const bounded_uint<0U, 100U> value {field.flag};
    return static_cast<int>(static_cast<unsigned char>(value));
}
