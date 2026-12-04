// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Bitwise operators are disabled for vectors of signed elements, as for the scalar types

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<i32, 4> lhs {i32{1}};
    const simd::vec<i32, 4> rhs {i32{3}};

    const auto res {lhs & rhs};

    return static_cast<int>(static_cast<std::int32_t>(res[0]));
}
