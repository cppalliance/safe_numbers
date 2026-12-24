// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-04 (S1): operator>> narrows the 8-bit intermediate with no range check.
// Finding L01-F1-01; reproducer review/verdicts/L01-F1-01/min.cpp.
// Contract C.IO.IN.4 (Q-07): a number that does not fit an 8-bit target sets the fail bit, throws
// nothing and leaves the target unmodified; a bounded target throws std::domain_error. It is
// never stored reduced.
// A bounded target also throws under a digit grouping locale, up to the 64-bit limit.
// The review/ files are in the git history only; test/Jamfile says how to read them.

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

// A numpunct that groups digits with ',', by three unless told otherwise
template <typename charT>
struct grouping_punct : std::numpunct<charT>
{
    explicit grouping_punct(const char* groups = "\3") : groups_ {groups} {}
    charT do_thousands_sep() const override { return static_cast<charT>(','); }
    std::string do_grouping() const override { return groups_; }
    std::string groups_;
};

// Extracts text into v with a digit grouping locale imbued; reports the exception and the fail bit
template <typename T>
auto grouped_extract(const char* text, T& v, bool& failed) -> bool
{
    std::istringstream is {text};
    is.imbue(std::locale {is.getloc(), new grouping_punct<char>});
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

// What one extraction under a digit grouping locale did
enum class outcome
{
    stored,
    threw_domain_error,
    failed,
    other
};

// Extracts text into v with a digit grouping locale imbued. A throw or a fail bit that also
// changed the target, or that left the stream in an unexpected state, is reported as other
template <typename charT, typename T>
auto grouped_outcome(const charT* text, T& v, const char* groups = "\3") -> outcome
{
    std::basic_istringstream<charT> is {text};
    is.imbue(std::locale {is.getloc(), new grouping_punct<charT> {groups}});
    const auto init {v};

    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        return !is.fail() && v == init ? outcome::threw_domain_error : outcome::other;
    }
    catch (...)
    {
        return outcome::other;
    }

    if (is.fail())
    {
        return v == init ? outcome::failed : outcome::other;
    }

    return outcome::stored;
}

template <typename charT, typename T>
auto grouped_throws(const charT* text, T v, const char* groups = "\3") -> bool
{
    return grouped_outcome(text, v, groups) == outcome::threw_domain_error;
}

template <typename charT, typename T>
auto grouped_fails(const charT* text, T v, const char* groups = "\3") -> bool
{
    return grouped_outcome(text, v, groups) == outcome::failed;
}

template <typename charT, typename T>
auto grouped_reads(const charT* text, T v, const T expected, const char* groups = "\3") -> bool
{
    return grouped_outcome(text, v, groups) == outcome::stored && v == expected;
}

// Correctly grouped numbers outside the domain throw for every 8, 16 and 32-bit basis, also when
// the number does not fit the basis
void test_grouped_out_of_domain()
{
    const bounded_uint<0U, 100U> u8_v {std::uint8_t{5U}};
    const bounded_int<-100, 100> i8_v {std::int8_t{5}};
    const bounded_uint<0U, 1000U> u16_v {std::uint16_t{5U}};
    const bounded_int<-1000, 1000> i16_v {std::int16_t{5}};
    const bounded_uint<0U, 5000000U> u32_v {std::uint32_t{5U}};
    const bounded_int<-5000000, 5000000> i32_v {std::int32_t{5}};

    BOOST_TEST(grouped_throws("1,000", u8_v));
    BOOST_TEST(grouped_throws("5,000,000,000", u8_v));
    BOOST_TEST(grouped_throws("3,000,000,000", i8_v));
    BOOST_TEST(grouped_throws("-3,000,000,000", i8_v));
    BOOST_TEST(grouped_throws("2,000", u16_v));
    BOOST_TEST(grouped_throws("65,536", u16_v));
    BOOST_TEST(grouped_throws("70,000", u16_v));
    BOOST_TEST(grouped_throws("2,000", i16_v));
    BOOST_TEST(grouped_throws("40,000", i16_v));
    BOOST_TEST(grouped_throws("-40,000", i16_v));
    BOOST_TEST(grouped_throws("6,000,000", u32_v));
    BOOST_TEST(grouped_throws("4,294,967,296", u32_v));
    BOOST_TEST(grouped_throws("18,446,744,073,709,551,615", u32_v));
    BOOST_TEST(grouped_throws("6,000,000", i32_v));
    BOOST_TEST(grouped_throws("3,000,000,000", i32_v));
    BOOST_TEST(grouped_throws("-3,000,000,000", i32_v));
    BOOST_TEST(grouped_throws("9,223,372,036,854,775,807", i32_v));
    BOOST_TEST(grouped_throws("-9,223,372,036,854,775,808", i32_v));

    // Digits without separators are correct text in a grouping locale
    BOOST_TEST(grouped_throws("70000", u16_v));

    BOOST_TEST(grouped_throws(L"5,000,000,000", u8_v));
    BOOST_TEST(grouped_throws(L"-3,000,000,000", i8_v));
    BOOST_TEST(grouped_throws(L"70,000", u16_v));
    BOOST_TEST(grouped_throws(L"-40,000", i16_v));
    BOOST_TEST(grouped_throws(L"4,294,967,296", u32_v));
    BOOST_TEST(grouped_throws(L"-3,000,000,000", i32_v));
}

