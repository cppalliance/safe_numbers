// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-50 (S3): Boost.Int128's format width parser overflows int for a width of 2^31 or
// more. Finding L01-F3-01 (upstream int128); reproducer review/verdicts/L01-F3-01/min.cpp.
// Contract C.FMT.SPEC.1: a width the builtin formatters reject gives std::format_error, as it
// does for u64; the parser has no undefined behavior.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/core/lightweight_test.hpp>
#include <string_view>

#ifdef BOOST_INT128_HAS_FORMAT

#include <format>

using namespace boost::safe_numbers;

// True when std::vformat(fmt, value) throws std::format_error and nothing else
template <typename T>
auto rejected_as_format_error(const std::string_view fmt, const T& value) -> bool
{
    try
    {
        static_cast<void>(std::vformat(fmt, std::make_format_args(value)));
    }
    catch (const std::format_error&)
    {
        return true;
    }
    catch (...)
    {
        return false;
    }

    return false;
}

int main()
{
    // Control: the builtin-backed type
    BOOST_TEST(rejected_as_format_error("{:2147483648}", u64{1U}));

    BOOST_TEST(rejected_as_format_error("{:2147483648}", u128{1U}));
    BOOST_TEST(rejected_as_format_error("{:4294967297}", u128{1U}));
    BOOST_TEST(rejected_as_format_error("{:2147483648}", i128{1}));

    return boost::report_errors();
}

#else

int main()
{
    return 0;
}

#endif
