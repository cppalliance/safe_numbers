// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE with GCC 16, -std=c++26, on x86-64 (the std::simd backend).
//
// Cluster K-39 (S3): simd.hpp names raw_lanes, which only the array backend declares, so the
// std::simd backend does not compile. Finding L08-F1-01; reproducer review/verdicts/L08-F1-01/min.cpp.
// Contract C.SIMD.BACKEND.1 (simd.adoc): the std::simd backend is selected where available and
// builds. On other targets the array backend is used and this test compiles today.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/simd.hpp>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::i32;

simd::vec<i32, 8> add_lanes(const simd::vec<i32, 8> a, const simd::vec<i32, 8> b)
{
    return a + b;
}
