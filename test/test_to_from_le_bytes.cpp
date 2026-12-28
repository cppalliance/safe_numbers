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
// to_le_bytes: known byte patterns
// =============================================================================

void test_to_le_bytes_u8()
{
    const auto bytes = to_le_bytes(u8{0x42});
    BOOST_TEST_EQ(bytes.size(), std::size_t{1});
    BOOST_TEST(bytes[0] == std::byte{0x42});
}

void test_to_le_bytes_u16()
{
    const auto bytes = to_le_bytes(u16{static_cast<std::uint16_t>(0x0102)});
    BOOST_TEST_EQ(bytes.size(), std::size_t{2});
    // Little-endian: least significant byte first
    BOOST_TEST(bytes[0] == std::byte{0x02});
    BOOST_TEST(bytes[1] == std::byte{0x01});
}

void test_to_le_bytes_u32()
{
    const auto bytes = to_le_bytes(u32{0x01020304U});
    BOOST_TEST_EQ(bytes.size(), std::size_t{4});
    BOOST_TEST(bytes[0] == std::byte{0x04});
    BOOST_TEST(bytes[1] == std::byte{0x03});
    BOOST_TEST(bytes[2] == std::byte{0x02});
    BOOST_TEST(bytes[3] == std::byte{0x01});
}

void test_to_le_bytes_u64()
{
    const auto bytes = to_le_bytes(u64{0x0102030405060708ULL});
    BOOST_TEST_EQ(bytes.size(), std::size_t{8});
    BOOST_TEST(bytes[0] == std::byte{0x08});
    BOOST_TEST(bytes[1] == std::byte{0x07});
    BOOST_TEST(bytes[2] == std::byte{0x06});
    BOOST_TEST(bytes[3] == std::byte{0x05});
    BOOST_TEST(bytes[4] == std::byte{0x04});
    BOOST_TEST(bytes[5] == std::byte{0x03});
    BOOST_TEST(bytes[6] == std::byte{0x02});
    BOOST_TEST(bytes[7] == std::byte{0x01});
}

void test_to_le_bytes_zero()
{
    {
        const auto bytes = to_le_bytes(u8{0});
        BOOST_TEST(bytes[0] == std::byte{0x00});
    }
    {
        const auto bytes = to_le_bytes(u32{0U});
        for (const auto& b : bytes)
        {
            BOOST_TEST(b == std::byte{0x00});
        }
    }
}

// =============================================================================
// from_le_bytes: reconstruct from known byte patterns
// =============================================================================

void test_from_le_bytes_u8()
{
    const std::array<std::byte, 1> bytes {std::byte{0x42}};
    const auto val = from_le_bytes<u8>(std::span<const std::byte, 1>{bytes});
    BOOST_TEST(val == u8{0x42});
}

void test_from_le_bytes_u16()
{
    // Little-endian: least significant byte first
    const std::array<std::byte, 2> bytes {std::byte{0x02}, std::byte{0x01}};
    const auto val = from_le_bytes<u16>(std::span<const std::byte, 2>{bytes});
    BOOST_TEST(val == u16{static_cast<std::uint16_t>(0x0102)});
}

void test_from_le_bytes_u32()
{
    const std::array<std::byte, 4> bytes {std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}};
    const auto val = from_le_bytes<u32>(std::span<const std::byte, 4>{bytes});
    BOOST_TEST(val == u32{0x01020304U});
}

void test_from_le_bytes_u64()
{
    const std::array<std::byte, 8> bytes {
        std::byte{0x08}, std::byte{0x07}, std::byte{0x06}, std::byte{0x05},
        std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}
    };
    const auto val = from_le_bytes<u64>(std::span<const std::byte, 8>{bytes});
    BOOST_TEST(val == u64{0x0102030405060708ULL});
}

void test_from_le_bytes_zero()
{
    const std::array<std::byte, 4> bytes {};
    const auto val = from_le_bytes<u32>(std::span<const std::byte, 4>{bytes});
    BOOST_TEST(val == u32{0U});
}

// =============================================================================
// Round-trip: to_le_bytes -> from_le_bytes == identity
// =============================================================================

template <typename T>
void test_round_trip(T value)
{
    const auto bytes = to_le_bytes(value);
    const auto result = from_le_bytes<T>(std::span<const std::byte, sizeof(T)>{bytes});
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
// from_le_bytes with dynamic extent: runtime size mismatch throws
// =============================================================================

// =============================================================================
// from_le_bytes with dynamic extent: runtime size mismatch throws
// =============================================================================

void test_from_le_bytes_dynamic_size_mismatch()
{
    const std::array<std::byte, 2> bytes {std::byte{0x01}, std::byte{0x02}};
    std::span<const std::byte> dynamic_span {bytes};

    BOOST_TEST_THROWS(from_le_bytes<u32>(dynamic_span), std::domain_error);
}

void test_from_le_bytes_dynamic_size_match()
{
    const std::array<std::byte, 4> bytes {std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}};
    std::span<const std::byte> dynamic_span {bytes};

    const auto val = from_le_bytes<u32>(dynamic_span);
    BOOST_TEST(val == u32{0x01020304U});
}

// =============================================================================
// u128: known byte pattern, round trips and constant evaluation
// =============================================================================

constexpr auto u128_counting_value {u128{boost::int128::uint128{std::uint64_t{0x0102030405060708U}, std::uint64_t{0x090A0B0C0D0E0F10U}}}};
constexpr std::array<std::byte, 16> u128_le_pattern {
    std::byte{0x10}, std::byte{0x0F}, std::byte{0x0E}, std::byte{0x0D}, std::byte{0x0C}, std::byte{0x0B}, std::byte{0x0A}, std::byte{0x09},
    std::byte{0x08}, std::byte{0x07}, std::byte{0x06}, std::byte{0x05}, std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}
};

static_assert(to_le_bytes(u128_counting_value) == u128_le_pattern);
static_assert(from_le_bytes<u128>(std::span<const std::byte, 16>{u128_le_pattern}) == u128_counting_value);

void test_u128_bytes()
{
    BOOST_TEST(to_le_bytes(u128_counting_value) == u128_le_pattern);
    BOOST_TEST(from_le_bytes<u128>(std::span<const std::byte, 16>{u128_le_pattern}) == u128_counting_value);

    test_round_trip(u128{boost::int128::uint128{0U}});
    test_round_trip(u128{~boost::int128::uint128{0U}});
    test_round_trip(u128_counting_value);
}

int main()
{
    test_to_le_bytes_u8();
    test_to_le_bytes_u16();
    test_to_le_bytes_u32();
    test_to_le_bytes_u64();
    test_to_le_bytes_zero();

    test_from_le_bytes_u8();
    test_from_le_bytes_u16();
    test_from_le_bytes_u32();
    test_from_le_bytes_u64();
    test_from_le_bytes_zero();

    test_round_trips();
    test_u128_bytes();

    test_from_le_bytes_dynamic_size_mismatch();
    test_from_le_bytes_dynamic_size_match();

    return boost::report_errors();
}
