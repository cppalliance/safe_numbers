// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Increment is not provided for vectors of floating point elements, as for the scalar types

#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

int main()
{
    simd::vec<f64, 2> v {f64{1.0}};

    ++v;

    return static_cast<int>(static_cast<double>(v[0]));
}
