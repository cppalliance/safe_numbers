// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec does not accept bounded floating point element types

#include <boost/safe_numbers/simd.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>

using namespace boost::safe_numbers;

int main()
{
    const simd::vec<bounded_float<0.0f, 1.0f>, 4> v {};
    static_cast<void>(v);

    return 0;
}
