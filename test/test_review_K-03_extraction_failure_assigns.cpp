// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-03 (S1): operator>> assigns the target whether or not the extraction succeeded.
// Findings L06-F3-01, L01-F2-02; reproducers review/verdicts/L06-F3-01/min.cpp and
// review/verdicts/L01-F2-02/min.cpp.
// Contract C.IO.IN.4 (Q-07): text that is not a number, or no text at all, sets the fail bit and
// never throws; the target is not given a value that was not read.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

// Extracts from text into v; returns true when std::domain_error escaped
template <typename T>
auto extract_threw(const char* text, T& v, bool& failed) -> bool
{
    std::istringstream is {text};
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
    return threw;
}

int main()
{
    // Invalid text into bounded types whose range excludes 0: fail bit, no exception
    {
        bounded_uint<10U, 20U> bu {std::uint8_t{12U}};
        auto failed {false};
        BOOST_TEST(!extract_threw("abc", bu, failed));
        BOOST_TEST(failed);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(bu)), 12U);
    }
    {
        bounded_int<-20, -10> bi {std::int8_t{-12}};
        auto failed {false};
        BOOST_TEST(!extract_threw("abc", bi, failed));
        BOOST_TEST(failed);
        BOOST_TEST_EQ(static_cast<int>(static_cast<std::int8_t>(bi)), -12);
    }

    // A read loop over a bounded type ends at end of input with the fail bit, not an exception
    {
        std::istringstream is {"12 15"};
        bounded_uint<10U, 20U> v {std::uint8_t{10U}};
        auto count {0};
        auto threw {false};

        try
        {
            while (is >> v)
            {
                ++count;
            }
        }
        catch (const std::domain_error&)
        {
            threw = true;
        }

        BOOST_TEST(!threw);
        BOOST_TEST_EQ(count, 2);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(v)), 15U);
    }

    // Exhausted stream: the target keeps its value (the library copied an uninitialized temporary)
    {
        std::istringstream first {"123456789"};
        std::istringstream second {""};
        u32 a {1U};
        u32 b {7U};
        first >> a;
        second >> b;
        BOOST_TEST(second.fail());
        BOOST_TEST_EQ(b, u32{7U});
    }

    // Invalid text into the plain types: fail bit, no exception, the prior value stays
    {
        std::istringstream is {"abc"};
        u32 a {7U};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(a, u32{7U});
    }
    {
        std::istringstream is {"abc"};
        i8 a {std::int8_t{-7}};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(a, i8{std::int8_t{-7}});
    }
    {
        std::istringstream is {"abc"};
        u8 a {std::uint8_t{7U}};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(a, u8{std::uint8_t{7U}});
    }
    {
        std::istringstream is {"abc"};
        i64 a {-7};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(a, i64{-7});
    }

    {
        std::istringstream is {"abc"};
        u128 a {u128{7U}};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(a, u128{7U});
    }

    // A stream that is already failed leaves every branch untouched
    {
        std::istringstream is {"5 5 5"};
        is.setstate(std::ios_base::failbit);
        u8 a {std::uint8_t{7U}};
        i8 b {std::int8_t{-7}};
        u16 c {7U};
        is >> a >> b >> c;
        BOOST_TEST_EQ(a, u8{std::uint8_t{7U}});
        BOOST_TEST_EQ(b, i8{std::int8_t{-7}});
        BOOST_TEST_EQ(c, u16{7U});
    }

    // Float types
    {
        std::istringstream is {"abc"};
        f64 a {1.5};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST(a == f64{1.5});
    }
    {
        std::istringstream is {""};
        f32 a {2.5F};
        is >> a;
        BOOST_TEST(is.fail());
        BOOST_TEST(a == f32{2.5F});
    }

    // A successful read still assigns
    {
        std::istringstream is {"42"};
        u32 a {7U};
        is >> a;
        BOOST_TEST(!is.fail());
        BOOST_TEST_EQ(a, u32{42U});
    }

    return boost::report_errors();
}
