// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Fails when GCC 16 or later builds C++26 for x86-64 but the std::simd backend was not
// selected, which would otherwise silently test only the fallback

#include <boost/safe_numbers/simd.hpp>

#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 16 && defined(__x86_64__) && \
    __cplusplus > 202302L && !defined(BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND)

#  ifndef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
#    error "GCC 16 C++26 on x86-64 should provide <simd>, but the std::simd backend was not selected"
#  endif

#endif

int main()
{
    return 0;
}
