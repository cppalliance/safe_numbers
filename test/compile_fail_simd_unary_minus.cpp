// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Unary minus is disabled for vectors of unsigned elements, as for the scalar types

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<u32, 4> v {u32{1U}};

    const auto res {-v};

    return static_cast<int>(static_cast<std::uint32_t>(res[0]));
}
