// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec does not convert between signed and unsigned elements, as the scalar types do not

#include <boost/safe_numbers/simd.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<u32, 4> v {u32{1U}};

    const simd::vec<i32, 4> res {v};

    return static_cast<int>(static_cast<std::int32_t>(res[0]));
}
