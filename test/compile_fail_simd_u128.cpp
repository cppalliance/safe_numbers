// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec has no 128-bit lanes

#include <boost/safe_numbers/simd.hpp>


using namespace boost::safe_numbers;

int main()
{
    const simd::vec<u128, 2> v {};
    static_cast<void>(v);

    return 0;
}
