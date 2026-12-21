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

#endif // ifdef BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers::detail {

#ifdef _MSC_VER
#  pragma warning(push)
#  pragma warning(disable:4702) // Unreachable code is only true with exceptions enabled
#endif

// Reports an 8-bit value that does not fit the target: a bounded target throws its domain error,
// every other target sets failbit and is left unmodified
template <typename LibType, typename charT, typename traits>
void report_extraction_out_of_range(std::basic_istream<charT, traits>& is)
{
    if constexpr (is_bounded_type_v<LibType>)
    {
        static_cast<void>(is);
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "Value read from the stream is outside the range of the bounded safe integer");
    }
    else
    {
        is.setstate(std::ios_base::failbit);
    }
}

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

    if constexpr (std::is_same_v<underlying_type, std::uint8_t>)
    {
        std::uint32_t temp {};
        is >> temp;

        if (!is.fail())
        {
            if (temp > std::uint32_t{255U})
            {
                report_extraction_out_of_range<LibType>(is);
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
                report_extraction_out_of_range<LibType>(is);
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

using detail::operator<<;
using detail::operator>>;

} // namespace boost::safe_numbers

#endif // BOOST_SAFE_NUMBERS_IOSTREAM_HPP
