// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_IOSTREAM_HPP
#define BOOST_SAFE_NUMBERS_IOSTREAM_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/int128/iostream.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <iostream>
#include <cstdint>
#include <limits>
#include <locale>
#include <utility>
#include <version>

#endif // ifdef BOOST_SAFE_NUMBERS_BUILD_MODULE

// The float types need std::bit_cast, the integers do not
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT && (defined(BOOST_SAFE_NUMBERS_BUILD_MODULE) || defined(__cpp_lib_bit_cast))
#  define BOOST_SAFE_NUMBERS_DETAIL_STREAM_BOUNDED_FLOAT
#  include <boost/safe_numbers/detail/float_basis.hpp>
#endif

namespace boost::safe_numbers::detail {

#ifdef _MSC_VER
#  pragma warning(push)
#  pragma warning(disable:4702) // Unreachable code is only true with exceptions enabled
#endif

// Reads a bounded integer with a basis of at most 64 bits into v through a 64-bit integer of the
// same signedness. Throws std::domain_error for a number outside the domain. For text beyond 64
// bits the standard extractor only fails, as it does for wrong grouping, so under a locale that
// groups digits such text keeps failbit.
template <typename LibType, typename charT, typename traits>
void extract_bounded_integer(std::basic_istream<charT, traits>& is, LibType& v)
{
    using underlying_type = underlying_type_t<LibType>;
    using wide_type = std::conditional_t<std::is_signed_v<underlying_type>, std::int64_t, std::uint64_t>;

    wide_type temp {};
    is >> temp;

    if (!is.fail())
    {
        // Checked before narrowing; the bounded constructor then checks the domain
        if (std::in_range<underlying_type>(temp))
        {
            v = static_cast<LibType>(static_cast<underlying_type>(temp));
            return;
        }
    }
    else
    {
        // Without grouping, invalid text stores 0 and a range failure stores a limit
        const auto saturated {temp != wide_type{0} &&
            (temp == std::numeric_limits<wide_type>::max() || temp == std::numeric_limits<wide_type>::lowest())};

        if (!saturated || !std::use_facet<std::numpunct<charT>>(is.getloc()).grouping().empty())
        {
            return;
        }

        is.clear(is.rdstate() & ~std::ios_base::failbit);
    }

    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "Value read from the stream is outside the range of the bounded safe integer");
}

#ifdef BOOST_SAFE_NUMBERS_DETAIL_STREAM_BOUNDED_FLOAT

// Reads a bounded_float into v. A number the standard extractor fails on throws std::domain_error
// when it is too large for the underlying type, or left a nonzero value outside the domain. It keeps
// failbit when the locale groups digits.
template <auto Min, auto Max, typename charT, typename traits>
void extract_bounded_float(std::basic_istream<charT, traits>& is, bounded_float<Min, Max>& v)
{
    using underlying_type = underlying_type_t<bounded_float<Min, Max>>;

    underlying_type temp {};
    is >> temp;

    if (!is.fail())
    {
        v = static_cast<bounded_float<Min, Max>>(temp);
        return;
    }

    constexpr auto min_raw {static_cast<underlying_type>(float_raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying_type>(float_raw_value(Max))};
    constexpr auto largest {std::numeric_limits<underlying_type>::max()};

    // Invalid text leaves 0; libc++ also fails on underflow and leaves the subnormal value
    const auto outside {!impl::is_true_zero(temp) && impl::outside_domain(temp, min_raw, max_raw)};

    // libstdc++ stores the largest finite value on overflow, which a bound may equal
    const auto above {temp >= largest && max_raw <= largest};
    const auto below {temp <= -largest && min_raw >= -largest};

    if ((outside || above || below) && std::use_facet<std::numpunct<charT>>(is.getloc()).grouping().empty())
    {
        is.clear(is.rdstate() & ~std::ios_base::failbit);
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "Value read from the stream is outside the range of the bounded safe float");
    }
}

#endif // BOOST_SAFE_NUMBERS_DETAIL_STREAM_BOUNDED_FLOAT

// Reads a value and assigns it only when the extraction succeeded. Leading whitespace is skipped
// (when skipws is set) before the unsigned negative guard looks at the first character.
BOOST_SAFE_NUMBERS_EXPORT template <typename charT, typename traits, library_type LibType>
auto operator>>(std::basic_istream<charT, traits>& is, LibType& v) -> std::basic_istream<charT, traits>&
{
    using underlying_type = underlying_type_t<LibType>;

    if constexpr (is_unsigned_library_type_v<LibType>)
    {
        const typename std::basic_istream<charT, traits>::sentry guard {is};

        if (!guard)
        {
            return is;
        }

        if (traits::eq_int_type(is.peek(), traits::to_int_type(static_cast<charT>('-'))))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "Attempting to construct negative value with unsigned safe integer");
        }
    }

    if constexpr (is_bounded_type_v<LibType> && std::is_integral_v<underlying_type>)
    {
        extract_bounded_integer(is, v);
    }
    #ifdef BOOST_SAFE_NUMBERS_DETAIL_STREAM_BOUNDED_FLOAT
    else if constexpr (is_bounded_type_v<LibType> && std::is_floating_point_v<underlying_type>)
    {
        extract_bounded_float(is, v);
    }
    #endif
    else if constexpr (std::is_same_v<underlying_type, std::uint8_t>)
    {
        std::uint32_t temp {};
        is >> temp;

        if (!is.fail())
        {
            if (temp > std::uint32_t{255U})
            {
                is.setstate(std::ios_base::failbit);
            }
            else
            {
                v = static_cast<LibType>(static_cast<std::uint8_t>(temp));
            }
        }
    }
    else if constexpr (std::is_same_v<underlying_type, std::int8_t>)
    {
        std::int32_t temp {};
        is >> temp;

        if (!is.fail())
        {
            if (temp < std::int32_t{-128} || temp > std::int32_t{127})
            {
                is.setstate(std::ios_base::failbit);
            }
            else
            {
                v = static_cast<LibType>(static_cast<std::int8_t>(temp));
            }
        }
    }
    else
    {
        underlying_type temp {};
        is >> temp;

        if (!is.fail())
        {
            v = static_cast<LibType>(temp);
        }
    }

    return is;
}

#ifdef _MSC_VER
#  pragma warning(pop)
#endif

BOOST_SAFE_NUMBERS_EXPORT template <typename charT, typename traits, library_type LibType>
auto operator<<(std::basic_ostream<charT, traits>& os, const LibType& v) -> std::basic_ostream<charT, traits>&
{
    using underlying_type = underlying_type_t<LibType>;

    const auto temp {static_cast<underlying_type>(v)};

    if constexpr (std::is_same_v<underlying_type, std::uint8_t>)
    {
        // Display the value, not the underlying representation like a carriage return
        os << static_cast<std::uint32_t>(temp);
    }
    else if constexpr (std::is_same_v<underlying_type, std::int8_t>)
    {
        os << static_cast<std::int32_t>(temp);
    }
    else
    {
        os << temp;
    }

    return os;
}

}  // namespace boost::safe_numbers::detail

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT using detail::operator<<;
BOOST_SAFE_NUMBERS_EXPORT using detail::operator>>;

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DETAIL_STREAM_BOUNDED_FLOAT

#endif // BOOST_SAFE_NUMBERS_IOSTREAM_HPP