// Correctly grouped numbers inside the domain are stored. An 8-bit value has no separator when
// digits are grouped by three, so those rows group by one
void test_grouped_in_domain()
{
    BOOST_TEST(grouped_reads("1,0,0", bounded_uint<0U, 200U>{std::uint8_t{5U}},
                             bounded_uint<0U, 200U>{std::uint8_t{100U}}, "\1"));
    BOOST_TEST(grouped_reads("-1,0,0", bounded_int<-100, 100>{std::int8_t{5}},
                             bounded_int<-100, 100>{std::int8_t{-100}}, "\1"));
    BOOST_TEST(grouped_reads("1,000", bounded_uint<0U, 1000U>{std::uint16_t{5U}},
                             bounded_uint<0U, 1000U>{std::uint16_t{1000U}}));
    BOOST_TEST(grouped_reads("-1,000", bounded_int<-1000, 1000>{std::int16_t{5}},
                             bounded_int<-1000, 1000>{std::int16_t{-1000}}));
    BOOST_TEST(grouped_reads("4,000,000", bounded_uint<0U, 5000000U>{std::uint32_t{5U}},
                             bounded_uint<0U, 5000000U>{std::uint32_t{4000000U}}));
    BOOST_TEST(grouped_reads("-4,000,000", bounded_int<-5000000, 5000000>{std::int32_t{5}},
                             bounded_int<-5000000, 5000000>{std::int32_t{-4000000}}));
    BOOST_TEST(grouped_reads(L"-1,000", bounded_int<-1000, 1000>{std::int16_t{5}},
                             bounded_int<-1000, 1000>{std::int16_t{-1000}}));
}

// A wrongly grouped number is invalid text whatever its magnitude: fail bit and no exception
void test_wrongly_grouped()
{
    const bounded_uint<0U, 100U> u8_v {std::uint8_t{5U}};
    const bounded_int<-100, 100> i8_v {std::int8_t{5}};
    const bounded_uint<0U, 1000U> u16_v {std::uint16_t{5U}};
    const bounded_int<-1000, 1000> i16_v {std::int16_t{5}};
    const bounded_uint<0U, 5000000U> u32_v {std::uint32_t{5U}};
    const bounded_int<-5000000, 5000000> i32_v {std::int32_t{5}};

    // In domain
    BOOST_TEST(grouped_fails("0,50", u8_v));
    BOOST_TEST(grouped_fails("-0,50", i8_v));
    BOOST_TEST(grouped_fails("1,00", u16_v));
    BOOST_TEST(grouped_fails("-1,00", i16_v));
    BOOST_TEST(grouped_fails("1,00,000", u32_v));
    BOOST_TEST(grouped_fails("-1,00,000", i32_v));

    // Out of domain, out of the basis and beyond 32 bits
    BOOST_TEST(grouped_fails("1,00", u8_v));
    BOOST_TEST(grouped_fails("5,00,0000000", u8_v));
    BOOST_TEST(grouped_fails("-3,00,0000000", i8_v));
    BOOST_TEST(grouped_fails("7,0000", u16_v));
    BOOST_TEST(grouped_fails("-4,0000", i16_v));
    BOOST_TEST(grouped_fails("4,294967296", u32_v));
    BOOST_TEST(grouped_fails("-3,000000000", i32_v));
    BOOST_TEST(grouped_fails(L"7,0000", u16_v));
    BOOST_TEST(grouped_fails(L"-3,00,0000000", i8_v));
}

