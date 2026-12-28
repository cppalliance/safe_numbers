// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_INTEGER_UTILITIES_HPP
#define BOOST_SAFE_NUMBERS_INTEGER_UTILITIES_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/compile_assert_operands.hpp>
#include <boost/safe_numbers/detail/rtz.hpp>
#include <boost/safe_numbers/detail/num_digits.hpp>
#include <boost/safe_numbers/bit.hpp>

namespace boost::safe_numbers {

// Newton's method as it can't possibly overflow, and converges rapidly
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isqrt(const T val) -> T
{
    using underlying_type = detail::underlying_type_t<T>;

    constexpr auto one {static_cast<underlying_type>(1)};
    constexpr auto two {static_cast<underlying_type>(2)};

    auto n {static_cast<underlying_type>(val)};

    if (n < two)
    {
        return val;
    }

    auto x {n};
    auto y {static_cast<underlying_type>(x / two + (x & one))}; // (x + 1) / 2 without overflow

    while (y < x)
    {
        x = y;
        y = static_cast<underlying_type>(x + n / x) / two;
    }

    return T{x};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto remove_trailing_zeros(const T n)
{
    using underlying_type = detail::underlying_type_t<T>;

    if (static_cast<underlying_type>(n) == static_cast<underlying_type>(0))
    {
        return detail::remove_trailing_zeros_return<underlying_type>{static_cast<underlying_type>(0), static_cast<std::size_t>(0)};
    }

    return detail::remove_trailing_zeros(static_cast<underlying_type>(n));
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto is_power_10(const T n) -> bool
{
    using underlying_type = detail::underlying_type_t<T>;

    const auto [trimmed_number, _] = detail::remove_trailing_zeros(static_cast<underlying_type>(n));
    return trimmed_number == static_cast<underlying_type>(1);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto is_power_2(const T n) noexcept -> bool
{
    return has_single_bit(n);
}

// Integer log base 2: floor(log2(n)) == bit_width(n) - 1
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto ilog2(const T n) -> int
{
    using underlying_type = detail::underlying_type_t<T>;

    if (static_cast<underlying_type>(n) == underlying_type{0})
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "ilog2(0) is undefined");
    }

    return bit_width(n) - 1;
}

// Integer log base 10: floor(ilog10(n)) == num_digits(n) - 1
// Uses MSB-based approximation with power-of-10 table lookup (O(1))
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto ilog10(const T n) -> int
{
    using underlying_type = detail::underlying_type_t<T>;

    if (static_cast<underlying_type>(n) == underlying_type{0})
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "ilog10(0) is undefined");
    }

    return detail::num_digits(static_cast<underlying_type>(n)) - 1;
}

// Integer log arbitrary base: floor(log_base(n))
// Repeated division: O(log_base(n)) divisions
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto ilog(const T n, const T base) -> int
{
    using underlying_type = detail::underlying_type_t<T>;

    if (static_cast<underlying_type>(n) == underlying_type{0})
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "ilog(0, base) is undefined");
    }

    if (static_cast<underlying_type>(base) < underlying_type{2})
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "ilog(n, base) requires base >= 2");
    }

    auto result {0};
    auto val {static_cast<underlying_type>(n)};
    const auto b {static_cast<underlying_type>(base)};

    while (val >= b)
    {
        val /= b;
        ++result;
    }

    return result;
}

