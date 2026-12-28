// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// GCC build.
//
// Cluster K-47 (S3): the checks sit on the parameters of the operator helpers, so they depended on
// GCC's early-inlining budget; GCC 16 diagnosed neither of two violations in one function.
// Finding L11-F4-02; reproducer review/verdicts/L11-F4-02/min.cpp.
// Contract C.CA.DIAG.1 (compile_time_checks.adoc, Requirements and Behavior): GCC at -O1 or
// higher reports a constant zero divisor, and the page
// says this exact test shape becomes a build error.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    const u32 x {10U};

    BOOST_TEST_THROWS(static_cast<void>(x / u32{0U}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(x / u32{0U}), std::domain_error);

    return boost::report_errors();
}
