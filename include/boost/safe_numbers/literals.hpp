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
#  pragma warning(disable:4324) // The alignment of uint128 pads literal_parse_result on ARM64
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

enum class literal_status
{
    ok,
    invalid,
    overflow
};

struct literal_parse_result
{
    int128::uint128 value;
    literal_status status;
};

// Parses the token of an integer literal (decimal, 0x, 0b, octal, with ' separators) into a value of at most max_value.
// It never throws: a floating form reports invalid; a value above max_value, however long the token, reports overflow.
constexpr auto parse_literal_token(const char* str, const int128::uint128 max_value) noexcept -> literal_parse_result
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

    for (; *str != '\0'; ++str)
    {
        if (*str == '\'')
        {
            continue;
        }

        const auto digit {literal_digit_value(*str)};

        if (digit >= base)
        {
            return literal_parse_result{int128::uint128{0U}, literal_status::invalid};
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

    if (digits == 0U)
    {
        return literal_parse_result{int128::uint128{0U}, literal_status::invalid};
    }

    return literal_parse_result{result, overflow ? literal_status::overflow : literal_status::ok};
}

// Largest value of the basis type of SafeInt, as the parser's limit
template <typename SafeInt>
inline constexpr auto literal_max_value {static_cast<int128::uint128>(std::numeric_limits<underlying_type_t<SafeInt>>::max())};

// Builds SafeInt from a literal token, throwing on an invalid or out of range token (raw literal form).
// The token is non-negative (a leading minus is the unary operator).
template <typename SafeInt>
constexpr auto make_integer_literal(const char* str) -> SafeInt
{
    using underlying = underlying_type_t<SafeInt>;

    const auto parsed {parse_literal_token(str, literal_max_value<SafeInt>)};

    if (parsed.status == literal_status::invalid)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::invalid_argument, "Invalid conversion from literal");
    }

    if (parsed.status == literal_status::overflow)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "Overflow detected in literal construction");
    }

    return SafeInt{static_cast<underlying>(parsed.value)};
}

// Numeric literal operator template form: the token is parsed into a constant, so a valid
// literal folds to its value. A floating or malformed token does not compile, and the throw
// is only reached for an oversized token.
template <typename SafeInt, char... Cs>
constexpr auto make_integer_literal_from_pack() -> SafeInt
{
    using underlying = underlying_type_t<SafeInt>;

    constexpr char token[] {Cs..., '\0'};
    constexpr auto parsed {parse_literal_token(token, literal_max_value<SafeInt>)};

    static_assert(parsed.status != literal_status::invalid,
                  "Floating or malformed token: an integer literal requires a decimal, hexadecimal, binary or octal integer");

    if constexpr (parsed.status == literal_status::overflow)
    {
        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "Overflow detected in literal construction");
    }

    return SafeInt{static_cast<underlying>(parsed.value)};
}

#ifdef _MSC_VER
#  pragma warning(pop)
#endif

} // namespace boost::safe_numbers::detail

namespace boost::safe_numbers::literals {

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_u8() -> u8
{
    return detail::make_integer_literal_from_pack<u8, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_u16() -> u16
{
    return detail::make_integer_literal_from_pack<u16, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_u32() -> u32
{
    return detail::make_integer_literal_from_pack<u32, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_u64() -> u64
{
    return detail::make_integer_literal_from_pack<u64, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT constexpr auto operator ""_u128(const char* str) -> u128
{
    return detail::make_integer_literal<u128>(str);
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_i8() -> i8
{
    return detail::make_integer_literal_from_pack<i8, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_i16() -> i16
{
    return detail::make_integer_literal_from_pack<i16, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_i32() -> i32
{
    return detail::make_integer_literal_from_pack<i32, Cs...>();
}

BOOST_SAFE_NUMBERS_EXPORT template <char... Cs>
constexpr auto operator ""_i64() -> i64
{
    return detail::make_integer_literal_from_pack<i64, Cs...>();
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
