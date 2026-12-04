// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec does not accept bounded element types

#include <boost/safe_numbers/simd.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<bounded_uint<0U, 100U>, 4> v {};
    static_cast<void>(v);

    return 0;
}
