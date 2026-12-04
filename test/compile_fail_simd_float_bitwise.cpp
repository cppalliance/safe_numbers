// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Bitwise operators are disabled for vectors of floating point elements, as for the scalar types

#include <boost/safe_numbers/simd.hpp>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<f64, 2> lhs {f64{1.0}};
    const simd::vec<f64, 2> rhs {f64{2.0}};

    const auto res {lhs & rhs};

    return static_cast<int>(static_cast<double>(res[0]));
}
