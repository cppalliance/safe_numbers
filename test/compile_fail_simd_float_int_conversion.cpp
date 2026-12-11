// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Vectors of integer elements do not convert to vectors of floating point elements, as the scalar types do not

#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<i32, 4> ints {i32{1}};

    const simd::vec<f32, 4> floats {ints};

    return static_cast<int>(static_cast<float>(floats[0]));
}
