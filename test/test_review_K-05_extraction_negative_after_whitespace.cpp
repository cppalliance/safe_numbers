// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-05 (S1): operator>> negative-sign guard peeks before whitespace is skipped.
// Finding L01-F1-02; reproducer review/verdicts/L01-F1-02/min.cpp.
// Contract C.IO.IN.4 (Q-07): a negative number read into an unsigned target throws
// std::domain_error (whitespace is skipped first when skipws is set); it is never stored modulo 2^N.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

// True when the second extraction from text into T threw std::domain_error and left the first
// value read intact
template <typename T>
auto second_throws_domain_error(const char* text, const T init) -> bool
{
    std::istringstream is {text};
    auto first {init};
    auto second {init};

    try
    {
        is >> first >> second;
    }
    catch (const std::domain_error&)
    {
        return first != init && second == init;
    }
    catch (...)
    {
        return false;
    }

    return false;
}

// Extraction under noskipws: reports whether std::domain_error escaped, the fail bit, and whether
// the target is unmodified
template <typename T>
auto noskipws_extract(const char* text, const T init, bool& failed, bool& unmodified) -> bool
{
    std::istringstream is {text};
    is >> std::noskipws;
    auto v {init};
    auto threw {false};

    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }

    failed = is.fail();
    unmodified = v == init;
    return threw;
}

int main()
{
    // Leading whitespace is skipped by default, so these are the same input as "-5"
    BOOST_TEST(second_throws_domain_error("10 -5", u32{7U}));
    BOOST_TEST(second_throws_domain_error("10\n-1", u64{7U}));
    BOOST_TEST(second_throws_domain_error("10\t-5", u8{std::uint8_t{7U}}));
    BOOST_TEST(second_throws_domain_error("10 -5", u16{7U}));
    BOOST_TEST(second_throws_domain_error("10 -5", sat_u32{7U}));
    BOOST_TEST(second_throws_domain_error("10 -5", u128{u128{7U}}));
    BOOST_TEST(second_throws_domain_error("10 -4294967286", bounded_uint<0U, 100000U>{u32{7U}}));

    // Leading whitespace before the first value
    {
        std::istringstream is {"   -5"};
        u32 v {7U};
        auto threw {false};

        try
        {
            is >> v;
        }
        catch (const std::domain_error&)
        {
            threw = true;
        }

        BOOST_TEST(threw);
        BOOST_TEST_EQ(v, u32{7U});
    }

    // The unsigned guard still fires on a sign with no leading whitespace
    {
        auto failed {false};
        auto unmodified {false};
        BOOST_TEST(noskipws_extract("-5", u32{7U}, failed, unmodified));
        BOOST_TEST(unmodified);
    }

    // With noskipws no whitespace is skipped: no guard, the extraction fails
    {
        auto failed {false};
        auto unmodified {false};
        BOOST_TEST(!noskipws_extract(" -5", u32{7U}, failed, unmodified));
        BOOST_TEST(failed);
        BOOST_TEST(unmodified);
    }

    // Exhausted stream and whitespace only: no throw, fail bit, target unmodified
    {
        auto failed {false};
        auto unmodified {false};
        BOOST_TEST(!noskipws_extract("", u32{7U}, failed, unmodified));
        BOOST_TEST(failed);
        BOOST_TEST(unmodified);
    }
    {
        std::istringstream is {"   "};
        u32 v {7U};
        is >> v;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(v, u32{7U});
    }

    // Signed targets read a negative value after whitespace normally
    {
        std::istringstream is {"10 -5"};
        i32 a {};
        i32 b {};
        is >> a >> b;
        BOOST_TEST(!is.fail());
        BOOST_TEST_EQ(a, i32{10});
        BOOST_TEST_EQ(b, i32{-5});
    }

    return boost::report_errors();
}
