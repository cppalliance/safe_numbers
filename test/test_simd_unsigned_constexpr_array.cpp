// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Runs test_simd_unsigned_constexpr.cpp on the portable std::array backend, which is otherwise
// not exercised wherever <simd> is available

#define BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND
#include "test_simd_unsigned_constexpr.cpp"
