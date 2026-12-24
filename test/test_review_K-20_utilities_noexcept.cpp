// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-20 (S2): abs_diff, div_ceil and next_multiple_of are noexcept but call throwing
// operators. Finding L05-F2-05 (also L06-F3-05, second table); reproducer
// review/verdicts/L05-F2-05/min.cpp.
// Contract C.UTIL.DIVCEIL.1 (a), C.UTIL.ABSDIFF.1 (Q-11): the type's error (here the exception of
// the default throwing policy) reaches the caller instead of std::terminate. The exception type is
// the one the type's own operator throws: std::domain_error for a zero divisor and
// std::overflow_error for an overflow. Today the noexcept checks fail and the first throwing call
// terminates the process.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

namespace {

using b0 = bounded_uint<0U, 100U>;
using b10 = bounded_uint<10U, 100U>;
using bi128 = bounded_int<-128, 127>;

// Reports whether f throws std::domain_error (the error of the bounded operators and constructor)
template <typename F>
auto throws_domain_error(F f) -> bool
{
    try
    {
        static_cast<void>(f());
    }
    catch (const std::domain_error&)
    {
        return true;
    }

    return false;
}

// Counts the calls and returns the fallback value, so a pass-through handler shows how often an error is reported
int handler_calls {0};

struct counting_handler
{
    template <typename T>
    auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        ++handler_calls;
        return value;
    }
};

} // namespace

int main()
{
    BOOST_TEST(!noexcept(div_ceil(u32{1U}, u32{1U})));
    BOOST_TEST(!noexcept(next_multiple_of(u32{1U}, u32{1U})));
    BOOST_TEST(!noexcept(abs_diff(i32{1}, i32{1})));
    BOOST_TEST(!noexcept(abs_diff(u32{1U}, u32{1U})));
    BOOST_TEST(!noexcept(div_ceil(i32{1}, i32{1})));
    BOOST_TEST(!noexcept(next_multiple_of(sat_u8{std::uint8_t{1U}}, sat_u8{std::uint8_t{1U}})));

    BOOST_TEST_THROWS(static_cast<void>(div_ceil(u32{10U}, u32{0U})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(next_multiple_of(u32{10U}, u32{0U})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(next_multiple_of(u8{std::uint8_t{250U}}, u8{std::uint8_t{100U}})), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(abs_diff(i32{std::numeric_limits<std::int32_t>::max()}, i32{-1})), std::overflow_error);

    // The saturating types still throw on a zero divisor, as their operators do
    BOOST_TEST_THROWS(static_cast<void>(div_ceil(sat_u32{10U}, sat_u32{0U})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(next_multiple_of(sat_i32{10}, sat_i32{0})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(div_ceil(i32{std::numeric_limits<std::int32_t>::min()}, i32{-1})), std::overflow_error);

    // A saturating overflow is not an error, so the result is the saturated value
    BOOST_TEST_EQ(next_multiple_of(sat_u8{std::uint8_t{250U}}, sat_u8{std::uint8_t{100U}}), sat_u8{std::uint8_t{255U}});
    BOOST_TEST_EQ(abs_diff(sat_i32{std::numeric_limits<std::int32_t>::max()}, sat_i32{-1}), sat_i32{std::numeric_limits<std::int32_t>::max()});

    // The bounded types report a zero divisor and an out of domain result through their own errors
    BOOST_TEST(throws_domain_error([]() { return div_ceil(b0{std::uint8_t{7U}}, b0{std::uint8_t{0U}}); }));
    BOOST_TEST(throws_domain_error([]() { return next_multiple_of(b0{std::uint8_t{7U}}, b0{std::uint8_t{0U}}); }));
    BOOST_TEST(throws_domain_error([]() { return div_ceil(b10{std::uint8_t{10U}}, b10{std::uint8_t{100U}}); }));
    BOOST_TEST(throws_domain_error([]() { return next_multiple_of(b10{std::uint8_t{95U}}, b10{std::uint8_t{30U}}); }));
    // The operand is built beforehand: its constructor is not noexcept either
    const b10 ten {std::uint8_t{10U}};
    BOOST_TEST(!noexcept(div_ceil(ten, ten)));

    // next_multiple_of(MIN, -1) is MIN (every value is a multiple of -1); div_ceil(MIN, -1) still reports
    BOOST_TEST_EQ(next_multiple_of(sat_i32{std::numeric_limits<std::int32_t>::min()}, sat_i32{-1}), sat_i32{std::numeric_limits<std::int32_t>::min()});
    BOOST_TEST_EQ(next_multiple_of(i32{std::numeric_limits<std::int32_t>::min()}, i32{-1}), i32{std::numeric_limits<std::int32_t>::min()});
    BOOST_TEST_EQ(next_multiple_of(strict_i32{std::numeric_limits<std::int32_t>::min()}, strict_i32{-1}), strict_i32{std::numeric_limits<std::int32_t>::min()});
    BOOST_TEST_EQ(next_multiple_of(bi128{-128}, bi128{-1}), bi128{-128});
    BOOST_TEST_EQ(div_ceil(sat_i32{std::numeric_limits<std::int32_t>::min()}, sat_i32{-1}), sat_i32{std::numeric_limits<std::int32_t>::max()});
    BOOST_TEST_THROWS(static_cast<void>(div_ceil(bi128{-128}, bi128{-1})), std::overflow_error);

    // A handler form reports an error input exactly once, with the division's arguments
    handler_calls = 0;
    BOOST_TEST_EQ(div_ceil(basic_u32<counting_handler>{5U}, basic_u32<counting_handler>{0U}), basic_u32<counting_handler>{5U});
    BOOST_TEST_EQ(handler_calls, 1);

    handler_calls = 0;
    BOOST_TEST_EQ(div_ceil(basic_i32<counting_handler>{std::numeric_limits<std::int32_t>::max()}, basic_i32<counting_handler>{0}),
                  basic_i32<counting_handler>{std::numeric_limits<std::int32_t>::max()});
    BOOST_TEST_EQ(handler_calls, 1);

    handler_calls = 0;
    static_cast<void>(div_ceil(basic_i32<counting_handler>{std::numeric_limits<std::int32_t>::min()}, basic_i32<counting_handler>{-1}));
    BOOST_TEST_EQ(handler_calls, 1);

    handler_calls = 0;
    static_cast<void>(next_multiple_of(basic_i32<counting_handler>{10}, basic_i32<counting_handler>{0}));
    BOOST_TEST_EQ(handler_calls, 1);

    return boost::report_errors();
}
