// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-27 (S2): the Boost.Charconv float to_chars size precheck is too large, so a buffer
// that holds the shortest output is rejected. Finding L01-F2-04 (upstream charconv); reproducer
// review/verdicts/L01-F2-04/min.cpp.
// Contract C.CHARCONV.FLOAT.1: to_chars without a precision succeeds whenever the buffer holds the
// shortest representation, as std::to_chars does.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstring>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

// Formats v into a buffer of exactly size bytes; returns the text, or "error" on failure
template <typename T, typename... Args>
auto exact_fit(const int size, const T v, const Args... args) -> std::string
{
    char buf[64] {};
    const auto r {boost::charconv::to_chars(buf, buf + size, v, args...)};

    if (r.ec != std::errc{})
    {
        return "error";
    }

    return std::string(buf, r.ptr);
}

int main()
{
    // Control: a large buffer gives the shortest text
    BOOST_TEST_EQ(exact_fit(64, f64{1.0}), std::string{"1"});

    BOOST_TEST_EQ(exact_fit(1, f64{1.0}), std::string{"1"});
    BOOST_TEST_EQ(exact_fit(16, f64{1.0}), std::string{"1"});
    BOOST_TEST_EQ(exact_fit(1, f32{1.0F}), std::string{"1"});
    BOOST_TEST_EQ(exact_fit(5, f64{1.0}, chars_format::scientific), std::string{"1e+00"});
    BOOST_TEST_EQ(exact_fit(4, f64{1.0}, chars_format::hex), std::string{"1p+0"});

    return boost::report_errors();
}
