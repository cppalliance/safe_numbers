// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_LITERALS_HPP
#define BOOST_SAFE_NUMBERS_LITERALS_HPP

#include <boost/int128/literals.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/floats.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <limits>
#include <cstdint>

#endif

namespace boost::safe_numbers::detail {

#ifdef _MSC_VER
#  pragma warning(push)
#  pragma warning(disable:4702) // Unreachable code is only true with exceptions enabled
#endif

// Value of a hexadecimal digit, or 16 when the character is not one (this also rejects '.', 'p', '+', '-').
constexpr auto literal_digit_value(const char c) noexcept -> unsigned
{
    if (c >= '0' && c <= '9')
    {
        return static_cast<unsigned>(c - '0');
    }

    if (c >= 'a' && c <= 'f')
    {
        return static_cast<unsigned>(c - 'a') + 10U;
    }

    if (c >= 'A' && c <= 'F')
    {
        return static_cast<unsigned>(c - 'A') + 10U;
    }

    return 16U;
}

// Parses the token of a raw integer literal (decimal, 0x, 0b, octal, with ' separators) into a value of at most max_value.
// A token with a floating form throws std::invalid_argument; one above max_value, however long, throws std::overflow_error.
constexpr auto parse_literal_token(const char* str, const int128::uint128 max_value) -> int128::uint128
{
    auto base {10U};
    auto digits {0U};

    if (str[0] == '0')
    {
        if (str[1] == 'x' || str[1] == 'X')
        {
            base = 16U;
            str += 2;
        }
        else if (str[1] == 'b' || str[1] == 'B')
        {
            base = 2U;
            str += 2;
        }
        else
        {
            base = 8U;
            digits = 1U;
            ++str;
        }
    }

    // Overflow is checked per digit against max_value, so the accumulator never wraps
    const auto base_wide {int128::uint128{base}};
    const auto limit {max_value / base_wide};
    const auto limit_digit {static_cast<unsigned>(max_value % base_wide)};

    auto result {int128::uint128{0U}};
    auto overflow {false};
    auto invalid {false};

    for (; *str != '\0'; ++str)
    {
        if (*str == '\'')
        {
            continue;
        }

        const auto digit {literal_digit_value(*str)};

        if (digit >= base)
        {
            invalid = true;
            break;
        }

        ++digits;

        if (overflow)
        {
            continue;
        }

        if (result > limit || (result == limit && digit > limit_digit))
        {
            overflow = true;
        }
        else
        {
            result = result * base_wide + int128::uint128{digit};
        }
    }

    if (invalid || digits == 0U)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::invalid_argument, "Invalid conversion from literal");
    }

    if (overflow)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "Overflow detected in literal construction");
    }

    return result;
}

// Builds SafeInt from a literal token; the token is non-negative (a leading minus is the unary operator).
template <typename SafeInt>
constexpr auto make_integer_literal(const char* str) -> SafeInt
{
    using underlying = underlying_type_t<SafeInt>;

    constexpr auto max_value {static_cast<int128::uint128>(std::numeric_limits<underlying>::max())};

    return SafeInt{static_cast<underlying>(parse_literal_token(str, max_value))};
}

#ifdef _MSC_VER
#  pragma warning(pop)
#endif

} // namespace boost::safe_numbers::detail

namespace boost::safe_numbers::literals {

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_u8(const char* str) -> u8
{
    return detail::make_integer_literal<u8>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_u16(const char* str) -> u16
{
    return detail::make_integer_literal<u16>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_u32(const char* str) -> u32
{
    return detail::make_integer_literal<u32>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_u64(const char* str) -> u64
{
    return detail::make_integer_literal<u64>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_u128(const char* str) -> u128
{
    return detail::make_integer_literal<u128>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_i8(const char* str) -> i8
{
    return detail::make_integer_literal<i8>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_i16(const char* str) -> i16
{
    return detail::make_integer_literal<i16>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_i32(const char* str) -> i32
{
    return detail::make_integer_literal<i32>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_i64(const char* str) -> i64
{
    return detail::make_integer_literal<i64>(str);
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_i128(const char* str) -> i128
{
    return detail::make_integer_literal<i128>(str);
}

#ifdef _MSC_VER
#  pragma warning(push)
#  pragma warning(disable: 4756)
#endif

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_f32(const long double val) -> f32
{
    if (constexpr auto max_value {static_cast<long double>(std::numeric_limits<float>::max())}; val > max_value)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "Overflow detected in literal construction");
    }

    return static_cast<f32>(static_cast<float>(val));
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_f64(const long double val) -> f64
{
    if (constexpr auto max_value {static_cast<long double>(std::numeric_limits<double>::max())}; val > max_value)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "Overflow detected in literal construction");
    }

    return static_cast<f64>(static_cast<double>(val));
}

#ifdef _MSC_VER
#  pragma warning(pop)
#endif

}  // boost::safe_numbers::literals

#endif // BOOST_SAFE_NUMBERS_LITERALS_HPP
