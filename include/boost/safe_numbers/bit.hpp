// Copyright 2020 Peter Dimov
// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_BIT_HPP
#define BOOST_SAFE_NUMBERS_BIT_HPP

#include <boost/safe_numbers/detail/unsigned_integer_basis.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/int128/bit.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <array>
#include <stdexcept>

#if (defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

#include <cuda/std/bit>

#else

#include <boost/core/bit.hpp>
#include <bit>

#endif

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto has_single_bit(const UnsignedInt x) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::has_single_bit;
    return has_single_bit(static_cast<underlying_type>(x));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return boost::int128::has_single_bit(static_cast<underlying_type>(x));
    }
    else
    {
        return cuda::std::has_single_bit(static_cast<underlying_type>(x));
    }

    #endif
}

// Plain types keep the precondition of std::bit_ceil and stay noexcept. A bounded type reports
// a power of two that does not fit the underlying type (std::overflow_error) and a result
// outside [Min, Max] (std::domain_error, from the bounded constructor).
BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto bit_ceil(const UnsignedInt x) noexcept(!detail::is_bounded_type_v<UnsignedInt>) -> UnsignedInt
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    if constexpr (detail::is_bounded_type_v<UnsignedInt>)
    {
        // The largest power of two of the underlying type; a larger x has no representable ceiling
        constexpr auto largest {static_cast<underlying_type>(static_cast<underlying_type>(1U) << (sizeof(underlying_type) * 8U - 1U))};

        if (static_cast<underlying_type>(x) > largest)
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bit_ceil result is not representable in the underlying type");
        }
    }

    // u128 must not go through boost::core::bit_ceil: that path materializes
    // __uint128_t, which SYCL's spir64 device target rejects
    if constexpr (std::is_same_v<underlying_type, int128::uint128>)
    {
        return UnsignedInt{boost::int128::bit_ceil(static_cast<underlying_type>(x))};
    }
    else
    {
        #if defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__)

        return UnsignedInt{cuda::std::bit_ceil(static_cast<underlying_type>(x))};

        // icpx keeps __SIZEOF_INT128__ set on the spir64 device pass, and
        // boost::core::bit_ceil's discarded 128-bit arm is still compiled there.
        #elif defined(BOOST_SAFE_NUMBERS_ENABLE_SYCL)

        return UnsignedInt{std::bit_ceil(static_cast<underlying_type>(x))};

        #else

        using boost::core::bit_ceil;
        return UnsignedInt{bit_ceil(static_cast<underlying_type>(x))};

        #endif
    }
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto bit_floor(const UnsignedInt x) noexcept(!detail::is_bounded_type_v<UnsignedInt>) -> UnsignedInt
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::bit_floor;
    return UnsignedInt{bit_floor(static_cast<underlying_type>(x))};

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return UnsignedInt{boost::int128::bit_floor(static_cast<underlying_type>(x))};
    }
    else
    {
        return UnsignedInt{cuda::std::bit_floor(static_cast<underlying_type>(x))};
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto bit_width(const UnsignedInt x) noexcept -> int
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::bit_width;
    return static_cast<int>(bit_width(static_cast<underlying_type>(x)));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return static_cast<int>(boost::int128::bit_width(static_cast<underlying_type>(x)));
    }
    else
    {
        return static_cast<int>(cuda::std::bit_width(static_cast<underlying_type>(x)));
    }

    #endif
}

