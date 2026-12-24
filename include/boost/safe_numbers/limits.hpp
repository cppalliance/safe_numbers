// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_LIMITS_HPP
#define BOOST_SAFE_NUMBERS_LIMITS_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/floats.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <limits>

#endif // ifdef BOOST_SAFE_NUMBERS_BUILD_MODULE

// has_denorm and has_denorm_loss are deprecated in C++23 but remain members of std::numeric_limits.
// They are kept in every language mode and the deprecation warning is silenced around them.
#if defined(__clang__)
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN _Pragma("clang diagnostic push") _Pragma("clang diagnostic ignored \"-Wdeprecated-declarations\"")
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END _Pragma("clang diagnostic pop")
#elif defined(__GNUC__)
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN _Pragma("GCC diagnostic push") _Pragma("GCC diagnostic ignored \"-Wdeprecated-declarations\"")
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END _Pragma("GCC diagnostic pop")
#elif defined(_MSC_VER)
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN __pragma(warning(push)) __pragma(warning(disable : 4996))
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END __pragma(warning(pop))
#else
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN
#  define BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END
#endif

namespace boost::safe_numbers::detail {

template <typename T>
struct numeric_limits_impl
{
    using basis_type = underlying_type_t<T>;

    static constexpr bool is_specialized = std::numeric_limits<basis_type>::is_specialized;
    static constexpr bool is_signed = std::numeric_limits<basis_type>::is_signed;
    static constexpr bool is_integer = std::numeric_limits<basis_type>::is_integer;
    static constexpr bool is_exact = std::numeric_limits<basis_type>::is_exact;
    static constexpr bool has_infinity = std::numeric_limits<basis_type>::has_infinity;
    static constexpr bool has_quiet_NaN = std::numeric_limits<basis_type>::has_quiet_NaN;
    static constexpr bool has_signaling_NaN = std::numeric_limits<basis_type>::has_signaling_NaN;

    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN
    static constexpr std::float_denorm_style has_denorm = std::numeric_limits<basis_type>::has_denorm;
    static constexpr bool has_denorm_loss = std::numeric_limits<basis_type>::has_denorm_loss;
    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END

