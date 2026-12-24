// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-08 (S1): gcd and lcm call std::gcd and std::lcm outside their preconditions.
// Finding L04-F3-01; reproducer review/verdicts/L04-F3-01/min.cpp.
// Contract C.NUM.GCD.1, C.NUM.LCM.1 (Q-12 (a)): an operand equal to MIN is not a precondition, so
// a representable gcd is returned with no undefined behavior (and is a constant expression); an
// lcm that is not representable is reported, never returned. The report is std::overflow_error
// on every policy form (plan 2.3). This file does not compile until the gcd part is fixed.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <stdexcept>
#include <limits>

using namespace boost::safe_numbers;

// gcd(MIN, 6) is 2, which is representable; today the call is not a constant expression
static_assert(gcd(i32{std::numeric_limits<std::int32_t>::min()}, i32{6}) == i32{2});
static_assert(gcd(i8{std::int8_t{-128}}, i8{std::int8_t{6}}) == i8{std::int8_t{2}});

// The magnitude of MIN is representable in the unsigned domain, so these have a representable result
static_assert(gcd(i64{std::numeric_limits<std::int64_t>::min()}, i64{std::int64_t{6}}) == i64{std::int64_t{2}});
static_assert(gcd(i16{std::numeric_limits<std::int16_t>::min()}, i16{std::numeric_limits<std::int16_t>::min()} + i16{1}) == i16{1});
static_assert(gcd(i8{std::int8_t{-128}}, i8{std::int8_t{-64}}) == i8{std::int8_t{64}});
static_assert(gcd(i8{std::int8_t{-6}}, i8{std::int8_t{4}}) == i8{std::int8_t{2}});
static_assert(gcd(i8{std::int8_t{0}}, i8{std::int8_t{0}}) == i8{std::int8_t{0}});
static_assert(gcd(u32{0U}, u32{42U}) == u32{42U});
static_assert(gcd(sat_i32{std::numeric_limits<std::int32_t>::min()}, sat_i32{6}) == sat_i32{2});
static_assert(lcm(i8{std::int8_t{-4}}, i8{std::int8_t{6}}) == i8{std::int8_t{12}});
static_assert(lcm(i8{std::int8_t{-128}}, i8{std::int8_t{0}}) == i8{std::int8_t{0}});
static_assert(lcm(u32{4U}, u32{6U}) == u32{12U});
static_assert(gcd(i128{boost::int128::int128{std::numeric_limits<std::int64_t>::min()}}, i128{boost::int128::int128{6}}) == i128{boost::int128::int128{2}});
static_assert(gcd(u128{boost::int128::uint128{1U, 1U}}, u128{boost::int128::uint128{1U, 1U}}) == u128{boost::int128::uint128{1U, 1U}});

namespace {

// Reports whether f throws std::overflow_error
template <typename F>
auto reports_overflow(F f) -> bool
{
    try
    {
        static_cast<void>(f());
    }
    catch (const std::overflow_error&)
    {
        return true;
    }

    return false;
}

// Returns the fallback value and never throws: a handler is not consulted for gcd and lcm
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

} // namespace

int main()
{
    // lcm(65536, 65537) is 4295032832, which does not fit u32; today 65536 comes back
    BOOST_TEST(reports_overflow([]() { return lcm(u32{65536U}, u32{65537U}); }));

    // gcd(MIN, 0) and gcd(MIN, MIN) have the magnitude 2^(N-1), which does not fit the signed type
    BOOST_TEST(reports_overflow([]() { return gcd(i8{std::int8_t{-128}}, i8{std::int8_t{0}}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(i8{std::int8_t{-128}}, i8{std::int8_t{-128}}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(i16{std::numeric_limits<std::int16_t>::min()}, i16{0}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(i32{std::numeric_limits<std::int32_t>::min()}, i32{0}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(i64{std::numeric_limits<std::int64_t>::min()}, i64{std::numeric_limits<std::int64_t>::min()}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(i128{std::numeric_limits<boost::int128::int128>::min()}, i128{boost::int128::int128{0}}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(i128{std::numeric_limits<boost::int128::int128>::min()}, i128{std::numeric_limits<boost::int128::int128>::min()}); }));

    // An lcm product that overflows, for every width
    BOOST_TEST(reports_overflow([]() { return lcm(u8{std::uint8_t{200U}}, u8{std::uint8_t{201U}}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(u16{std::uint16_t{65535U}}, u16{std::uint16_t{65534U}}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(u64{std::numeric_limits<std::uint64_t>::max()}, u64{std::numeric_limits<std::uint64_t>::max() - 1U}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(u128{std::numeric_limits<boost::int128::uint128>::max()}, u128{std::numeric_limits<boost::int128::uint128>::max() - 1U}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(i8{std::int8_t{100}}, i8{std::int8_t{99}}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(i8{std::int8_t{-128}}, i8{std::int8_t{1}}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(i32{std::numeric_limits<std::int32_t>::min()}, i32{std::numeric_limits<std::int32_t>::min()}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(i64{std::numeric_limits<std::int64_t>::max()}, i64{std::numeric_limits<std::int64_t>::max() - 1}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(i128{std::numeric_limits<boost::int128::int128>::max()}, i128{std::numeric_limits<boost::int128::int128>::max() - 1}); }));

    // The error is std::overflow_error on every policy form, never a saturated value or a handler call
    BOOST_TEST(reports_overflow([]() { return lcm(sat_u32{65536U}, sat_u32{65537U}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(sat_i8{std::int8_t{-128}}, sat_i8{std::int8_t{0}}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(strict_u32{65536U}, strict_u32{65537U}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(strict_i8{std::int8_t{-128}}, strict_i8{std::int8_t{0}}); }));
    BOOST_TEST(reports_overflow([]() { return lcm(basic_u32<wrapping_handler>{65536U}, basic_u32<wrapping_handler>{65537U}); }));
    BOOST_TEST(reports_overflow([]() { return gcd(basic_i8<wrapping_handler>{std::int8_t{-128}}, basic_i8<wrapping_handler>{std::int8_t{0}}); }));

    // Results that fit are returned, including at the edge
    BOOST_TEST_EQ(gcd(i8{std::int8_t{-128}}, i8{std::int8_t{6}}), i8{std::int8_t{2}});
    BOOST_TEST_EQ(gcd(i8{std::int8_t{-128}}, i8{std::int8_t{-64}}), i8{std::int8_t{64}});
    BOOST_TEST_EQ(lcm(i8{std::int8_t{-64}}, i8{std::int8_t{-1}}), i8{std::int8_t{64}});
    BOOST_TEST_EQ(lcm(i8{std::int8_t{127}}, i8{std::int8_t{1}}), i8{std::int8_t{127}});
    BOOST_TEST_EQ(lcm(i8{std::int8_t{-128}}, i8{std::int8_t{0}}), i8{std::int8_t{0}});
    BOOST_TEST_EQ(lcm(u8{std::uint8_t{15U}}, u8{std::uint8_t{17U}}), u8{std::uint8_t{255U}});
    BOOST_TEST_EQ(lcm(u32{65535U}, u32{65537U}), u32{4294967295U});
    BOOST_TEST_EQ(gcd(sat_i32{std::numeric_limits<std::int32_t>::min()}, sat_i32{6}), sat_i32{2});
    BOOST_TEST_EQ(gcd(i128{std::numeric_limits<boost::int128::int128>::min()}, i128{boost::int128::int128{6}}), i128{boost::int128::int128{2}});

    return boost::report_errors();
}
