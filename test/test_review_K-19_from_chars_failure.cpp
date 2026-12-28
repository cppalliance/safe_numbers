// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-19 (S2): the from_chars wrappers assign value = T{result} unconditionally.
// Findings HX-02, L01-F1-06, L01-F2-01; reproducers review/verdicts/HX-02/min.cpp,
// review/verdicts/L01-F1-06/min.cpp, review/verdicts/L01-F2-01/min.cpp.
// Contract C.CHARCONV.FROM.3 (Q-06): on failure the value is left unmodified, as with
// std::from_chars; C.CHARCONV.FROM.4: a bounded target reports invalid_argument or
// result_out_of_range through ec and does not throw. A NaN into a bounded float is
// invalid_argument (it is not a number), while an infinity is result_out_of_range.
// Note: test/test_unsigned_bounded_charconv.cpp and test/test_signed_bounded_charconv.cpp
// asserted the throw before the fix and now expect result_out_of_range.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/core/lightweight_test.hpp>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <system_error>

using namespace boost::safe_numbers;

// Parses text into v; returns true when std::domain_error escaped
template <typename T, typename... Args>
auto parse_threw(const char* text, T& v, std::errc& ec, const Args... args) -> bool
{
    try
    {
        ec = boost::charconv::from_chars(text, text + std::strlen(text), v, args...).ec;
    }
    catch (const std::domain_error&)
    {
        return true;
    }

    return false;
}

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

// A NaN is invalid input for a bounded float: no throw, value unmodified, ptr as Charconv returns it
template <typename Raw, typename Bits, typename T>
void check_bounded_nan(const char* text, const boost::charconv::chars_format fmt, T v)
{
    const auto before {std::bit_cast<Bits>(v)};

    Raw raw {};
    const auto expected {boost::charconv::from_chars(text, text + std::strlen(text), raw, fmt)};

    try
    {
        const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v, fmt)};
        BOOST_TEST(r.ec == std::errc::invalid_argument);
        BOOST_TEST(r.ptr == expected.ptr);
    }
    catch (const std::domain_error&)
    {
        BOOST_ERROR("from_chars threw on a NaN");
    }

    BOOST_TEST_EQ(std::bit_cast<Bits>(v), before);
}

template <typename Raw, typename Bits, typename T>
void check_bounded_nan_spellings(const T v)
{
    using boost::charconv::chars_format;

    for (const char* text : {"nan", "-nan", "NaN", "nan(ind)", "-nan(snan)", "+nan"})
    {
        check_bounded_nan<Raw, Bits>(text, chars_format::general, v);
    }

    // The hex parser is a different one in Charconv
    for (const char* text : {"nan", "-nan", "nan(snan)"})
    {
        check_bounded_nan<Raw, Bits>(text, chars_format::hex, v);
    }
}

// An infinity is a number outside the domain
template <typename Bits, typename T>
void check_bounded_inf(T v)
{
    const auto before {std::bit_cast<Bits>(v)};

    for (const char* text : {"inf", "-inf"})
    {
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw(text, v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(std::bit_cast<Bits>(v), before);
    }
}

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

int main()
{
    // Integer: a failed parse leaves the value unmodified
    {
        u32 v {42U};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("abc", v, ec));
        BOOST_TEST(ec == std::errc::invalid_argument);
        BOOST_TEST_EQ(v, u32{42U});
    }
    {
        u8 v {std::uint8_t{42U}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("300", v, ec));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(v, u8{std::uint8_t{42U}});
    }

    // Float: a failed parse leaves the value unmodified
    {
        f64 v {7.5};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("abc", v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc::invalid_argument);
        BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(v)), std::bit_cast<std::uint64_t>(7.5));
    }

    // Bounded: no exception, the error goes through ec, the value is unmodified
    {
        bounded_uint<10U, 20U> v {std::uint8_t{12U}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("abc", v, ec));
        BOOST_TEST(ec == std::errc::invalid_argument);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(v)), 12U);
    }
    {
        bounded_uint<0U, 100U> v {std::uint8_t{50U}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("200", v, ec));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(v)), 50U);
    }

    // Float: a parsed value outside the basis range leaves the value unmodified
    {
        f32 v {7.5F};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("1e60", v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(std::bit_cast<std::uint32_t>(static_cast<float>(v)), std::bit_cast<std::uint32_t>(7.5F));
    }

    // Success still assigns, for every kind of target
    {
        u32 v {42U};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("17", v, ec));
        BOOST_TEST(ec == std::errc{});
        BOOST_TEST_EQ(v, u32{17U});
    }
    {
        f64 v {7.5};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("2.5", v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc{});
        BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(v)), std::bit_cast<std::uint64_t>(2.5));
    }
    {
        bounded_uint<0U, 100U> v {std::uint8_t{50U}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("100", v, ec));
        BOOST_TEST(ec == std::errc{});
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(v)), 100U);
    }

    // Bounded below the minimum, and the signed bounded type
    {
        bounded_uint<10U, 20U> v {std::uint8_t{12U}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("9", v, ec));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(v)), 12U);
    }
    {
        bounded_int<-50, 50> v {std::int8_t{7}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("-51", v, ec));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(static_cast<int>(static_cast<std::int8_t>(v)), 7);
    }
    {
        bounded_int<-50, 50> v {std::int8_t{7}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("abc", v, ec));
        BOOST_TEST(ec == std::errc::invalid_argument);
        BOOST_TEST_EQ(static_cast<int>(static_cast<std::int8_t>(v)), 7);
    }

    // 128-bit targets
    {
        u128 v {boost::int128::uint128{42U}};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("abc", v, ec));
        BOOST_TEST(ec == std::errc::invalid_argument);
        BOOST_TEST_EQ(v, u128{boost::int128::uint128{42U}});
    }

    // Unbounded floats still accept a NaN
    for (const char* text : {"nan", "-nan", "nan(ind)"})
    {
        f32 v {7.5F};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw(text, v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc{});
        BOOST_TEST(std::isnan(static_cast<float>(v)));

        f64 w {7.5};
        BOOST_TEST(!parse_threw(text, w, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc{});
        BOOST_TEST(std::isnan(static_cast<double>(w)));
    }

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    // Bounded float: a NaN reports invalid_argument, an infinity result_out_of_range
    check_bounded_nan_spellings<float, std::uint32_t>(bounded_float<0.0F, 10.0F>{2.5F});
    check_bounded_nan_spellings<double, std::uint64_t>(bounded_float<0.0, 10.0>{2.5});
    check_bounded_inf<std::uint32_t>(bounded_float<0.0F, 10.0F>{2.5F});
    check_bounded_inf<std::uint64_t>(bounded_float<0.0, 10.0>{2.5});

    // Bounded float: out of domain reports result_out_of_range, no throw, value unmodified
    {
        bounded_float<0.0, 10.0> v {2.5};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("11.5", v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc::result_out_of_range);
        BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(v)), std::bit_cast<std::uint64_t>(2.5));
    }
    {
        bounded_float<0.0, 10.0> v {2.5};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("abc", v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc::invalid_argument);
        BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(v)), std::bit_cast<std::uint64_t>(2.5));
    }
    {
        bounded_float<0.0, 10.0> v {2.5};
        auto ec {std::errc{}};
        BOOST_TEST(!parse_threw("7.25", v, ec, boost::charconv::chars_format::general));
        BOOST_TEST(ec == std::errc{});
        BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(v)), std::bit_cast<std::uint64_t>(7.25));
    }
#endif

    return boost::report_errors();
}
