// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec arithmetic between signed and unsigned elements of the same width must not compile

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<i32, 4> lhs {i32{1}};
    const simd::vec<u32, 4> rhs {u32{1U}};

    const auto res {lhs + rhs};

    return static_cast<int>(static_cast<std::int32_t>(res[0]));
}
