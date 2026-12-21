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
#include <locale>
#include <sstream>
#include <string>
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

// A numpunct that groups digits by three with ','
struct grouping_punct : std::numpunct<char>
{
    char do_thousands_sep() const override { return ','; }
    std::string do_grouping() const override { return "\3"; }
};

// Extracts text into v with a digit grouping locale imbued; reports the exception and the fail bit
template <typename T>
auto grouped_extract(const char* text, T& v, bool& failed) -> bool
{
    std::istringstream is {text};
    is.imbue(std::locale {is.getloc(), new grouping_punct});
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

    // A bounded target throws for any number outside its domain, whatever the basis width or the
    // magnitude of the text (the standard extractor reports the large ones as a range failure)
    BOOST_TEST(bounded_threw("5000000000", bounded_uint<0U, 200U>{std::uint8_t{5U}}));
    BOOST_TEST(bounded_threw("2000", bounded_uint<0U, 1000U>{std::uint16_t{5U}}));
    BOOST_TEST(bounded_threw("70000", bounded_uint<0U, 1000U>{std::uint16_t{5U}}));
    BOOST_TEST(bounded_threw("40000", bounded_int<-1000, 1000>{std::int16_t{5}}));
    BOOST_TEST(bounded_threw("-40000", bounded_int<-1000, 1000>{std::int16_t{5}}));
    BOOST_TEST(bounded_threw("3000000000", bounded_int<-100, 100>{std::int8_t{5}}));
    BOOST_TEST(bounded_threw("-3000000000", bounded_int<-100, 100>{std::int8_t{5}}));
    BOOST_TEST(bounded_threw("4294967296", bounded_uint<0U, 100000U>{std::uint32_t{5U}}));
    BOOST_TEST(bounded_threw("99999999999999999999999", bounded_uint<0U, 100000U>{std::uint32_t{5U}}));

    // Invalid text into a bounded target is not a domain error: fail bit, no exception, unmodified
    BOOST_TEST(fails_unmodified("abc", bounded_uint<10U, 200U>{std::uint8_t{12U}}));
    BOOST_TEST(fails_unmodified("abc", bounded_uint<10U, 1000U>{std::uint16_t{12U}}));
    BOOST_TEST(fails_unmodified("abc", bounded_int<-20, -10>{std::int8_t{-12}}));

    // A non-bounded target keeps the fail bit and stays unmodified, with no exception
    BOOST_TEST(fails_unmodified("70000", u16{7U}));
    BOOST_TEST(fails_unmodified("-40000", i16{7}));
    BOOST_TEST(fails_unmodified("5000000000", u8{std::uint8_t{7U}}));
    BOOST_TEST(fails_unmodified("5000000000", u32{7U}));
    BOOST_TEST(fails_unmodified("3000000000", i8{std::int8_t{7}}));

    // The stream is left good after a bounded domain error, as for an in-basis value
    {
        std::istringstream is {"70000"};
        bounded_uint<0U, 1000U> v {std::uint16_t{5U}};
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
        BOOST_TEST(!is.fail());
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint16_t>(v)), 5U);
    }

    // A grouping failure stores the parsed value with the fail bit: it is invalid text, not a range
    // failure, even when the value equals the limit of the underlying type
    {
        bounded_uint<0U, 65535U> a {std::uint16_t{5U}};
        auto failed {false};
        BOOST_TEST(!grouped_extract("6,5535", a, failed));
        BOOST_TEST(failed);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint16_t>(a)), 5U);

        bounded_int<-1000, 1000> b {std::int16_t{5}};
        BOOST_TEST(!grouped_extract("-3,2768", b, failed));
        BOOST_TEST(failed);
        BOOST_TEST_EQ(static_cast<int>(static_cast<std::int16_t>(b)), 5);

        bounded_uint<0U, 200U> c {std::uint8_t{5U}};
        BOOST_TEST(!grouped_extract("4,294967295", c, failed));
        BOOST_TEST(failed);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(c)), 5U);

        // Correctly grouped numbers: in range reads, out of domain throws
        bounded_uint<0U, 65535U> d {std::uint16_t{5U}};
        BOOST_TEST(!grouped_extract("6,553", d, failed));
        BOOST_TEST(!failed);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint16_t>(d)), 6553U);

        bounded_uint<0U, 1000U> e {std::uint16_t{5U}};
        BOOST_TEST(grouped_extract("2,000", e, failed));

        // Documented limit: with digit grouping an overflowing number keeps the fail bit
        bounded_uint<0U, 1000U> f {std::uint16_t{5U}};
        BOOST_TEST(!grouped_extract("70,000", f, failed));
        BOOST_TEST(failed);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint16_t>(f)), 5U);
    }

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