// Beyond the 64-bit range the extractor stores the limit and sets the fail bit, which a grouping
// failure also does: the fail bit stays with a grouping locale and the domain error needs none
void test_beyond_64_bits()
{
    const bounded_uint<0U, 100U> u8_v {std::uint8_t{5U}};
    const bounded_int<-100, 100> i8_v {std::int8_t{5}};
    const bounded_uint<0U, 1000U> u16_v {std::uint16_t{5U}};
    const bounded_int<-1000, 1000> i16_v {std::int16_t{5}};
    const bounded_uint<0U, 100000U> u32_v {std::uint32_t{5U}};
    const bounded_int<-100000, 100000> i32_v {std::int32_t{5}};
    const bounded_uint<0ULL, 5000000000ULL> u64_v {std::uint64_t{5U}};
    const bounded_int<-5000000000LL, 5000000000LL> i64_v {std::int64_t{5}};

    BOOST_TEST(grouped_fails("18,446,744,073,709,551,616", u8_v));
    BOOST_TEST(grouped_fails("-9,223,372,036,854,775,809", i8_v));
    BOOST_TEST(grouped_fails("18,446,744,073,709,551,616", u16_v));
    BOOST_TEST(grouped_fails("9,223,372,036,854,775,808", i16_v));
    BOOST_TEST(grouped_fails("18,446,744,073,709,551,616", u32_v));
    BOOST_TEST(grouped_fails("-9,223,372,036,854,775,809", i32_v));
    BOOST_TEST(grouped_fails("18,446,744,073,709,551,616", u64_v));
    BOOST_TEST(grouped_fails("-9,223,372,036,854,775,809", i64_v));
    BOOST_TEST(grouped_fails("99999999999999999999999", u32_v));
    BOOST_TEST(grouped_fails(L"18,446,744,073,709,551,616", u16_v));

    // A 64-bit basis throws for a grouped number that 64 bits can hold
    BOOST_TEST(grouped_throws("5,000,000,001", u64_v));
    BOOST_TEST(grouped_throws("-5,000,000,001", i64_v));

    BOOST_TEST(bounded_threw("18446744073709551616", u8_v));
    BOOST_TEST(bounded_threw("-9223372036854775809", i8_v));
    BOOST_TEST(bounded_threw("18446744073709551616", u16_v));
    BOOST_TEST(bounded_threw("9223372036854775808", i16_v));
    BOOST_TEST(bounded_threw("99999999999999999999999", u32_v));
    BOOST_TEST(bounded_threw("-99999999999999999999999", i32_v));
    BOOST_TEST(bounded_threw("18446744073709551616", u64_v));
    BOOST_TEST(bounded_threw("-9223372036854775809", i64_v));
}

// True when extracting text without digit grouping threw std::domain_error, left the fail bit
// clear and left the target unmodified
template <typename T>
auto throws_and_clears_failbit(const char* text, T v) -> bool
{
    std::istringstream is {text};
    const auto init {v};

    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        return !is.fail() && v == init;
    }

    return false;
}

// Text beyond 64 bits sets the fail bit in the standard extractor, which the bounded domain error
// clears. A wrongly grouped number that reads as the 64-bit limit keeps it
void test_64_bit_limit()
{
    const bounded_uint<0U, 100U> u8_v {std::uint8_t{5U}};
    const bounded_uint<0U, 1000U> u16_v {std::uint16_t{5U}};
    const bounded_uint<0ULL, 5000000000ULL> u64_v {std::uint64_t{5U}};
    const bounded_int<-100, 100> i8_v {std::int8_t{5}};
    const bounded_int<-100000, 100000> i32_v {std::int32_t{5}};
    const bounded_int<-5000000000LL, 5000000000LL> i64_v {std::int64_t{5}};

    BOOST_TEST(throws_and_clears_failbit("99999999999999999999999", u8_v));
    BOOST_TEST(throws_and_clears_failbit("99999999999999999999999", u16_v));
    BOOST_TEST(throws_and_clears_failbit("99999999999999999999999", u64_v));
    BOOST_TEST(throws_and_clears_failbit("-9223372036854775809", i8_v));
    BOOST_TEST(throws_and_clears_failbit("-9223372036854775809", i32_v));
    BOOST_TEST(throws_and_clears_failbit("-9223372036854775809", i64_v));

    BOOST_TEST(grouped_fails("18,446744073709551615", u8_v));
    BOOST_TEST(grouped_fails("18,446744073709551615", u16_v));
    BOOST_TEST(grouped_fails("18,446744073709551615", u64_v));
    BOOST_TEST(grouped_fails("-9,223372036854775808", i8_v));
    BOOST_TEST(grouped_fails("-9,223372036854775808", i32_v));
    BOOST_TEST(grouped_fails("-9,223372036854775808", i64_v));
    BOOST_TEST(grouped_fails("9,223372036854775807", i32_v));
}

// A non-bounded target sets the fail bit for a number that does not fit, grouped or not
void test_grouped_non_bounded()
{
    BOOST_TEST(grouped_fails("1,000", u8{std::uint8_t{7U}}));
    BOOST_TEST(grouped_fails("70,000", u16{7U}));
    BOOST_TEST(grouped_fails("-40,000", i16{7}));
    BOOST_TEST(grouped_fails("5,000,000,000", u32{7U}));
    BOOST_TEST(grouped_reads("1,000", u16{7U}, u16{1000U}));
}

// A number that 64 bits can hold is no stream failure for a bounded target with a smaller basis,
// so it throws the domain error even when exceptions() includes failbit
void test_failbit_exceptions()
{
    std::istringstream is {"70000"};
    is.exceptions(std::ios_base::failbit);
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
    catch (const std::ios_base::failure&)
    {
        threw = false;
    }

    BOOST_TEST(threw);
    BOOST_TEST(!is.fail());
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

        // A correctly grouped number past the underlying type is out of domain as well
        bounded_uint<0U, 1000U> f {std::uint16_t{5U}};
        BOOST_TEST(grouped_extract("70,000", f, failed));
        BOOST_TEST(!failed);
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

    test_grouped_out_of_domain();
    test_grouped_in_domain();
    test_wrongly_grouped();
    test_beyond_64_bits();
    test_64_bit_limit();
    test_grouped_non_bounded();
    test_failbit_exceptions();

    return boost::report_errors();
}
