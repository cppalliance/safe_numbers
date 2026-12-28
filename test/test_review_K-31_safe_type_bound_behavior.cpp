// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-31 (S3): the safe integer types are valid bounds. Finding L06-F1-01.
// Contract C.BOUNDED.BOUNDTYPES.1 (Q-15). GCC 11 and 12 report the type of a class type template
// argument as const, so the bound concepts have to see through const.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/functional.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <version>

// limits and charconv bring in the float types, which need std::bit_cast
#ifdef __cpp_lib_bit_cast
#  include <boost/safe_numbers/limits.hpp>
#  include <boost/safe_numbers/charconv.hpp>
#  include <limits>
#endif

#ifdef __cpp_lib_format
#  include <boost/safe_numbers/format.hpp>
#  include <format>
#endif

using namespace boost::safe_numbers;
namespace int128 = boost::int128;

// The basis types are structural and nothing else about their layout changes
template <typename Safe>
consteval auto check_layout() -> bool
{
    static_assert(std::is_trivially_copyable_v<Safe>);
    static_assert(std::is_standard_layout_v<Safe>);
    static_assert(sizeof(Safe) == sizeof(typename Safe::basis_type));
    static_assert(alignof(Safe) == alignof(typename Safe::basis_type));

    return true;
}

static_assert(check_layout<u8>() && check_layout<u16>() && check_layout<u32>() && check_layout<u64>() && check_layout<u128>());
static_assert(check_layout<i8>() && check_layout<i16>() && check_layout<i32>() && check_layout<i64>() && check_layout<i128>());

// ------------------------------
// Each of the ten types as a bound, written with an int
// ------------------------------

using by_u8 = bounded_uint<u8{0}, u8{100}>;
using by_u16 = bounded_uint<u16{0}, u16{1000}>;
using by_u32 = bounded_uint<u32{0}, u32{100000}>;
using by_u64 = bounded_uint<u64{0}, u64{UINT64_C(10000000000)}>;
using by_u128 = bounded_uint<u128{0}, u128{int128::uint128{1U, 0U}}>;
using by_i8 = bounded_int<i8{-100}, i8{100}>;
using by_i16 = bounded_int<i16{-1000}, i16{1000}>;
using by_i32 = bounded_int<i32{-100000}, i32{100000}>;
using by_i64 = bounded_int<i64{INT64_C(-10000000000)}, i64{INT64_C(10000000000)}>;
using by_i128 = bounded_int<i128{int128::int128{-1}}, i128{int128::int128{1, 0U}}>;

// The basis follows the value of the bounds, not their type
static_assert(std::is_same_v<by_u8::basis_type, u8>);
static_assert(std::is_same_v<by_u16::basis_type, u16>);
static_assert(std::is_same_v<by_u32::basis_type, u32>);
static_assert(std::is_same_v<by_u64::basis_type, u64>);
static_assert(std::is_same_v<by_u128::basis_type, u128>);
static_assert(std::is_same_v<by_i8::basis_type, i8>);
static_assert(std::is_same_v<by_i16::basis_type, i16>);
static_assert(std::is_same_v<by_i32::basis_type, i32>);
static_assert(std::is_same_v<by_i64::basis_type, i64>);
static_assert(std::is_same_v<by_i128::basis_type, i128>);
static_assert(std::is_same_v<bounded_uint<u64{0}, u64{100}>::basis_type, u8>);
static_assert(std::is_same_v<bounded_int<i64{-5}, i64{5}>::basis_type, i8>);

// Mixed safe and builtin bounds
using mixed_first = bounded_uint<u8{0}, 100U>;
using mixed_second = bounded_uint<0U, u16{1000}>;
using mixed_signed = bounded_int<-5, i8{5}>;

static_assert(std::is_same_v<mixed_first::basis_type, u8>);
static_assert(std::is_same_v<mixed_second::basis_type, u16>);
static_assert(std::is_same_v<mixed_signed::basis_type, i8>);

// Equal values spelled differently name one type
static_assert(std::is_same_v<by_u8, bounded_uint<u8{std::uint8_t{0}}, u8{std::uint8_t{100}}>>);

template <typename Bounded, typename Value>
void check_range(const Value lo, const Value hi, const Value below, const Value above)
{
    using underlying = typename Bounded::basis_type::basis_type;

    BOOST_TEST(static_cast<underlying>(Bounded{static_cast<underlying>(lo)}) == static_cast<underlying>(lo));
    BOOST_TEST(static_cast<underlying>(Bounded{static_cast<underlying>(hi)}) == static_cast<underlying>(hi));

    if (below != lo)
    {
        BOOST_TEST_THROWS(static_cast<void>(Bounded{static_cast<underlying>(below)}), std::domain_error);
    }

    BOOST_TEST_THROWS(static_cast<void>(Bounded{static_cast<underlying>(above)}), std::domain_error);

    #ifdef __cpp_lib_bit_cast
    BOOST_TEST(static_cast<underlying>(std::numeric_limits<Bounded>::min()) == static_cast<underlying>(lo));
    BOOST_TEST(static_cast<underlying>(std::numeric_limits<Bounded>::max()) == static_cast<underlying>(hi));

    const Bounded value {static_cast<underlying>(hi)};
    char buffer[64] {};
    const auto written {boost::charconv::to_chars(buffer, buffer + sizeof(buffer), value)};
    BOOST_TEST(written.ec == std::errc{});

    Bounded read {static_cast<underlying>(lo)};
    const auto parsed {boost::charconv::from_chars(buffer, written.ptr, read)};
    BOOST_TEST(parsed.ec == std::errc{});
    BOOST_TEST(read == value);
    #endif

    const Bounded hashed {static_cast<underlying>(hi)};
    BOOST_TEST_EQ(std::hash<Bounded>{}(hashed), std::hash<Bounded>{}(Bounded{static_cast<underlying>(hi)}));

    #ifdef __cpp_lib_format
    BOOST_TEST(std::format("{}", hashed) == std::format("{}", static_cast<underlying>(hi)));
    #endif
}

int main()
{
    check_range<by_u8>(0U, 100U, 0U, 101U);
    check_range<by_u16>(0U, 1000U, 0U, 1001U);
    check_range<by_u32>(0U, 100000U, 0U, 100001U);
    check_range<by_u64>(UINT64_C(0), UINT64_C(10000000000), UINT64_C(0), UINT64_C(10000000001));
    check_range<by_u128>(int128::uint128{0U}, int128::uint128{1U, 0U}, int128::uint128{0U}, int128::uint128{1U, 1U});
    check_range<by_i8>(-100, 100, -101, 101);
    check_range<by_i16>(-1000, 1000, -1001, 1001);
    check_range<by_i32>(-100000, 100000, -100001, 100001);
    check_range<by_i64>(INT64_C(-10000000000), INT64_C(10000000000), INT64_C(-10000000001), INT64_C(10000000001));
    check_range<by_i128>(int128::int128{-1}, int128::int128{1, 0U}, int128::int128{-2}, int128::int128{1, 1U});
    check_range<mixed_first>(0U, 100U, 0U, 101U);
    check_range<mixed_second>(0U, 1000U, 0U, 1001U);
    check_range<mixed_signed>(-5, 5, -6, 6);

    return boost::report_errors();
}
