// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-15 (S1): the Boost.Charconv float to_chars size precheck is too small, so a short
// buffer is written past last with success. Finding L01-F2-03 (upstream charconv); reproducer
// review/verdicts/L01-F2-03/min.cpp.
// Contract C.CHARCONV.FLOAT.1: a buffer too small for the text gives errc::value_too_large and
// nothing is written past last. The short buffer is the front of a larger one filled with '#',
// so the library's writes stay inside the array and the test has no undefined behavior.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

// Formats v into the first size bytes of a 64 byte buffer; true when the call reported
// value_too_large, returned ptr == last and left every byte past last untouched
template <typename T, typename... Args>
auto rejected_in_bounds(const int size, const T v, const Args... args) -> bool
{
    char buf[64];
    std::memset(buf, '#', sizeof(buf));
    char* const last {buf + size};

    const auto r {boost::charconv::to_chars(buf, last, v, args...)};

    auto untouched {true};
    for (auto i {size}; i < 64; ++i)
    {
        if (buf[i] != '#')
        {
            untouched = false;
        }
    }

    return r.ec == std::errc::value_too_large && r.ptr == last && untouched;
}

int main()
{
    // Control: fixed with a precision is checked correctly ("3.14" needs 4 bytes)
    BOOST_TEST(rejected_in_bounds(3, f64{3.14}, chars_format::fixed, 2));

    // "0p+0" needs 4 bytes
    BOOST_TEST(rejected_in_bounds(1, f64{0.0}, chars_format::hex));
    BOOST_TEST(rejected_in_bounds(3, f32{0.0F}, chars_format::hex));

    // "3.0000000000000004e-01" needs 22 bytes
    BOOST_TEST(rejected_in_bounds(21, f64{0.1} + f64{0.2}, chars_format::scientific));
    BOOST_TEST(rejected_in_bounds(20, f64{0.1} + f64{0.2}, chars_format::scientific));

    // "-2.7638008e+07" needs 14 bytes
    BOOST_TEST(rejected_in_bounds(13, f32{-2.7638008e+07F}, chars_format::scientific));

    return boost::report_errors();
}
