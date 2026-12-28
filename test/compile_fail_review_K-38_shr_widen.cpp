// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-38 (S3): shr<overflow_policy::widen> is accepted and sends a count of at least the
// width to BOOST_SAFE_NUMBERS_UNREACHABLE. Finding L04-F2-04; reproducer
// review/verdicts/L04-F2-04/min.cpp.
// Contract C.POLICY.WIDEN.2 (a) (Q-14): shr<overflow_policy::widen> must not compile, as sub, div
// and mod with widen do not.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers;

void widening_right_shift(const u8 a, const u8 b)
{
    static_cast<void>(shr<overflow_policy::widen>(a, b));
}