    static constexpr std::float_round_style round_style = std::numeric_limits<basis_type>::round_style;
    static constexpr bool is_iec559 = std::numeric_limits<basis_type>::is_iec559;
    static constexpr bool is_bounded = std::numeric_limits<basis_type>::is_bounded;
    static constexpr bool is_modulo = std::numeric_limits<basis_type>::is_modulo;
    static constexpr int digits = std::numeric_limits<basis_type>::digits;
    static constexpr int digits10 = std::numeric_limits<basis_type>::digits10;
    static constexpr int max_digits10 = std::numeric_limits<basis_type>::max_digits10;
    static constexpr int radix = std::numeric_limits<basis_type>::radix;
    static constexpr int min_exponent = std::numeric_limits<basis_type>::min_exponent;
    static constexpr int min_exponent10 = std::numeric_limits<basis_type>::min_exponent10;
    static constexpr int max_exponent = std::numeric_limits<basis_type>::max_exponent;
    static constexpr int max_exponent10 = std::numeric_limits<basis_type>::max_exponent10;
    static constexpr bool traps = std::numeric_limits<basis_type>::traps;
    static constexpr bool tinyness_before = std::numeric_limits<basis_type>::tinyness_before;

    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T min() { return T{std::numeric_limits<basis_type>::min()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T max() { return T{std::numeric_limits<basis_type>::max()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T lowest() { return T{std::numeric_limits<basis_type>::lowest()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T epsilon() { return T{std::numeric_limits<basis_type>::epsilon()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T round_error() { return T{std::numeric_limits<basis_type>::round_error() }; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T infinity() { return T{std::numeric_limits<basis_type>::infinity()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T quiet_NaN() { return T{std::numeric_limits<basis_type>::quiet_NaN()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T signaling_NaN() { return T{std::numeric_limits<basis_type>::signaling_NaN()}; }
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr T denorm_min() { return T{std::numeric_limits<basis_type>::denorm_min()}; }
};

} // namespace boost::safe_numbers::detail

namespace std {

#ifdef __clang__
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wmismatched-tags"
#endif

template <typename BasisType, auto ErrorPolicy>
class numeric_limits<boost::safe_numbers::detail::unsigned_integer_basis<BasisType, ErrorPolicy>> :
    public boost::safe_numbers::detail::numeric_limits_impl<boost::safe_numbers::detail::unsigned_integer_basis<BasisType, ErrorPolicy>> {};

template <typename BasisType, auto ErrorPolicy>
class numeric_limits<boost::safe_numbers::detail::signed_integer_basis<BasisType, ErrorPolicy>> :
    public boost::safe_numbers::detail::numeric_limits_impl<boost::safe_numbers::detail::signed_integer_basis<BasisType, ErrorPolicy>> {};

template <typename BasisType, auto ErrorPolicy>
class numeric_limits<boost::safe_numbers::detail::float_basis<BasisType, ErrorPolicy>> :
    public boost::safe_numbers::detail::numeric_limits_impl<boost::safe_numbers::detail::float_basis<BasisType, ErrorPolicy>> {};

template <auto Min, auto Max>
class numeric_limits<boost::safe_numbers::bounded_uint<Min, Max>>
{
    using type = boost::safe_numbers::bounded_uint<Min, Max>;
    using underlying_type = boost::safe_numbers::detail::underlying_type_t<type>;

public:
    static constexpr bool is_specialized = std::numeric_limits<underlying_type>::is_specialized;
    static constexpr bool is_signed = std::numeric_limits<underlying_type>::is_signed;
    static constexpr bool is_integer = std::numeric_limits<underlying_type>::is_integer;
    static constexpr bool is_exact = std::numeric_limits<underlying_type>::is_exact;
    static constexpr bool has_infinity = std::numeric_limits<underlying_type>::has_infinity;
    static constexpr bool has_quiet_NaN = std::numeric_limits<underlying_type>::has_quiet_NaN;
    static constexpr bool has_signaling_NaN = std::numeric_limits<underlying_type>::has_signaling_NaN;

    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN
    static constexpr std::float_denorm_style has_denorm = std::numeric_limits<underlying_type>::has_denorm;
    static constexpr bool has_denorm_loss = std::numeric_limits<underlying_type>::has_denorm_loss;
    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END

    static constexpr std::float_round_style round_style = std::numeric_limits<underlying_type>::round_style;
    static constexpr bool is_iec559 = std::numeric_limits<underlying_type>::is_iec559;
    static constexpr bool is_bounded = std::numeric_limits<underlying_type>::is_bounded;
    static constexpr bool is_modulo = std::numeric_limits<underlying_type>::is_modulo;
    static constexpr int digits = std::numeric_limits<underlying_type>::digits;
    static constexpr int digits10 = std::numeric_limits<underlying_type>::digits10;
    static constexpr int max_digits10 = std::numeric_limits<underlying_type>::max_digits10;
    static constexpr int radix = std::numeric_limits<underlying_type>::radix;
    static constexpr int min_exponent = std::numeric_limits<underlying_type>::min_exponent;
    static constexpr int min_exponent10 = std::numeric_limits<underlying_type>::min_exponent10;
    static constexpr int max_exponent = std::numeric_limits<underlying_type>::max_exponent;
    static constexpr int max_exponent10 = std::numeric_limits<underlying_type>::max_exponent10;
    static constexpr bool traps = std::numeric_limits<underlying_type>::traps;
    static constexpr bool tinyness_before = std::numeric_limits<underlying_type>::tinyness_before;

    // The bound is folded to a constant first: Clang aligns the object of a class type template argument to 8 bytes
    // only, so an unoptimized read of a 128-bit bound from it faults on x86-64
    static constexpr type min()
    {
        constexpr auto bound {static_cast<underlying_type>(boost::safe_numbers::detail::raw_value(Min))};
        return type{bound};
    }

    static constexpr type max()
    {
        constexpr auto bound {static_cast<underlying_type>(boost::safe_numbers::detail::raw_value(Max))};
        return type{bound};
    }

    static constexpr type lowest() { return min(); }
    static constexpr type epsilon() { return min(); }
    static constexpr type round_error() { return min(); }
    static constexpr type infinity() { return min(); }
    static constexpr type quiet_NaN() { return min(); }
    static constexpr type signaling_NaN() { return min(); }
    static constexpr type denorm_min() { return min(); }
};

template <auto Min, auto Max>
class numeric_limits<boost::safe_numbers::bounded_int<Min, Max>>
{
    using type = boost::safe_numbers::bounded_int<Min, Max>;
    using underlying_type = boost::safe_numbers::detail::underlying_type_t<type>;

public:
    static constexpr bool is_specialized = std::numeric_limits<underlying_type>::is_specialized;
    static constexpr bool is_signed = true;
    static constexpr bool is_integer = true;
    static constexpr bool is_exact = std::numeric_limits<underlying_type>::is_exact;
    static constexpr bool has_infinity = std::numeric_limits<underlying_type>::has_infinity;
    static constexpr bool has_quiet_NaN = std::numeric_limits<underlying_type>::has_quiet_NaN;
    static constexpr bool has_signaling_NaN = std::numeric_limits<underlying_type>::has_signaling_NaN;

    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN
    static constexpr std::float_denorm_style has_denorm = std::numeric_limits<underlying_type>::has_denorm;
    static constexpr bool has_denorm_loss = std::numeric_limits<underlying_type>::has_denorm_loss;
    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END

    static constexpr std::float_round_style round_style = std::numeric_limits<underlying_type>::round_style;
    static constexpr bool is_iec559 = std::numeric_limits<underlying_type>::is_iec559;
    static constexpr bool is_bounded = std::numeric_limits<underlying_type>::is_bounded;
    static constexpr bool is_modulo = std::numeric_limits<underlying_type>::is_modulo;
    static constexpr int digits = std::numeric_limits<underlying_type>::digits;
    static constexpr int digits10 = std::numeric_limits<underlying_type>::digits10;
    static constexpr int max_digits10 = std::numeric_limits<underlying_type>::max_digits10;
    static constexpr int radix = std::numeric_limits<underlying_type>::radix;
    static constexpr int min_exponent = std::numeric_limits<underlying_type>::min_exponent;
    static constexpr int min_exponent10 = std::numeric_limits<underlying_type>::min_exponent10;
    static constexpr int max_exponent = std::numeric_limits<underlying_type>::max_exponent;
    static constexpr int max_exponent10 = std::numeric_limits<underlying_type>::max_exponent10;
    static constexpr bool traps = std::numeric_limits<underlying_type>::traps;
    static constexpr bool tinyness_before = std::numeric_limits<underlying_type>::tinyness_before;

    static constexpr type min()
    {
        constexpr auto bound {static_cast<underlying_type>(boost::safe_numbers::detail::signed_raw_value(Min))};
        return type{bound};
    }

    static constexpr type max()
    {
        constexpr auto bound {static_cast<underlying_type>(boost::safe_numbers::detail::signed_raw_value(Max))};
        return type{bound};
    }

    static constexpr type lowest() { return min(); }
    static constexpr type epsilon() { return min(); }
    static constexpr type round_error() { return min(); }
    static constexpr type infinity() { return min(); }
    static constexpr type quiet_NaN() { return min(); }
    static constexpr type signaling_NaN() { return min(); }
    static constexpr type denorm_min() { return min(); }
};

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

template <auto Min, auto Max>
class numeric_limits<boost::safe_numbers::bounded_float<Min, Max>>
{
    using type = boost::safe_numbers::bounded_float<Min, Max>;
    using underlying_type = boost::safe_numbers::detail::underlying_type_t<type>;

public:
    static constexpr bool is_specialized = std::numeric_limits<underlying_type>::is_specialized;
    static constexpr bool is_signed = std::numeric_limits<underlying_type>::is_signed;
    static constexpr bool is_integer = false;
    static constexpr bool is_exact = false;
    static constexpr bool has_infinity = false;
    static constexpr bool has_quiet_NaN = false;
    static constexpr bool has_signaling_NaN = false;

    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN
    static constexpr std::float_denorm_style has_denorm = std::numeric_limits<underlying_type>::has_denorm;
    static constexpr bool has_denorm_loss = std::numeric_limits<underlying_type>::has_denorm_loss;
    BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END

    static constexpr std::float_round_style round_style = std::numeric_limits<underlying_type>::round_style;
    static constexpr bool is_iec559 = false;
    static constexpr bool is_bounded = true;
    static constexpr bool is_modulo = false;
    static constexpr int digits = std::numeric_limits<underlying_type>::digits;
    static constexpr int digits10 = std::numeric_limits<underlying_type>::digits10;
    static constexpr int max_digits10 = std::numeric_limits<underlying_type>::max_digits10;
    static constexpr int radix = std::numeric_limits<underlying_type>::radix;
    static constexpr int min_exponent = std::numeric_limits<underlying_type>::min_exponent;
    static constexpr int min_exponent10 = std::numeric_limits<underlying_type>::min_exponent10;
    static constexpr int max_exponent = std::numeric_limits<underlying_type>::max_exponent;
    static constexpr int max_exponent10 = std::numeric_limits<underlying_type>::max_exponent10;
    static constexpr bool traps = std::numeric_limits<underlying_type>::traps;
    static constexpr bool tinyness_before = std::numeric_limits<underlying_type>::tinyness_before;

    static constexpr type min()
    {
        constexpr auto bound {static_cast<underlying_type>(boost::safe_numbers::detail::float_raw_value(Min))};
        return type{bound};
    }

    static constexpr type max()
    {
        constexpr auto bound {static_cast<underlying_type>(boost::safe_numbers::detail::float_raw_value(Max))};
        return type{bound};
    }

    static constexpr type lowest() { return min(); }
    static constexpr type epsilon() { return min(); }
    static constexpr type round_error() { return min(); }
    static constexpr type infinity() { return min(); }
    static constexpr type quiet_NaN() { return min(); }
    static constexpr type signaling_NaN() { return min(); }
    static constexpr type denorm_min() { return min(); }
};

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

#ifdef __clang__
#  pragma clang diagnostic pop
#endif

} // namespace std

#undef BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_BEGIN
#undef BOOST_SAFE_NUMBERS_LIMITS_DEPRECATED_END

#endif // BOOST_SAFE_NUMBERS_LIMITS_HPP
