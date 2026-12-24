// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_CHARCONV_HPP
#define BOOST_SAFE_NUMBERS_CHARCONV_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/float_basis.hpp>
#include <boost/int128/charconv.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <boost/charconv.hpp>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers::detail {

// Domain test for a parsed value: every type but a bounded one accepts any basis value.
template <typename T>
struct charconv_domain
{
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr auto contains(const underlying_type_t<T>) noexcept -> bool
    {
        return true;
    }
};

// Written as an inverted compare so a bound at the type's limit raises no always-true warning.
template <typename U>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto within_bounds(const U value, const U lo, const U hi) noexcept -> bool
{
    return !(value < lo) && !(hi < value);
}

template <auto Min, auto Max>
struct charconv_domain<bounded_uint<Min, Max>>
{
    using value_type = underlying_type_t<bounded_uint<Min, Max>>;

    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr auto contains(const value_type v) noexcept -> bool
    {
        constexpr auto lo {static_cast<value_type>(raw_value(Min))};
        constexpr auto hi {static_cast<value_type>(raw_value(Max))};

        return within_bounds(v, lo, hi);
    }
};

template <auto Min, auto Max>
struct charconv_domain<bounded_int<Min, Max>>
{
    using value_type = underlying_type_t<bounded_int<Min, Max>>;

    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr auto contains(const value_type v) noexcept -> bool
    {
        constexpr auto lo {static_cast<value_type>(signed_raw_value(Min))};
        constexpr auto hi {static_cast<value_type>(signed_raw_value(Max))};

        return within_bounds(v, lo, hi);
    }
};

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

// A NaN is outside the domain.
template <auto Min, auto Max>
struct charconv_domain<bounded_float<Min, Max>>
{
    using value_type = underlying_type_t<bounded_float<Min, Max>>;

    static constexpr auto contains(const value_type v) noexcept -> bool
    {
        constexpr auto lo {static_cast<value_type>(float_raw_value(Min))};
        constexpr auto hi {static_cast<value_type>(float_raw_value(Max))};

        return !impl::constexpr_isnan(v) && !impl::outside_domain(v, lo, hi);
    }
};

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

} // namespace boost::safe_numbers::detail

namespace boost::charconv {

BOOST_SAFE_NUMBERS_EXPORT template <safe_numbers::detail::integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto from_chars(const char* first, const char* last, T& value, int base = 10)
    -> charconv::from_chars_result
{
    using underlying_type = safe_numbers::detail::underlying_type_t<T>;

    underlying_type result {};
    auto r {charconv::from_chars(first, last, result, base)};

    if (r.ec == std::errc{})
    {
        if (!safe_numbers::detail::charconv_domain<T>::contains(result))
        {
            r.ec = std::errc::result_out_of_range;
        }
        else
        {
            value = T{result};
        }
    }

    return r;
}

BOOST_SAFE_NUMBERS_EXPORT template <safe_numbers::detail::integral_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto to_chars(char* first, char* last, const T value, int base = 10)
    -> charconv::to_chars_result
{
    using underlying_type = safe_numbers::detail::underlying_type_t<T>;
    return charconv::to_chars(first, last, static_cast<underlying_type>(value), base);
}

BOOST_SAFE_NUMBERS_EXPORT template <safe_numbers::detail::float_library_type T>
auto from_chars(const char* first, const char* last, T& value, chars_format fmt = chars_format::general)
    -> charconv::from_chars_result
{
    using underlying_type = safe_numbers::detail::underlying_type_t<T>;

    underlying_type result {};
    auto r {charconv::from_chars(first, last, result, fmt)};

    if (r.ec == std::errc{})
    {
        if (!safe_numbers::detail::charconv_domain<T>::contains(result))
        {
            // Only a bounded target gets here. A NaN is not a number, so it is invalid input.
            r.ec = safe_numbers::detail::impl::constexpr_isnan(result) ? std::errc::invalid_argument
                                                                       : std::errc::result_out_of_range;
        }
        else
        {
            value = T{result};
        }
    }

    return r;
}

BOOST_SAFE_NUMBERS_EXPORT template <safe_numbers::detail::float_library_type T>
auto to_chars(char* first, char* last, const T value, chars_format fmt = chars_format::general)
    -> charconv::to_chars_result
{
    using underlying_type = safe_numbers::detail::underlying_type_t<T>;
    return charconv::to_chars(first, last, static_cast<underlying_type>(value), fmt);
}

BOOST_SAFE_NUMBERS_EXPORT template <safe_numbers::detail::float_library_type T>
auto to_chars(char* first, char* last, const T value, chars_format fmt, int precision)
    -> charconv::to_chars_result
{
    using underlying_type = safe_numbers::detail::underlying_type_t<T>;
    return charconv::to_chars(first, last, static_cast<underlying_type>(value), fmt, precision);
}

} // namespace boost::charconv

#endif // BOOST_SAFE_NUMBERS_CHARCONV_HPP
