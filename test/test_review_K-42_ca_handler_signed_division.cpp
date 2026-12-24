// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Build with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build.
//
// Cluster K-42 (S3): the compile-assert checks of signed division and modulo by zero had no
// handler exemption. Finding L04-F1-03; reproducer review/verdicts/L04-F1-03/min.cpp.
// Contract C.CA.SCOPE.2 (compile_time_checks.adoc, policies.adoc): user handler types
// are exempt; the handler defines the result (the wrapping handler returns the dividend).
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>

using namespace boost::safe_numbers;

struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_i32 = basic_i32<wrapping_handler>;
using wrap_u32 = basic_u32<wrapping_handler>;

int main()
{
    // Control: the unsigned helper is exempt
    BOOST_TEST(wrap_u32{10U} / wrap_u32{0U} == wrap_u32{10U});

    constexpr wrap_i32 quotient {wrap_i32{9} / wrap_i32{0}};
    BOOST_TEST(quotient == wrap_i32{9});

    BOOST_TEST(wrap_i32{10} / wrap_i32{0} == wrap_i32{10});
    BOOST_TEST(wrap_i32{10} % wrap_i32{0} == wrap_i32{10});

    // div_ceil and next_multiple_of divide through the same operators
    BOOST_TEST(div_ceil(wrap_u32{10U}, wrap_u32{0U}) == wrap_u32{10U});
    BOOST_TEST(div_ceil(wrap_i32{10}, wrap_i32{0}) == wrap_i32{10});
    BOOST_TEST(next_multiple_of(wrap_u32{10U}, wrap_u32{0U}) == wrap_u32{0U});
    BOOST_TEST(next_multiple_of(wrap_i32{10}, wrap_i32{0}) == wrap_i32{0});

    return boost::report_errors();
}