namespace detail {

// Iterative exponentiation by squaring: O(log b) multiplications
template <non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto ipow_impl(T base, T exp) -> T
{
    using underlying_type = underlying_type_t<T>;

    auto result = T{static_cast<underlying_type>(1)};

    while (exp != T{static_cast<underlying_type>(0)})
    {
        if (static_cast<underlying_type>(exp) & underlying_type{1})
        {
            result = result * base;
        }
        exp = exp / T{static_cast<underlying_type>(2)};
        if (exp != T{static_cast<underlying_type>(0)})
        {
            base = base * base;
        }
    }

    return result;
}

} // namespace detail

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_unsigned_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto ipow(const T a, const T b) -> T
{
    return detail::ipow_impl(a, b);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto abs_diff(const T a, const T b) -> T
{
    return a > b ? a - b : b - a;
}

namespace detail {

// Ceiling quotient of two raw values. The divisor is not zero and the pair is not MIN / -1.
// The quotient is rounded toward positive infinity for both signs.
template <typename U>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto div_ceil_raw(const U a, const U b) -> U
{
    const auto zero {static_cast<U>(0)};
    const auto one {static_cast<U>(1)};
    const auto q {static_cast<U>(a / b)};
    const auto r {static_cast<U>(a % b)};

    if constexpr (std::numeric_limits<U>::is_signed)
    {
        return r != zero && ((r < zero) == (b < zero)) ? static_cast<U>(q + one) : q;
    }
    else
    {
        return r != zero ? static_cast<U>(q + one) : q;
    }
}

// True for the inputs on which the type's own operator/ reports an error: a zero divisor and,
// for signed types, MIN / -1.
template <typename U>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto div_ceil_error_input(const U a, const U b) -> bool
{
    if constexpr (std::numeric_limits<U>::is_signed)
    {
        return b == static_cast<U>(0) || (a == std::numeric_limits<U>::min() && b == static_cast<U>(-1));
    }
    else
    {
        static_cast<void>(a);
        return b == static_cast<U>(0);
    }
}

// div_ceil on a bounded type. The quotient, the remainder and the increment may lie outside
// [Min, Max], so they are raw values. The error inputs (zero divisor, MIN / -1) are reported
// by the type's own operator/, which keeps the exception type and message of that operator.
template <integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto bounded_div_ceil_raw(const T a, const T b) -> underlying_type_t<T>
{
    using underlying_type = underlying_type_t<T>;

    const auto divisor {static_cast<underlying_type>(b)};

    #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(divisor != static_cast<underlying_type>(0), "div_ceil divisor is zero", divisor);
    #endif

    const auto dividend {static_cast<underlying_type>(a)};

    if (div_ceil_error_input(dividend, divisor)) [[unlikely]]
    {
        return static_cast<underlying_type>(a / b);
    }

    return div_ceil_raw(dividend, divisor);
}

} // namespace detail

BOOST_SAFE_NUMBERS_EXPORT template <detail::integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto div_ceil(const T a, const T b) -> T
{
    using underlying_type = detail::underlying_type_t<T>;

    if constexpr (detail::is_bounded_type_v<T>)
    {
        return T{detail::bounded_div_ceil_raw(a, b)};
    }
    else
    {
        // div_ceil divides by b, so a constant zero divisor is a bug. Handler types are exempt.
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (!detail::is_user_handler_v<T::error_policy>)
        {
            const auto divisor {static_cast<underlying_type>(b)};
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(divisor != static_cast<underlying_type>(0), "div_ceil divisor is zero", divisor);
            static_cast<void>(divisor); // used only by the assert; keep ENABLE + -O0 warning-clean
        }
        #endif

        // The operator reports a zero divisor or MIN / -1 once, through the type's own policy.
        // Divide before testing for the error input, so no branch divides by a folded constant zero.
        const auto d {a / b};

        if (detail::div_ceil_error_input(static_cast<underlying_type>(a), static_cast<underlying_type>(b))) [[unlikely]]
        {
            return d;
        }

        const auto r {a % b};

        if constexpr (std::numeric_limits<T>::is_signed)
        {
            const auto r_raw {static_cast<underlying_type>(r)};
            const auto b_raw {static_cast<underlying_type>(b)};
            const auto zero {static_cast<underlying_type>(0)};

            return d + T{static_cast<underlying_type>(r_raw != zero && ((r_raw < zero) == (b_raw < zero)) ? 1 : 0)};
        }
        else
        {
            return d + T{static_cast<underlying_type>(r != T{static_cast<underlying_type>(0)} ? 1 : 0)};
        }
    }
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto next_multiple_of(const T a, const T b) -> T
{
    using underlying_type = detail::underlying_type_t<T>;

    // Every value is a multiple of -1, and div_ceil(MIN, -1) would not fit, so return a
    if constexpr (std::numeric_limits<underlying_type>::is_signed)
    {
        if (static_cast<underlying_type>(b) == static_cast<underlying_type>(-1))
        {
            return a;
        }
    }

    if constexpr (detail::is_bounded_type_v<T>)
    {
        using basis_type = typename T::basis_type;

        // The multiplication is checked in the basis type, so an overflow throws std::overflow_error
        const auto quotient {detail::bounded_div_ceil_raw(a, b)};
        return T{static_cast<basis_type>(basis_type{quotient} * basis_type{static_cast<underlying_type>(b)})};
    }
    else
    {
        return div_ceil(a, b) * b;
    }
}

} // namespace boost::safe_numbers

#endif // BOOST_SAFE_NUMBERS_INTEGER_UTILITIES_HPP
