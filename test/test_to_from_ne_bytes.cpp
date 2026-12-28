// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#include <boost/core/lightweight_test.hpp>

// Ignore [[nodiscard]] on the test that we know are going to throw
#ifdef __clang__
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wunused-result"
#elif defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wunused-result"
#elif defined(_MSC_VER)
#  pragma warning (push)
#  pragma warning (disable: 4834)
#endif

#ifdef BOOST_SAFE_NUMBERS_BUILD_MODULE

import boost.safe_numbers;

#else

#include <boost/safe_numbers/byte_conversions.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#endif

using namespace boost::safe_numbers;

// =============================================================================
// to_ne_bytes: the byte representation matches the platform's native layout
// =============================================================================

void test_to_ne_bytes_matches_platform()
{
    // On little-endian, to_ne_bytes should match to_le_bytes
    // On big-endian, to_ne_bytes should match to_be_bytes
    {
        const auto ne_bytes = to_ne_bytes(u32{0x01020304U});
        if constexpr (std::endian::native == std::endian::little)
        {
            const auto le_bytes = to_le_bytes(u32{0x01020304U});
            BOOST_TEST(ne_bytes == le_bytes);
        }
        else
        {
            const auto be_bytes = to_be_bytes(u32{0x01020304U});
            BOOST_TEST(ne_bytes == be_bytes);
        }
    }
    {
        const auto ne_bytes = to_ne_bytes(u64{0x0102030405060708ULL});
        if constexpr (std::endian::native == std::endian::little)
        {
            const auto le_bytes = to_le_bytes(u64{0x0102030405060708ULL});
            BOOST_TEST(ne_bytes == le_bytes);
        }
        else
        {
            const auto be_bytes = to_be_bytes(u64{0x0102030405060708ULL});
            BOOST_TEST(ne_bytes == be_bytes);
        }
    }
}

void test_to_ne_bytes_is_identity()
{
    // to_ne_bytes should produce the same bytes as a bit_cast of the value
    {
        const auto val = u32{0xDEADBEEFU};
        const auto ne_bytes = to_ne_bytes(val);
        const auto raw_bytes = std::bit_cast<std::array<std::byte, 4>>(val);
        BOOST_TEST(ne_bytes == raw_bytes);
    }
    {
        const auto val = u16{static_cast<std::uint16_t>(0xABCD)};
        const auto ne_bytes = to_ne_bytes(val);
        const auto raw_bytes = std::bit_cast<std::array<std::byte, 2>>(val);
        BOOST_TEST(ne_bytes == raw_bytes);
    }
    {
        const auto val = u64{0x0123456789ABCDEFULL};
        const auto ne_bytes = to_ne_bytes(val);
        const auto raw_bytes = std::bit_cast<std::array<std::byte, 8>>(val);
        BOOST_TEST(ne_bytes == raw_bytes);
    }
}

// =============================================================================
// from_ne_bytes: reconstruct from native byte patterns
// =============================================================================

void test_from_ne_bytes_matches_platform()
{
    {
        const std::array<std::byte, 4> bytes {std::byte{0x01}, std::byte{0x02}, std::byte{0x03}, std::byte{0x04}};
        const auto ne_val = from_ne_bytes<u32>(std::span<const std::byte, 4>{bytes});
        if constexpr (std::endian::native == std::endian::little)
        {
            const auto le_val = from_le_bytes<u32>(std::span<const std::byte, 4>{bytes});
            BOOST_TEST(ne_val == le_val);
        }
        else
        {
            const auto be_val = from_be_bytes<u32>(std::span<const std::byte, 4>{bytes});
            BOOST_TEST(ne_val == be_val);
        }
    }
}

// =============================================================================
// Round-trip: to_ne_bytes -> from_ne_bytes == identity
// =============================================================================

template <typename T>
void test_round_trip(T value)
{
    const auto bytes = to_ne_bytes(value);
    const auto result = from_ne_bytes<T>(std::span<const std::byte, sizeof(T)>{bytes});
    BOOST_TEST(result == value);
}