namespace detail {

// Reduces a rotate count of any int value modulo the width of T in unsigned
// arithmetic. The result is in [0, width) and rotl or rotr of it equals the
// std::rotl or std::rotr result for the original count.
template <typename T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto reduce_rotate_count(const int s) noexcept -> int
{
    constexpr auto mask {static_cast<unsigned>(sizeof(T) * 8U - 1U)};
    return static_cast<int>(static_cast<unsigned>(s) & mask);
}

} // namespace detail

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto rotl(const UnsignedInt x, const int s) noexcept -> UnsignedInt
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;
    const auto count {detail::reduce_rotate_count<underlying_type>(s)};

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::rotl;
    return UnsignedInt{rotl(static_cast<underlying_type>(x), count)};

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return UnsignedInt{boost::int128::rotl(static_cast<underlying_type>(x), count)};
    }
    else
    {
        return UnsignedInt{cuda::std::rotl(static_cast<underlying_type>(x), count)};
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto rotr(const UnsignedInt x, const int s) noexcept -> UnsignedInt
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;
    const auto count {detail::reduce_rotate_count<underlying_type>(s)};

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::rotr;
    return UnsignedInt{rotr(static_cast<underlying_type>(x), count)};

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return UnsignedInt{boost::int128::rotr(static_cast<underlying_type>(x), count)};
    }
    else
    {
        return UnsignedInt{cuda::std::rotr(static_cast<underlying_type>(x), count)};
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto countl_zero(const UnsignedInt x) noexcept -> int
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::countl_zero;
    return countl_zero(static_cast<underlying_type>(x));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return boost::int128::countl_zero(static_cast<underlying_type>(x));
    }
    else
    {
        return cuda::std::countl_zero(static_cast<underlying_type>(x));
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto countl_one(const UnsignedInt x) noexcept -> int
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::countl_one;
    return countl_one(static_cast<underlying_type>(x));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return boost::int128::countl_one(static_cast<underlying_type>(x));
    }
    else
    {
        return cuda::std::countl_one(static_cast<underlying_type>(x));
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto countr_zero(const UnsignedInt x) noexcept -> int
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::countr_zero;
    return countr_zero(static_cast<underlying_type>(x));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return boost::int128::countr_zero(static_cast<underlying_type>(x));
    }
    else
    {
        return cuda::std::countr_zero(static_cast<underlying_type>(x));
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto countr_one(const UnsignedInt x) noexcept -> int
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::countr_one;
    return countr_one(static_cast<underlying_type>(x));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return boost::int128::countr_one(static_cast<underlying_type>(x));
    }
    else
    {
        return cuda::std::countr_one(static_cast<underlying_type>(x));
    }

    #endif
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::unsigned_library_type UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto popcount(const UnsignedInt x) noexcept -> int
{
    using underlying_type = detail::underlying_type_t<UnsignedInt>;

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    using boost::core::popcount;
    return popcount(static_cast<underlying_type>(x));

    #else

    if constexpr (std::is_same_v<detail::underlying_type_t<UnsignedInt>, int128::uint128>)
    {
        return boost::int128::popcount(static_cast<underlying_type>(x));
    }
    else
    {
        return cuda::std::popcount(static_cast<underlying_type>(x));
    }

    #endif
}

// NVCC 12 does not have byteswap builtin, only 13+. SYCL devices use the same portable forms.
#if (defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__)) || defined(BOOST_SAFE_NUMBERS_ENABLE_SYCL)

namespace detail {

constexpr auto byteswap_impl(const std::uint8_t x) noexcept
{
    return x;
}

constexpr auto byteswap_impl(const std::uint16_t x) noexcept
{
    return static_cast<std::uint16_t>( x << 8 | x >> 8 );
}

constexpr auto byteswap_impl(const std::uint32_t x) noexcept
{
    const auto step16 = x << 16 | x >> 16;
    return ((step16 << 8) & 0xff00ff00) | ((step16 >> 8) & 0x00ff00ff);
}

constexpr auto byteswap_impl(const std::uint64_t x) noexcept
{
    const auto step32 = x << 32 | x >> 32;
    const auto step16 = (step32 & 0x0000FFFF0000FFFFULL) << 16 | (step32 & 0xFFFF0000FFFF0000ULL) >> 16;
    return (step16 & 0x00FF00FF00FF00FFULL) << 8 | (step16 & 0xFF00FF00FF00FF00ULL) >> 8;
}

} // namespace detail

