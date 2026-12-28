// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-04 (S1): a number too large for the underlying float or double is outside the domain of
// a bounded_float, so extraction throws std::domain_error instead of setting the fail bit. The fail
// bit stays when the bound on that side is infinite or when the locale groups digits.

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/core/lightweight_test.hpp>

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

#include <boost/safe_numbers.hpp>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

constexpr auto float_max {std::numeric_limits<float>::max()};
constexpr auto double_max {std::numeric_limits<double>::max()};
constexpr auto float_inf {std::numeric_limits<float>::infinity()};
constexpr auto double_inf {std::numeric_limits<double>::infinity()};

// A numpunct that groups digits by three with ','
template <typename charT>
struct grouping_punct : std::numpunct<charT>
{
    charT do_thousands_sep() const override { return static_cast<charT>(','); }
    std::string do_grouping() const override { return "\3"; }
};

// What one extraction did
enum class outcome
{
    stored,
    threw_domain_error,
    failed,
    other
};

// Extracts text into v. A throw that left the fail bit set, or a throw or fail bit that changed
// the target, is reported as other
template <typename charT, typename T>
auto extract(const charT* text, T& v, const bool grouped) -> outcome
{
    std::basic_istringstream<charT> is {text};

    if (grouped)
    {
        is.imbue(std::locale {is.getloc(), new grouping_punct<charT>});
    }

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
auto throws_domain(const charT* text, T v, const bool grouped = false) -> bool
{
    return extract(text, v, grouped) == outcome::threw_domain_error;
}

template <typename charT, typename T>
auto fails(const charT* text, T v, const bool grouped = false) -> bool
{
    return extract(text, v, grouped) == outcome::failed;
}

template <typename charT, typename T>
auto reads(const charT* text, T v, const T expected, const bool grouped = false) -> bool
{
    return extract(text, v, grouped) == outcome::stored && v == expected;
}

// Whether a number too small for the type sets the fail bit depends on the standard library
template <typename charT, typename T>
auto stores_or_fails(const charT* text, T v) -> bool
{
    const auto result {extract(text, v, false)};
    return result == outcome::stored || result == outcome::failed;
}

void test_float_overflow()
{
    using percent = bounded_float<0.0F, 100.0F>;
    using symmetric = bounded_float<-100.0F, 100.0F>;
    const percent p {f32{5.0F}};
    const symmetric s {f32{5.0F}};

    // Controls: values the underlying type holds
    BOOST_TEST(reads("50", p, percent{f32{50.0F}}));
    BOOST_TEST(throws_domain("150", p));
    BOOST_TEST(throws_domain("-1", p));

    BOOST_TEST(throws_domain("1e39", p));
    BOOST_TEST(throws_domain("-1e39", p));
    BOOST_TEST(throws_domain("1e400", s));
    BOOST_TEST(throws_domain("-1e400", s));
    BOOST_TEST(throws_domain("1e99999999999999999999", s));
    BOOST_TEST(throws_domain("340282356779733661637539395458142568448", s));

    BOOST_TEST(throws_domain(L"1e39", p));
    BOOST_TEST(throws_domain(L"-1e39", s));
}

void test_double_overflow()
{
    using percent = bounded_float<0.0, 100.0>;
    using symmetric = bounded_float<-100.0, 100.0>;
    const percent p {f64{5.0}};
    const symmetric s {f64{5.0}};

    // Controls: 1e39 is a finite double
    BOOST_TEST(reads("50", p, percent{f64{50.0}}));
    BOOST_TEST(throws_domain("150", p));
    BOOST_TEST(throws_domain("1e39", p));

    BOOST_TEST(throws_domain("1e400", p));
    BOOST_TEST(throws_domain("-1e400", p));
    BOOST_TEST(throws_domain("1e400", s));
    BOOST_TEST(throws_domain("-1e400", s));
    BOOST_TEST(throws_domain("1.7976931348623159e308", s));
    BOOST_TEST(throws_domain("-1.7976931348623159e308", s));
    BOOST_TEST(throws_domain(L"1e400", p));
    BOOST_TEST(throws_domain(L"-1e400", s));
}

// The largest finite value, and text that rounds to it, are in the domain of a bound at the limit
void test_bound_at_the_limit()
{
    using full_float = bounded_float<-float_max, float_max>;
    using full_double = bounded_float<-double_max, double_max>;
    const full_float f {f32{5.0F}};
    const full_double d {f64{5.0}};
    const full_float largest_float {f32{float_max}};
    const full_float smallest_float {f32{-float_max}};
    const full_double largest_double {f64{double_max}};
    const full_double smallest_double {f64{-double_max}};

    BOOST_TEST(reads("340282346638528859811704183484516925440", f, largest_float));
    BOOST_TEST(reads("-340282346638528859811704183484516925440", f, smallest_float));
    BOOST_TEST(reads("3.4028235677e38", f, largest_float));
    BOOST_TEST(reads("-3.4028235677e38", f, smallest_float));
    BOOST_TEST(throws_domain("3.4028235678e38", f));
    BOOST_TEST(throws_domain("-3.4028235678e38", f));

    BOOST_TEST(reads("1.7976931348623157e308", d, largest_double));
    BOOST_TEST(reads("-1.7976931348623157e308", d, smallest_double));
    BOOST_TEST(reads("1.7976931348623158e308", d, largest_double));
    BOOST_TEST(reads("-1.7976931348623158e308", d, smallest_double));
    BOOST_TEST(throws_domain("1.7976931348623159e308", d));
    BOOST_TEST(throws_domain("-1.7976931348623159e308", d));
}

// Past the limit on the side of an infinite bound the number is in the domain but has no value
void test_infinite_bounds()
{
    const bounded_float<0.0F, float_inf> up_f {f32{5.0F}};
    const bounded_float<-float_inf, 0.0F> down_f {f32{-5.0F}};
    const bounded_float<-float_inf, float_inf> all_f {f32{5.0F}};
    const bounded_float<0.0, double_inf> up_d {f64{5.0}};
    const bounded_float<-double_inf, 0.0> down_d {f64{-5.0}};
    const bounded_float<-double_inf, double_inf> all_d {f64{5.0}};

    BOOST_TEST(fails("1e39", up_f));
    BOOST_TEST(throws_domain("-1e39", up_f));
    BOOST_TEST(fails("-1e39", down_f));
    BOOST_TEST(throws_domain("1e39", down_f));
    BOOST_TEST(fails("1e39", all_f));
    BOOST_TEST(fails("-1e39", all_f));
    BOOST_TEST(fails(L"1e39", up_f));
    BOOST_TEST(throws_domain(L"1e39", down_f));

    BOOST_TEST(fails("1e400", up_d));
    BOOST_TEST(throws_domain("-1e400", up_d));
    BOOST_TEST(fails("-1e400", down_d));
    BOOST_TEST(throws_domain("1e400", down_d));
    BOOST_TEST(fails("1e400", all_d));
    BOOST_TEST(fails("-1e400", all_d));
}

// Underflow is not overflow: nothing is thrown for a value the domain contains
void test_underflow()
{
    const bounded_float<-100.0F, 100.0F> f {f32{5.0F}};
    const bounded_float<-100.0, 100.0> d {f64{5.0}};

    BOOST_TEST(stores_or_fails("1e-40", f));
    BOOST_TEST(stores_or_fails("-1e-40", f));
    BOOST_TEST(stores_or_fails("1e-46", f));
    BOOST_TEST(stores_or_fails("-1e-400", f));
    BOOST_TEST(stores_or_fails(L"1e-40", f));
    BOOST_TEST(stores_or_fails("1e-310", d));
    BOOST_TEST(stores_or_fails("4.9e-324", d));
    BOOST_TEST(stores_or_fails("1e-400", d));
    BOOST_TEST(stores_or_fails("-1e-400", d));
}

// A domain without 0: an underflowing number is outside it. Where the value survives, every library
// throws. Text that rounds to 0 is reported by libstdc++ as a success and by the others as a failure
// that can not be told from invalid text
void test_underflow_outside_domain()
{
    const bounded_float<10.0F, 100.0F> above_f {f32{50.0F}};
    const bounded_float<-100.0F, -10.0F> below_f {f32{-50.0F}};
    const bounded_float<10.0F, float_inf> open_f {f32{50.0F}};
    const bounded_float<10.0, 100.0> above_d {f64{50.0}};
    const bounded_float<-100.0, -10.0> below_d {f64{-50.0}};
    const bounded_float<0.0F, 100.0F> from_zero {f32{50.0F}};

    BOOST_TEST(throws_domain("1e-40", above_f));
    BOOST_TEST(throws_domain("-1e-40", above_f));
    BOOST_TEST(throws_domain("1e-40", below_f));
    BOOST_TEST(throws_domain("-1e-40", below_f));
    BOOST_TEST(throws_domain("1e-40", open_f));
    BOOST_TEST(throws_domain(L"1e-40", above_f));
    BOOST_TEST(throws_domain("1e-310", above_d));
    BOOST_TEST(throws_domain("-1e-310", above_d));
    BOOST_TEST(throws_domain("4.9e-324", below_d));
    BOOST_TEST(throws_domain("-4.9e-324", below_d));
    BOOST_TEST(throws_domain(L"-1e-310", below_d));
    BOOST_TEST(throws_domain("-1e-40", from_zero));

#ifdef __GLIBCXX__
    BOOST_TEST(throws_domain("1e-46", above_f));
    BOOST_TEST(throws_domain("-1e-46", below_f));
    BOOST_TEST(throws_domain("1e-400", above_d));
    BOOST_TEST(throws_domain("-1e-400", below_d));
#else
    BOOST_TEST(fails("1e-46", above_f));
    BOOST_TEST(fails("-1e-46", below_f));
    BOOST_TEST(fails("1e-400", above_d));
    BOOST_TEST(fails("-1e-400", below_d));
#endif

    // Wrong grouping also leaves a value, so only a library that reports success throws
#ifdef _LIBCPP_VERSION
    BOOST_TEST(fails("1e-40", above_f, true));
#else
    BOOST_TEST(throws_domain("1e-40", above_f, true));
#endif
    BOOST_TEST(fails("1,00", above_f, true));
}

void test_invalid_text()
{
    const bounded_float<10.0F, 100.0F> f {f32{50.0F}};
    const bounded_float<10.0, 100.0> d {f64{50.0}};

    for (const auto text : {"abc", "", "-", "1e", ".e1", "inf", "-inf", "infinity", "nan"})
    {
        BOOST_TEST(fails(text, f));
        BOOST_TEST(fails(text, d));
    }

    BOOST_TEST(fails(L"abc", f));
    BOOST_TEST(fails(L"inf", d));
}

// A wrongly grouped number can not be told from one too large, so the fail bit stays
void test_grouping_locale()
{
    const bounded_float<0.0F, 100.0F> f {f32{5.0F}};
    const bounded_float<0.0, 100.0> d {f64{5.0}};

    BOOST_TEST(reads("50", f, bounded_float<0.0F, 100.0F>{f32{50.0F}}, true));
    BOOST_TEST(throws_domain("1,000", f, true));
    BOOST_TEST(throws_domain("1,000", d, true));
    BOOST_TEST(fails("1,00", f, true));
    BOOST_TEST(fails("1e39", f, true));
    BOOST_TEST(fails("-1e39", f, true));
    BOOST_TEST(fails("1,00e39", f, true));
    BOOST_TEST(fails("1e400", d, true));
    BOOST_TEST(fails("-1e400", d, true));
    BOOST_TEST(fails(L"1e39", f, true));
    BOOST_TEST(fails(L"-1e400", d, true));
}

// The throw leaves the stream usable for the next number
void test_next_read()
{
    std::istringstream is {"1e39 42"};
    bounded_float<0.0F, 100.0F> v {f32{5.0F}};

    BOOST_TEST_THROWS((is >> v), std::domain_error);
    BOOST_TEST(is.good());
    is >> v;
    BOOST_TEST(!is.fail());
    BOOST_TEST((v == bounded_float<0.0F, 100.0F>{f32{42.0F}}));
}

// With failbit in exceptions() the standard extractor throws before the domain can be checked
void test_failbit_exceptions()
{
    std::istringstream is {"1e39"};
    is.exceptions(std::ios_base::failbit);
    bounded_float<0.0F, 100.0F> v {f32{5.0F}};

    BOOST_TEST_THROWS((is >> v), std::ios_base::failure);
    BOOST_TEST((v == bounded_float<0.0F, 100.0F>{f32{5.0F}}));
}

// The types without bounds keep the fail bit
void test_unbounded()
{
    BOOST_TEST(fails("1e39", f32{5.0F}));
    BOOST_TEST(fails("-1e39", f32{5.0F}));
    BOOST_TEST(fails("1e400", f64{5.0}));
    BOOST_TEST(fails("-1e400", f64{5.0}));
}

int main()
{
    test_float_overflow();
    test_double_overflow();
    test_bound_at_the_limit();
    test_infinite_bounds();
    test_underflow();
    test_underflow_outside_domain();
    test_invalid_text();
    test_grouping_locale();
    test_next_read();
    test_failbit_exceptions();
    test_unbounded();

    return boost::report_errors();
}

#else // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

int main()
{
    return 0;
}

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
