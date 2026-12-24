// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized
// Clang build.
//
// Cluster K-26 (S2): Clang did not report the error attribute for an operation in a try block, and
// the check survived as an undefined _compile_assert_fail symbol, which a shared library accepts;
// the operation then ended the process at load or call time instead of throwing.
// Finding L05-F2-03; reproducer review/verdicts/L05-F2-03/min.cpp.
// Contract C.CA.NOCHANGE.1: with the macro, a diagnosed operation either stops the build or
// behaves as without it. A shared library cannot be stopped at link time, so the only report that
// holds for every link mode is a compile error. GCC always rejected this TU.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

int plugin_entry()
{
    try
    {
        return static_cast<int>(static_cast<std::uint32_t>(u32{10U} / u32{0U}));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}
