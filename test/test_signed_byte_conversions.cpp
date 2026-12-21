// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Byte conversions of every signed type, i128 included: the bytes are those of the two's
// complement value in the named order, at run time and in constant evaluation.

#include <boost/core/lightweight_test.hpp>

#ifdef BOOST_SAFE_NUMBERS_BUILD_MODULE

import boost.safe_numbers;

#else

#include <boost/safe_numbers/byte_conversions.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <span>
#include <stdexcept>

#endif

using namespace boost::safe_numbers;

// Byte i of the two's complement pattern of value, where byte 0 is the least significant one
template <typename T>
constexpr auto pattern_byte(const T value, const std::size_t i) -> std::byte
{
    using underlying = detail::underlying_type_t<T>;

    const auto bits {static_cast<boost::int128::uint128>(static_cast<underlying>(value))};

    return static_cast<std::byte>(static_cast<std::uint8_t>(bits >> static_cast<int>(8U * i)));
}

// True when every byte conversion of value gives the expected bytes and converts them back
template <typename T>
constexpr auto conversions_match(const T value) -> bool
{
    constexpr auto size {sizeof(T)};
    constexpr auto is_little {std::endian::native == std::endian::little};
    using bytes_type = std::array<std::byte, size>;

    bytes_type little {};
    bytes_type big {};
    for (std::size_t i {}; i < size; ++i)
    {
        little[i] = pattern_byte(value, i);
        big[size - 1U - i] = pattern_byte(value, i);
    }

    const std::span<const std::byte, size> little_span {little};
    const std::span<const std::byte, size> big_span {big};

    return to_le_bytes(value) == little &&
           to_be_bytes(value) == big &&
           to_ne_bytes(value) == (is_little ? little : big) &&
           from_le_bytes<T>(little_span) == value &&
           from_be_bytes<T>(big_span) == value &&
           from_ne_bytes<T>(is_little ? little_span : big_span) == value &&
           std::bit_cast<bytes_type>(to_le(value)) == little &&
           std::bit_cast<bytes_type>(to_be(value)) == big &&
           from_le(to_le(value)) == value &&
           from_be(to_be(value)) == value;
}

// The low bytes of 0x0102...0F10, so that every byte of every width differs
template <typename T>
constexpr auto counting_value() -> T
{
    using underlying = detail::underlying_type_t<T>;

    const boost::int128::uint128 bits {std::uint64_t{0x0102030405060708U}, std::uint64_t{0x090A0B0C0D0E0F10U}};

    return T{static_cast<underlying>(bits)};
}

// The same bytes with every bit flipped, which is a negative value
template <typename T>
constexpr auto flipped_counting_value() -> T
{
    using underlying = detail::underlying_type_t<T>;

    const boost::int128::uint128 bits {std::uint64_t{0xFEFDFCFBFAF9F8F7U}, std::uint64_t{0xF6F5F4F3F2F1F0EFU}};

    return T{static_cast<underlying>(bits)};
}

template <typename T>
constexpr auto small_value(const int value) -> T
{
    using underlying = detail::underlying_type_t<T>;

    return T{static_cast<underlying>(value)};
}

template <typename T>
constexpr auto edge_values_match() -> bool
{
    using underlying = detail::underlying_type_t<T>;

    constexpr auto min_value {std::numeric_limits<underlying>::min()};
    constexpr auto max_value {std::numeric_limits<underlying>::max()};

    return conversions_match(T{min_value}) &&
           conversions_match(T{max_value}) &&
           conversions_match(small_value<T>(-2)) &&
           conversions_match(small_value<T>(-1)) &&
           conversions_match(small_value<T>(0)) &&
           conversions_match(small_value<T>(1)) &&
           conversions_match(counting_value<T>()) &&
           conversions_match(flipped_counting_value<T>());
}

static_assert(edge_values_match<i8>());
static_assert(edge_values_match<i16>());
static_assert(edge_values_match<i32>());
static_assert(edge_values_match<i64>());
static_assert(edge_values_match<i128>());
static_assert(edge_values_match<sat_i32>());
static_assert(edge_values_match<strict_i64>());

// Bytes written out, independent of pattern_byte
static_assert(to_be_bytes(small_value<i32>(-2)) ==
              std::array<std::byte, 4> {std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFE}});
static_assert(to_le_bytes(small_value<i16>(-42)) == std::array<std::byte, 2> {std::byte{0xD6}, std::byte{0xFF}});
static_assert(to_be_bytes(small_value<i128>(-2))[0] == std::byte{0xFF});
static_assert(to_be_bytes(small_value<i128>(-2))[15] == std::byte{0xFE});
static_assert(to_le_bytes(counting_value<i128>())[0] == std::byte{0x10});
static_assert(to_le_bytes(counting_value<i128>())[15] == std::byte{0x01});
static_assert(to_be_bytes(flipped_counting_value<i128>())[0] == std::byte{0xFE});

template <typename T>
void test_signed_type()
{
    using underlying = detail::underlying_type_t<T>;

    BOOST_TEST(edge_values_match<T>());

    std::mt19937_64 rng {42U};

    for (int i {}; i < 1024; ++i)
    {
        const auto high {static_cast<std::uint64_t>(rng())};
        const auto low {static_cast<std::uint64_t>(rng())};
        const T value {static_cast<underlying>(boost::int128::uint128{high, low})};

        BOOST_TEST(conversions_match(value));
    }

    // A span of dynamic extent converts when the size matches and throws otherwise
    const auto value {flipped_counting_value<T>()};
    const auto little {to_le_bytes(value)};
    const auto big {to_be_bytes(value)};
    const std::span<const std::byte> little_span {little};
    const std::span<const std::byte> big_span {big};

    BOOST_TEST(from_le_bytes<T>(little_span) == value);
    BOOST_TEST(from_be_bytes<T>(big_span) == value);
    BOOST_TEST_THROWS(static_cast<void>(from_le_bytes<T>(little_span.first(sizeof(T) - 1U))), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(from_be_bytes<T>(big_span.first(sizeof(T) - 1U))), std::domain_error);
}

int main()
{
    test_signed_type<i8>();
    test_signed_type<i16>();
    test_signed_type<i32>();
    test_signed_type<i64>();
    test_signed_type<i128>();
    test_signed_type<sat_i32>();
    test_signed_type<strict_i64>();

    return boost::report_errors();
}
