// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-17 (S1): Boost.Int128's wide-character operator>> narrows each character to char, so
// letters whose low byte is a digit are read as digits. Finding L01-F1-03 (upstream int128);
// reproducer review/verdicts/L01-F1-03/min.cpp.
// Contract C.IO.IN.1: text that is not a number sets the fail bit; a number ends at the first
// character that is not a digit.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

int main()
{
    // U+0431 U+0432 U+0433: three Cyrillic letters, no digit; low bytes 0x31 0x32 0x33
    const std::wstring letters {static_cast<wchar_t>(0x0431), static_cast<wchar_t>(0x0432), static_cast<wchar_t>(0x0433)};

    {
        std::wistringstream is {letters};
        u128 v {7U};
        is >> v;
        BOOST_TEST(is.fail());
    }
    {
        std::wistringstream is {letters};
        i128 v {7};
        is >> v;
        BOOST_TEST(is.fail());
    }

    // U+4E2D U+4E35: low bytes '-' and '5'
    {
        const std::wstring cjk {static_cast<wchar_t>(0x4E2D), static_cast<wchar_t>(0x4E35)};
        std::wistringstream is {cjk};
        i128 v {7};
        is >> v;
        BOOST_TEST(is.fail());
    }

    // "12" followed by U+0433: the number is 12
    {
        const std::wstring mixed {L'1', L'2', static_cast<wchar_t>(0x0433)};
        std::wistringstream is {mixed};
        u128 v {7U};
        is >> v;
        BOOST_TEST(!is.fail());
        BOOST_TEST(v == u128{12U});
    }

    return boost::report_errors();
}