#endif

namespace detail {

// The unsigned type of the same width, including the 128-bit types
template <typename T>
struct bit_unsigned
{
    using type = std::make_unsigned_t<T>;
};

template <>
struct bit_unsigned<int128::int128>
{
    using type = int128::uint128;
};

template <>
struct bit_unsigned<int128::uint128>
{
    using type = int128::uint128;
};

template <typename T>
using bit_unsigned_t = typename bit_unsigned<T>::type;

} // namespace detail

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_integral_library_type Int>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto byteswap(const Int x) noexcept -> Int
{
    using underlying_type = detail::underlying_type_t<Int>;

    // Signed types, int128 included, are swapped as the unsigned type of the same width
    using swap_type = detail::bit_unsigned_t<underlying_type>;
    const auto raw {static_cast<swap_type>(static_cast<underlying_type>(x))};

    #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__)) && !defined(BOOST_SAFE_NUMBERS_ENABLE_SYCL)

    using boost::core::byteswap;
    return Int{static_cast<underlying_type>(byteswap(raw))};

    #else

    if constexpr (std::is_same_v<swap_type, int128::uint128>)
    {
        return Int{static_cast<underlying_type>(boost::int128::byteswap(raw))};
    }
    else
    {
        return Int{static_cast<underlying_type>(detail::byteswap_impl(raw))};
    }

    #endif
}

namespace detail {

consteval auto reverse_byte(std::uint8_t b) noexcept -> std::uint8_t
{
    b = static_cast<std::uint8_t>(((b & UINT8_C(0x55)) << 1u) | ((b & UINT8_C(0xAA)) >> 1u));
    b = static_cast<std::uint8_t>(((b & UINT8_C(0x33)) << 2u) | ((b & UINT8_C(0xCC)) >> 2u));
    b = static_cast<std::uint8_t>(((b & UINT8_C(0x0F)) << 4u) | ((b & UINT8_C(0xF0)) >> 4u));

    return b;
}

consteval auto make_byte_reverse_table() -> std::array<std::uint8_t, 256>
{
    std::array<std::uint8_t, 256> table {};

    for (std::size_t i {}; i < 256U; ++i)
    {
        table[i] = reverse_byte(static_cast<std::uint8_t>(i));
    }

    return table;
}

#if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

inline constexpr auto reverse_table {make_byte_reverse_table()};

#endif

template <fundamental_unsigned_integral UnsignedInt>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto bitswap_impl(UnsignedInt x) noexcept -> UnsignedInt
{
    #if (defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))

    constexpr auto reverse_table {make_byte_reverse_table()};

    #endif

    if constexpr (sizeof(UnsignedInt) == 1)
    {
        return static_cast<UnsignedInt>(reverse_table[static_cast<std::uint8_t>(x)]);
    }
    else
    {
        constexpr auto n {sizeof(UnsignedInt)};

        UnsignedInt result {};
        for (std::size_t i {}; i < n; ++i)
        {
            result = static_cast<UnsignedInt>(static_cast<UnsignedInt>(result << 8U) |
                     static_cast<UnsignedInt>(reverse_table[static_cast<std::uint8_t>(x & 0xFFU)]));
            x >>= 8U;
        }

        return result;
    }
}

} // namespace detail

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_integral_library_type Int>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto bitswap(Int x) noexcept -> Int
{
    using underlying_type = detail::underlying_type_t<Int>;

    // Signed types, int128 included, are reversed as the unsigned type of the same width
    using swap_type = detail::bit_unsigned_t<underlying_type>;
    const auto raw {static_cast<swap_type>(static_cast<underlying_type>(x))};
    return static_cast<Int>(static_cast<underlying_type>(detail::bitswap_impl(raw)));
}

} // namespace boost::safe_numbers

#endif // BOOST_SAFE_NUMBERS_BIT_HPP
