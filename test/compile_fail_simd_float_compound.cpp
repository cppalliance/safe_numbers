// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Compound assignment is not provided for vectors of floating point elements, as for the scalar types

#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

int main()
{
    simd::vec<f32, 4> v {f32{1.0f}};

    v += simd::vec<f32, 4>{f32{2.0f}};

    return static_cast<int>(static_cast<float>(v[0]));
}
