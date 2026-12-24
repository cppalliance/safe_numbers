// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-16 (S1): Boost.Charconv from_chars with chars_format::hex passes the base 16
// significand to the decimal path. Finding L01-F2-05 (upstream charconv); reproducer
// review/verdicts/L01-F2-05/min.cpp.
// Contract C.CHARCONV.FLOAT.1: hex text is read as hexadecimal floating-point notation, so the
// text to_chars writes reads back as the same value.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/core/lightweight_test.hpp>
#include <bit>
#include <cstdint>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

// True when text parses as hex into f64 with no error and gives exactly expected
auto reads_as(const char* text, const double expected) -> bool
{
    f64 v {0.0};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v, chars_format::hex)};
    return r.ec == std::errc{} && std::bit_cast<std::uint64_t>(static_cast<double>(v)) == std::bit_cast<std::uint64_t>(expected);
}

int main()
{
    // Control: 1.0 on any reading
    BOOST_TEST(reads_as("1p+0", 0x1p+0));

    BOOST_TEST(reads_as("1p+3", 0x1p+3));
    BOOST_TEST(reads_as("1p-1", 0x1p-1));
    BOOST_TEST(reads_as("1.8p+0", 0x1.8p+0));
    BOOST_TEST(reads_as("1p-1022", 0x1p-1022));

    return boost::report_errors();
}
