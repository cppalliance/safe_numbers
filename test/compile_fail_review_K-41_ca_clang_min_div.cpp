// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// Clang build (test/compile_fail_ca_signed_div_min.cpp is the GCC test).
//
// Cluster K-41 (S3): the MIN / -1 guard contained a numeric_limits call, which Clang's
// __builtin_constant_p never folds, so Clang never emitted the check. Finding L11-F4-01;
// reproducer review/verdicts/L11-F4-01/min.cpp.
// Contract C.CA.DIAG.1 (the bad_min example of compile_time_checks.adoc): a constant
// i32{INT32_MIN} / i32{-1} is a build error on GCC and on Clang 14 or later.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

i32 min_over_minus_one()
{
    return i32{std::numeric_limits<std::int32_t>::min()} / i32{-1};
}
