// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-04 (S1): operator>> narrows the 8-bit intermediate with no range check.
// Finding L01-F1-01; reproducer review/verdicts/L01-F1-01/min.cpp.
// Contract C.IO.IN.4 (Q-07): a number that does not fit an 8-bit target sets the fail bit, throws
// nothing and leaves the target unmodified; a bounded target throws std::domain_error. It is
// never stored reduced.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

// True when extracting text into T set the fail bit, threw nothing and left init unmodified
template <typename T>
auto fails_unmodified(const char* text, const T init) -> bool
{
    std::istringstream is {text};
    auto v {init};

    try
    {
        is >> v;
    }
    catch (...)
    {
        return false;
    }

    return is.fail() && v == init;
}

// True when extracting text into a bounded target threw std::domain_error
template <typename T>
auto bounded_threw(const char* text, T v) -> bool
{
    std::istringstream is {text};

    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        return true;
    }

    return false;
}

int main()
{
    // Control: the largest value fits and is stored with the stream good
    {
        std::istringstream is {"255"};
        u8 v {};
        is >> v;
        BOOST_TEST(!is.fail());
        BOOST_TEST_EQ(v, u8{std::uint8_t{255U}});
    }

    BOOST_TEST(fails_unmodified("300", u8{std::uint8_t{7U}}));
    BOOST_TEST(fails_unmodified("256", u8{std::uint8_t{7U}}));
    BOOST_TEST(fails_unmodified("200", i8{std::int8_t{7}}));
    BOOST_TEST(fails_unmodified("128", i8{std::int8_t{7}}));
    BOOST_TEST(fails_unmodified("-200", i8{std::int8_t{7}}));
    BOOST_TEST(fails_unmodified("-129", i8{std::int8_t{7}}));
    BOOST_TEST(fails_unmodified("300", sat_u8{std::uint8_t{7U}}));
    BOOST_TEST(bounded_threw("300", bounded_uint<0U, 200U>{std::uint8_t{5U}}));
    BOOST_TEST(bounded_threw("250", bounded_uint<0U, 200U>{std::uint8_t{5U}}));
    BOOST_TEST(bounded_threw("300", bounded_int<-100, 100>{std::int8_t{5}}));

    // Controls: the edges of the 8-bit range are stored with the stream good
    {
        std::istringstream is {"127 -128 0"};
        i8 a {};
        i8 b {};
        u8 c {std::uint8_t{9U}};
        is >> a >> b >> c;
        BOOST_TEST(!is.fail());
        BOOST_TEST_EQ(a, i8{std::int8_t{127}});
        BOOST_TEST_EQ(b, i8{std::int8_t{-128}});
        BOOST_TEST_EQ(c, u8{std::uint8_t{0U}});
    }

    // A rejected value does not poison the target for the next successful read
    {
        std::istringstream is {"300"};
        u8 v {std::uint8_t{7U}};
        is >> v;
        BOOST_TEST(is.fail());
        BOOST_TEST_EQ(v, u8{std::uint8_t{7U}});
        is.clear();
        is.str("44");
        is >> v;
        BOOST_TEST(!is.fail());
        BOOST_TEST_EQ(v, u8{std::uint8_t{44U}});
    }

    return boost::report_errors();
}
