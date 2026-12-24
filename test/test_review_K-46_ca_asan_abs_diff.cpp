// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Build with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT and -fsanitize=address in an optimized
// build (failed with GCC 15 and 16; GCC 13, 14 and Clang always built it).
//
// Cluster K-46 (S3): under GCC 15/16 AddressSanitizer the statically dead arm of a comparison on
// constants survives, and its compile-assert call fired. Finding L05-F2-04; reproducer
// review/verdicts/L05-F2-04/min.cpp.
// Contract C.UTIL.ABSDIFF.1 and C.CA.SCOPE.1: abs_diff never errors, and an operation that is not
// executed is not diagnosed.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

namespace {

inline auto user_ternary(const u32 a, const u32 b) -> u32
{
    return a > b ? a - b : b - a;
}

} // namespace

int main()
{
    BOOST_TEST_EQ(abs_diff(0_u32, 5_u32), 5_u32);
    BOOST_TEST_EQ(user_ternary(0_u32, 7_u32), 7_u32);

    return boost::report_errors();
}