void test_round_trips()
{
    test_round_trip(u8{0});
    test_round_trip(u8{0xFF});
    test_round_trip(u8{0x42});

    test_round_trip(u16{0});
    test_round_trip(u16{static_cast<std::uint16_t>(0xFFFF)});
    test_round_trip(u16{static_cast<std::uint16_t>(0xABCD)});

    test_round_trip(u32{0U});
    test_round_trip(u32{0xFFFFFFFFU});
    test_round_trip(u32{0xDEADBEEFU});

    test_round_trip(u64{0ULL});
    test_round_trip(u64{0xFFFFFFFFFFFFFFFFULL});
    test_round_trip(u64{0x0123456789ABCDEFULL});
}

// =============================================================================
// from_ne_bytes with dynamic extent
// =============================================================================

void test_from_ne_bytes_dynamic_size_mismatch()
{
    const std::array<std::byte, 2> bytes {std::byte{0x01}, std::byte{0x02}};
    std::span<const std::byte> dynamic_span {bytes};

    BOOST_TEST_THROWS(from_ne_bytes<u32>(dynamic_span), std::domain_error);
}

void test_from_ne_bytes_dynamic_size_match()
{
    const auto val = u32{0x01020304U};
    const auto bytes = to_ne_bytes(val);
    std::span<const std::byte> dynamic_span {bytes};

    const auto result = from_ne_bytes<u32>(dynamic_span);
    BOOST_TEST(result == val);
}

// =============================================================================
// u128: known byte pattern, round trips and constant evaluation
// =============================================================================

constexpr auto u128_counting_value {u128{boost::int128::uint128{std::uint64_t{0x0102030405060708U}, std::uint64_t{0x090A0B0C0D0E0F10U}}}};
constexpr std::array<std::byte, 16> u128_le_pattern {
    std::byte{0x10}, std::byte{0x0F}, std::byte{0x0E}, std::byte{0x0D}, std::byte{0x0C}, std::byte{0x0B}, std::byte{0x0A}, std::byte{0x09},
    std::byte{0x08}, std::byte{0x07}, std::byte{0x06}, std::byte{0x05}, std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}
};
constexpr std::array<std::byte, 16> u128_be_pattern {
    std::byte{0x01}, std::byte{0x02}, std::byte{0x03}, std::byte{0x04}, std::byte{0x05}, std::byte{0x06}, std::byte{0x07}, std::byte{0x08},
    std::byte{0x09}, std::byte{0x0A}, std::byte{0x0B}, std::byte{0x0C}, std::byte{0x0D}, std::byte{0x0E}, std::byte{0x0F}, std::byte{0x10}
};

constexpr auto is_little_endian {std::endian::native == std::endian::little};
constexpr auto u128_native_pattern {is_little_endian ? u128_le_pattern : u128_be_pattern};
constexpr auto u128_other_pattern {is_little_endian ? u128_be_pattern : u128_le_pattern};

// The order that is not native has to reverse the native bytes
constexpr auto u128_other_order_bytes() -> std::array<std::byte, 16>
{
    return is_little_endian ? to_be_bytes(u128_counting_value) : to_le_bytes(u128_counting_value);
}

static_assert(to_ne_bytes(u128_counting_value) == u128_native_pattern);
static_assert(u128_other_order_bytes() == u128_other_pattern);
static_assert(from_ne_bytes<u128>(std::span<const std::byte, 16>{u128_native_pattern}) == u128_counting_value);

void test_u128_bytes()
{
    BOOST_TEST(to_ne_bytes(u128_counting_value) == u128_native_pattern);
    BOOST_TEST(u128_other_order_bytes() == u128_other_pattern);
    BOOST_TEST(from_ne_bytes<u128>(std::span<const std::byte, 16>{u128_native_pattern}) == u128_counting_value);

    test_round_trip(u128{boost::int128::uint128{0U}});
    test_round_trip(u128{~boost::int128::uint128{0U}});
    test_round_trip(u128_counting_value);
}

int main()
{
    test_to_ne_bytes_matches_platform();
    test_to_ne_bytes_is_identity();

    test_from_ne_bytes_matches_platform();

    test_round_trips();
    test_u128_bytes();

    test_from_ne_bytes_dynamic_size_mismatch();
    test_from_ne_bytes_dynamic_size_match();

    return boost::report_errors();
}
