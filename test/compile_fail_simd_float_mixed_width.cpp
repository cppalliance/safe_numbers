// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Vectors of f32 and f64 do not mix, as the scalar types do not

#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<f32, 4> lhs {f32{1.0f}};
    const simd::vec<f64, 4> rhs {f64{2.0}};

    const auto res {lhs + rhs};

    return static_cast<int>(static_cast<float>(res[0]));
}
