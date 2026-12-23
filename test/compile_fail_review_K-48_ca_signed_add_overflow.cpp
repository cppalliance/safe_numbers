// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build (GCC 11, 12 and Ubuntu's 13.3 compiled it; GCC 14 and 16 always rejected it).
//
// Cluster K-48 (S3): GCC 11 to 13 do not fold a guard on a condition derived from an overflow
// builtin; the guards name the operands as well. Finding L11-F4-03;
// reproducer review/verdicts/L11-F4-03/min.cpp (linux-aarch64.sh for GCC 13.3).
// Contract C.CA.DIAG.1 (compile_time_checks.adoc, overview.adoc): GCC 11 or later
// reports a constant signed addition overflow.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

i32 add_overflow()
{
    return i32{std::numeric_limits<std::int32_t>::max()} + i32{1};
}
