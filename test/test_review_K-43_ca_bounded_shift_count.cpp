// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Build with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build.
//
// Cluster K-43 (S3): a compile-assert guard on the condition alone fired when a bounded domain
// proved the violation, although every operand is a runtime value. Finding L06-F2-01; reproducer
// review/verdicts/L06-F2-01/min.cpp.
// Contract C.CA.SCOPE.1 (compile_time_checks.adoc): a known range is not enough for a
// diagnosis; with the macro the program behaves as without it (the shift throws when executed).
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

using count_type = bounded_uint<40U, 50U>;

// External linkage: compiled for unknown x, count and do_shift
u32 scale(const u32 x, const count_type count, const bool do_shift)
{
    if (do_shift)
    {
        return x << static_cast<u32>(count);
    }

    return x;
}

int main()
{
    volatile std::uint8_t raw_count {45U};
    volatile std::uint32_t raw_x {7U};
    volatile bool do_shift {false};

    const count_type count {static_cast<std::uint8_t>(raw_count)};
    const u32 x {static_cast<std::uint32_t>(raw_x)};

    BOOST_TEST_EQ(scale(x, count, do_shift), u32{7U});
    BOOST_TEST_THROWS(static_cast<void>(scale(x, count, !do_shift)), std::overflow_error);

    return boost::report_errors();
}
