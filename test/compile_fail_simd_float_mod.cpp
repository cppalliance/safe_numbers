// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// There is no operator% for vectors of floating point elements, as for the scalar types

#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<f32, 4> lhs {f32{5.0f}};
    const simd::vec<f32, 4> rhs {f32{2.0f}};

    const auto res {lhs % rhs};

    return static_cast<int>(static_cast<float>(res[0]));
}
