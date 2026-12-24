// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// bounded_float takes its own basis only: a double does not convert into a float basis.

#include <boost/safe_numbers/detail/config.hpp>

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers;

int main()
{
    const bounded_float<0.0F, 10.0F> v {0.5};
    static_cast<void>(v);

    return 0;
}

#else

#error "bounded_float is not available, so this construction can not compile either"

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
