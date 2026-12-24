// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-49 (S3): Boost.Int128's std::format parser rejects the locale modifier L, a width taken
// from an argument and type c. Findings L01-F3-04, L02-F2-02 (upstream int128); reproducers
// review/verdicts/L02-F2-02/min.cpp, review/verdicts/L01-F3-04/min.cpp.
// Contract C.FMT.SPEC.1 (format.adoc): the specifiers documented for the safe integers apply to
// u128 and i128 as to u8 to u64. Runtime format strings keep today's failure a runtime one.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/core/lightweight_test.hpp>
#include <string>
#include <string_view>

#ifdef BOOST_INT128_HAS_FORMAT

#include <format>

using namespace boost::safe_numbers;

// std::vformat of fmt with one argument, or "format_error"
template <typename T>
auto format_or_error(const std::string_view fmt, const T& value) -> std::string
{
    try
    {
        return std::vformat(fmt, std::make_format_args(value));
    }
    catch (const std::format_error&)
    {
        return "format_error";
    }
}

// std::vformat of fmt with a value and a dynamic width, or "format_error"
template <typename T>
auto format_or_error(const std::string_view fmt, const T& value, const int& width) -> std::string
{
    try
    {
        return std::vformat(fmt, std::make_format_args(value, width));
    }
    catch (const std::format_error&)
    {
        return "format_error";
    }
}

int main()
{
    const u64 small {1234U};
    const u128 wide {1234U};
    const i128 signed_wide {-1234};
    const int width {8};

    BOOST_TEST_EQ(format_or_error("{:L}", wide), format_or_error("{:L}", small));
    BOOST_TEST_EQ(format_or_error("{:L}", signed_wide), std::string{"-1234"});
    BOOST_TEST_EQ(format_or_error("{:{}}", wide, width), format_or_error("{:{}}", small, width));
    BOOST_TEST_EQ(format_or_error("{:c}", u128{65U}), format_or_error("{:c}", u64{65U}));

    return boost::report_errors();
}

#else

int main()
{
    return 0;
}

#endif
