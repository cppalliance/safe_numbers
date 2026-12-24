// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build.
//
// Cluster K-40 (S3): a compile-assert guard on a 128-bit class object is never constant, so
// constant violations on u128 and i128 were not diagnosed. Findings L02-F2-01, L05-F2-02;
// reproducers review/verdicts/L02-F2-01/min.cpp, review/verdicts/L05-F2-02/min.cpp.
// Contract C.CA.DIAG.1 (compile_time_checks.adoc, What Is Diagnosed): a constant zero
// divisor is a build error for u8 to u128, as
// test/compile_fail_ca_unsigned_div_by_zero.cpp checks for the narrower types.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

u128 divide_by_zero()
{
    return u128{boost::int128::uint128{10U}} / u128{boost::int128::uint128{0U}};
}
