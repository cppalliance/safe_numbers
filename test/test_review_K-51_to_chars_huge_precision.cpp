// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-51 (S3): Boost.Charconv's float to_chars overflows int in its size computation for a
// precision near INT_MAX. Finding L01-F3-03 (upstream charconv); reproducer
// review/verdicts/L01-F3-03/min.cpp.
// Contract C.CHARCONV.FLOAT.1: with a buffer that holds the text, to_chars succeeds and writes the
// exact text. This needs a buffer of 2 GiB or more; the test skips when it cannot allocate one.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

int main()
{
    const f64 v {1.5};

    // Control: a small buffer cannot hold the text
    char small[64] {};
    const auto a {boost::charconv::to_chars(small, small + 64, v, chars_format::scientific, 2147483647)};
    BOOST_TEST(a.ec == std::errc::value_too_large);

    constexpr std::size_t cap {2147487744U};
    auto* const buf {static_cast<char*>(std::malloc(cap))};
    if (buf == nullptr)
    {
        std::cerr << "skipped: cannot allocate a 2 GiB buffer" << std::endl;
        return boost::report_errors();
    }

    // Precision INT_MAX - 5: "1." then 2147483642 digits then "e+00" is 2147483648 characters
    const auto r {boost::charconv::to_chars(buf, buf + cap, v, chars_format::scientific, 2147483642)};
    BOOST_TEST(r.ec == std::errc{});
    BOOST_TEST_EQ(r.ptr - buf, static_cast<std::ptrdiff_t>(2147483648LL));
    BOOST_TEST(r.ec == std::errc{} && std::memcmp(buf, "1.50", 4) == 0);

    // Precision INT_MAX: 2147483653 characters (the Clang build returns "1.5e+00" today)
    const auto m {boost::charconv::to_chars(buf, buf + cap, v, chars_format::scientific, 2147483647)};
    BOOST_TEST(m.ec == std::errc{});
    BOOST_TEST_EQ(m.ptr - buf, static_cast<std::ptrdiff_t>(2147483653LL));

    std::free(buf);

    return boost::report_errors();
}
