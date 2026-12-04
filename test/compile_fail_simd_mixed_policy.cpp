// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec arithmetic between the same width with different overflow policies must not compile

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<u32, 4> lhs {u32{1U}};
    const simd::vec<sat_u32, 4> rhs {sat_u32{1U}};

    const auto res {lhs + rhs};

    return static_cast<int>(static_cast<std::uint32_t>(res[0]));
}
