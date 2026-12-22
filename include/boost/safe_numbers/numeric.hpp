// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_NUMERIC_HPP
#define BOOST_SAFE_NUMBERS_NUMERIC_HPP

#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/int128/numeric.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <limits>
#include <stdexcept>
#include <type_traits>

#if (defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))
#include <cuda/std/numeric>
#else
#include <numeric>
#endif

#endif

namespace boost::safe_numbers {

namespace detail {

// The unsigned type that holds |x| for every value x of U, including the minimum of a signed type
template <typename U>
struct magnitude_type
{
    using type = std::make_unsigned_t<U>;
};

template <>
struct magnitude_type<int128::uint128>
{
    using type = int128::uint128;
};

template <>
struct magnitude_type<int128::int128>
{
    using type = int128::uint128;
};

template <typename U>
using magnitude_type_t = typename magnitude_type<U>::type;

// |x| in the unsigned magnitude type (the magnitude of MIN is 2^(N-1), which fits)
template <typename U>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto magnitude(const U x) noexcept -> magnitude_type_t<U>
{
    using result_type = magnitude_type_t<U>;

    const auto ux {static_cast<result_type>(x)};

    if constexpr (std::numeric_limits<U>::is_signed)
    {
        return x < static_cast<U>(0) ? static_cast<result_type>(static_cast<result_type>(0) - ux) : ux;
    }
    else
    {
        return ux;
    }
}

// Greatest common divisor of two unsigned magnitudes; both standard library preconditions hold
template <typename M>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto gcd_magnitude(const M a, const M b) noexcept -> M
{
    if constexpr (std::is_same_v<M, int128::uint128>)
    {
        return int128::gcd(a, b);
    }
    else
    {
        #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))
        return static_cast<M>(std::gcd(a, b));
        #else
        return static_cast<M>(cuda::std::gcd(a, b));
        #endif
    }
}

// Converts a magnitude to U, reporting std::overflow_error when it is above the maximum of U
template <typename U, typename M>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto magnitude_to_value(const M v, const char* const msg) -> U
{
    constexpr auto max_value {static_cast<M>(std::numeric_limits<U>::max())};

    if (v > max_value)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, msg);
    }

    return static_cast<U>(v);
}

} // namespace detail

// gcd and lcm work on the magnitudes of the operands, so an operand equal to MIN is not a
// precondition violation. A result that does not fit T throws std::overflow_error on every policy.
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto gcd(const T m, const T n) -> T
{
    using underlying_type = detail::underlying_type_t<T>;

    const auto g {detail::gcd_magnitude(detail::magnitude(static_cast<underlying_type>(m)),
                                        detail::magnitude(static_cast<underlying_type>(n)))};

    return T{detail::magnitude_to_value<underlying_type>(g, "gcd result is not representable in the type")};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto lcm(const T m, const T n) -> T
{
    using underlying_type = detail::underlying_type_t<T>;
    using magnitude_t = detail::magnitude_type_t<underlying_type>;

    const auto a {detail::magnitude(static_cast<underlying_type>(m))};
    const auto b {detail::magnitude(static_cast<underlying_type>(n))};
    const auto zero {static_cast<magnitude_t>(0)};

    if (a == zero || b == zero)
    {
        return T{static_cast<underlying_type>(0)};
    }

    // (a / gcd) * b is the lcm; it fits the type if and only if a / gcd <= MAX / b
    constexpr auto max_value {static_cast<magnitude_t>(std::numeric_limits<underlying_type>::max())};
    const auto q {static_cast<magnitude_t>(a / detail::gcd_magnitude(a, b))};

    if (q > static_cast<magnitude_t>(max_value / b))
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "lcm result is not representable in the type");
    }

    return T{static_cast<underlying_type>(static_cast<magnitude_t>(q * b))};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto midpoint(const T a, const T b) noexcept -> T
{
    using underlying_type = detail::underlying_type_t<T>;

    if constexpr (std::is_same_v<underlying_type, int128::uint128> || std::is_same_v<underlying_type, int128::int128>)
    {
        return T{int128::midpoint(static_cast<underlying_type>(a), static_cast<underlying_type>(b))};
    }
    else
    {
        #if !(defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))
        return T{static_cast<underlying_type>(std::midpoint(static_cast<underlying_type>(a), static_cast<underlying_type>(b)))};
        #else
        return T{static_cast<underlying_type>(cuda::std::midpoint(static_cast<underlying_type>(a), static_cast<underlying_type>(b)))};
        #endif
    }
}

} // namespace boost::safe_numbers

#endif // BOOST_SAFE_NUMBERS_NUMERIC_HPP
