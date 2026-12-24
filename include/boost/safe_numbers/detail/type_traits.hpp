// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_TYPE_TRAITS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_TYPE_TRAITS_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/compile_assert_operands.hpp>
#include <boost/int128/int128.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <concepts>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

#endif // ifdef BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers::detail {

// is_fundamental_unsigned_integral

namespace impl {

template <typename T, typename... Types>
inline constexpr bool is_any_of_v {(std::is_same_v<T, Types> || ...)};

// Listed by type: std::is_unsigned and std::is_signed would also admit bool, the character
// types, the floating types, and _BitInt
template <typename T>
struct is_fundamental_unsigned_integral : std::bool_constant<is_any_of_v<std::remove_cv_t<T>,
    unsigned char, unsigned short, unsigned int, unsigned long, unsigned long long,
    #ifdef BOOST_INT128_HAS_INT128
    int128::detail::builtin_u128,
    #endif
    int128::uint128>> {};

template <typename T>
struct is_fundamental_signed_integral : std::bool_constant<is_any_of_v<std::remove_cv_t<T>,
    signed char, short, int, long, long long,
    #ifdef BOOST_INT128_HAS_INT128
    int128::detail::builtin_i128,
    #endif
    int128::int128>> {};

template <typename T>
struct is_compatible_float_type : std::bool_constant<std::is_same_v<float, std::remove_cv_t<T>> || std::is_same_v<double, std::remove_cv_t<T>>> {};

} // namespace impl

template <typename T>
inline constexpr bool is_fundamental_unsigned_integral_v = impl::is_fundamental_unsigned_integral<T>::value;

template <typename T>
concept fundamental_unsigned_integral = is_fundamental_unsigned_integral_v<T>;

template <typename T>
inline constexpr bool is_fundamental_signed_integral_v = impl::is_fundamental_signed_integral<T>::value;

template <typename T>
concept fundamental_signed_integral = is_fundamental_signed_integral_v<T>;

// Range checks between any two of the integer types above. The int128 types convert implicitly
// to and from the built-in types, so a plain mixed comparison compiles and can be wrong;
// std::cmp_less accepts neither them nor device code

template <typename T>
concept fundamental_integer = fundamental_unsigned_integral<T> || fundamental_signed_integral<T>;

// True when every value of From is also a value of To
template <fundamental_integer From, fundamental_integer To>
inline constexpr bool all_values_fit_v {fundamental_signed_integral<From> == fundamental_signed_integral<To> ?
    sizeof(From) <= sizeof(To) :
    fundamental_signed_integral<To> && sizeof(From) < sizeof(To)};

template <fundamental_integer T>
BOOST_SAFE_NUMBERS_HOST_DEVICE BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_CONVERSION constexpr auto is_negative_integer(const T value) noexcept -> bool
{
    if constexpr (fundamental_signed_integral<T>)
    {
        return value < T{0};
    }
    else
    {
        static_cast<void>(value);
        return false;
    }
}

// lhs < rhs by value
template <fundamental_integer T, fundamental_integer U>
BOOST_SAFE_NUMBERS_HOST_DEVICE BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_CONVERSION constexpr auto integer_less(const T lhs, const U rhs) noexcept -> bool
{
    // Wide enough for the two's complement pattern of every value of both types
    using pattern_type = std::conditional_t<(sizeof(T) <= sizeof(std::uint64_t) && sizeof(U) <= sizeof(std::uint64_t)),
                                            std::uint64_t, int128::uint128>;

    const auto lhs_negative {is_negative_integer(lhs)};
    if (lhs_negative != is_negative_integer(rhs))
    {
        return lhs_negative;
    }

    // With equal signs the patterns order like the values
    return static_cast<pattern_type>(lhs) < static_cast<pattern_type>(rhs);
}

// The int128 limits stand in for the built-in 128-bit types, which some standard libraries
// leave without a numeric_limits specialization in strict mode
template <fundamental_integer T>
using limits_type_t = std::conditional_t<sizeof(T) != sizeof(int128::uint128), std::remove_cv_t<T>,
                          std::conditional_t<fundamental_signed_integral<T>, int128::int128, int128::uint128>>;

// True when value is also a value of To
template <fundamental_integer To, fundamental_integer From>
BOOST_SAFE_NUMBERS_HOST_DEVICE BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_CONVERSION constexpr auto integer_fits(const From value) noexcept -> bool
{
    if constexpr (all_values_fit_v<From, To>)
    {
        static_cast<void>(value);
        return true;
    }
    else
    {
        constexpr auto min_value {static_cast<std::remove_cv_t<To>>(std::numeric_limits<limits_type_t<To>>::min())};
        constexpr auto max_value {static_cast<std::remove_cv_t<To>>(std::numeric_limits<limits_type_t<To>>::max())};

        return !integer_less(value, min_value) && !integer_less(max_value, value);
    }
}

// One literal per pair: device code can not concatenate strings
#define BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, TO_TYPE, TO_NAME)                                                 \
    if constexpr (std::is_same_v<To, TO_TYPE>)                                                                         \
    {                                                                                                                  \
        return overflow ? "Overflow in " FROM_NAME " to " TO_NAME " conversion"                                        \
                        : "Underflow in " FROM_NAME " to " TO_NAME " conversion";                                      \
    }

#define BOOST_SAFE_NUMBERS_CONVERSION_MSGS(FROM_TYPE, FROM_NAME)                                                       \
    if constexpr (std::is_same_v<From, FROM_TYPE>)                                                                     \
    {                                                                                                                  \
        BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::uint8_t, "u8")                                               \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::uint16_t, "u16")                                        \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::uint32_t, "u32")                                        \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::uint64_t, "u64")                                        \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, int128::uint128, "u128")                                     \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::int8_t, "i8")                                           \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::int16_t, "i16")                                         \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::int32_t, "i32")                                         \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, std::int64_t, "i64")                                         \
        else BOOST_SAFE_NUMBERS_CONVERSION_MSG(FROM_NAME, int128::int128, "i128")                                      \
        else                                                                                                           \
        {                                                                                                              \
            static_cast<void>(overflow);                                                                               \
            return "Value out of range in integer conversion";                                                         \
        }                                                                                                              \
    }

// The fixed width type of the same size and signedness, which names long, long long and the
// built-in 128-bit types
template <fundamental_integer T>
using message_type_t = std::conditional_t<fundamental_signed_integral<T>,
    std::conditional_t<sizeof(T) == sizeof(std::int8_t), std::int8_t,
        std::conditional_t<sizeof(T) == sizeof(std::int16_t), std::int16_t,
            std::conditional_t<sizeof(T) == sizeof(std::int32_t), std::int32_t,
                std::conditional_t<sizeof(T) == sizeof(std::int64_t), std::int64_t, int128::int128>>>>,
    std::conditional_t<sizeof(T) == sizeof(std::uint8_t), std::uint8_t,
        std::conditional_t<sizeof(T) == sizeof(std::uint16_t), std::uint16_t,
            std::conditional_t<sizeof(T) == sizeof(std::uint32_t), std::uint32_t,
                std::conditional_t<sizeof(T) == sizeof(std::uint64_t), std::uint64_t, int128::uint128>>>>>;

// Message of a failed range check: overflow for a value above the destination, underflow below
template <fundamental_integer Source, fundamental_integer Destination>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto conversion_msg(const bool overflow) noexcept -> const char*
{
    using From = message_type_t<Source>;
    using To = message_type_t<Destination>;

    BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::uint8_t, "u8")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::uint16_t, "u16")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::uint32_t, "u32")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::uint64_t, "u64")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(int128::uint128, "u128")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::int8_t, "i8")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::int16_t, "i16")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::int32_t, "i32")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(std::int64_t, "i64")
    else BOOST_SAFE_NUMBERS_CONVERSION_MSGS(int128::int128, "i128")
    else
    {
        static_cast<void>(overflow);
        return "Value out of range in integer conversion";
    }
}

#undef BOOST_SAFE_NUMBERS_CONVERSION_MSGS
#undef BOOST_SAFE_NUMBERS_CONVERSION_MSG

// value as a To, which throws std::domain_error when To can not hold it
template <fundamental_integer To, fundamental_integer From>
BOOST_SAFE_NUMBERS_HOST_DEVICE BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_CONVERSION constexpr auto convert_integer(const From value)
    noexcept(all_values_fit_v<From, To>) -> To
{
    if constexpr (!all_values_fit_v<From, To>)
    {
        if (!integer_fits<To>(value)) [[unlikely]]
        {
            const auto msg {conversion_msg<From, To>(!is_negative_integer(value))};

            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error(msg)); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, msg);
            }
        }
    }

    return static_cast<To>(value);
}

template <typename T>
inline constexpr bool is_compatible_float_type = impl::is_compatible_float_type<T>::value;

template <typename T>
concept compatible_float_type = is_compatible_float_type<T>;

// Which family of basis template a type-level error policy is validated against
enum class basis_kind
{
    unsigned_integer,
    signed_integer,
    floating_point
};

// True when the NTTP is an overflow_policy enumerator. Every comparison against
// an enumerator must sit behind this check because comparing a non-enum NTTP
// against overflow_policy would be ill-formed rather than false.
template <auto Policy>
inline constexpr bool is_overflow_policy_v = std::is_same_v<std::remove_cv_t<decltype(Policy)>, overflow_policy>;

// True when the NTTP is a user defined handler object rather than an
// overflow_policy enumerator. The handler interface is validated separately
// by the error_handler_for concept.
template <auto Policy>
inline constexpr bool is_user_handler_v = std::is_class_v<std::remove_cv_t<decltype(Policy)>>;

// A user defined handler is a stateless class whose on_error is callable on a
// const object with the error kind, a defined fallback value (the wrapped
// integer result, the dividend, or the raw IEEE 754 result), and the
// diagnostic message. Whatever it returns becomes the operation's result.
template <typename Handler, typename T>
concept error_handler_for = std::is_empty_v<Handler> &&
    requires(const Handler handler, const T value, const char* msg)
    {
        { handler.on_error(error_kind::overflow, value, msg) } -> std::same_as<T>;
    };

// Compares a policy NTTP against an enumerator, funneled so that user handler
// objects compare unequal instead of making the comparison ill-formed.
// consteval, so uses in runtime conditions fold to a constant.
template <auto Policy>
consteval auto policy_equals(const overflow_policy policy) noexcept -> bool
{
    if constexpr (is_overflow_policy_v<Policy>)
    {
        return Policy == policy;
    }
    else
    {
        return false;
    }
}

// noexcept specification for operations whose only error is overflow or
// underflow (add, sub, mul, shifts, increment, decrement, unary minus, and
// every float operator): throwing throws, saturate and strict do not, and a
// user handler propagates the noexcept of its on_error.
template <auto Policy, typename T>
consteval auto policy_is_nothrow_arith() noexcept -> bool
{
    if constexpr (is_overflow_policy_v<Policy>)
    {
        return Policy != overflow_policy::throw_exception;
    }
    else
    {
        return noexcept(Policy.on_error(error_kind::overflow, T{}, static_cast<const char*>(nullptr)));
    }
}

// noexcept specification for integer division and modulo, where division by
// zero throws under both throw_exception and saturate.
template <auto Policy, typename T>
consteval auto policy_is_nothrow_div() noexcept -> bool
{
    if constexpr (is_overflow_policy_v<Policy>)
    {
        return Policy == overflow_policy::strict;
    }
    else
    {
        return noexcept(Policy.on_error(error_kind::divide_by_zero, T{}, static_cast<const char*>(nullptr)));
    }
}

// True when two policy NTTPs differ, without requiring comparability between
// unrelated handler types. Handlers are stateless, so same type means equal.
template <auto LHSPolicy, auto RHSPolicy>
consteval auto policies_differ() noexcept -> bool
{
    if constexpr (!std::is_same_v<decltype(LHSPolicy), decltype(RHSPolicy)>)
    {
        return true;
    }
    else if constexpr (is_overflow_policy_v<LHSPolicy>)
    {
        return LHSPolicy != RHSPolicy;
    }
    else
    {
        return false;
    }
}

// Policies whose result is not the operand type (pair, optional, or a wider type)
// can never live in the type itself; they remain free functions.
template <auto Policy>
consteval auto is_value_returning_policy() noexcept -> bool
{
    if constexpr (is_overflow_policy_v<Policy>)
    {
        return Policy == overflow_policy::overflow_tuple ||
               Policy == overflow_policy::checked ||
               Policy == overflow_policy::widen;
    }
    else
    {
        return false;
    }
}

// The subset of overflow_policy values allowed as a type-level policy for the
// given basis kind: throw_exception and saturate everywhere, strict only for integers.
template <auto Policy>
consteval auto is_valid_type_policy(const basis_kind kind) noexcept -> bool
{
    if constexpr (is_overflow_policy_v<Policy>)
    {
        // One expression rather than an if on a constant condition, which MSVC rejects
        // under /W4 /WX (C4127)
        return Policy == overflow_policy::throw_exception ||
               Policy == overflow_policy::saturate ||
               (Policy == overflow_policy::strict && kind != basis_kind::floating_point);
    }
    else
    {
        return false;
    }
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy = overflow_policy::throw_exception>
class unsigned_integer_basis;

template <fundamental_signed_integral BasisType, auto ErrorPolicy = overflow_policy::throw_exception>
class signed_integer_basis;

template <compatible_float_type BasisType, auto ErrorPolicy = overflow_policy::throw_exception>
class float_basis;

// Maps the type argument of the basic_* alias templates onto the basis NTTP:
// the tag types select the built-in enum policies and any other type is a user
// defined handler passed by value.
template <typename ErrorHandler>
inline constexpr auto type_policy_v = ErrorHandler{};

template <>
inline constexpr auto type_policy_v<throwing> = overflow_policy::throw_exception;

template <>
inline constexpr auto type_policy_v<saturating> = overflow_policy::saturate;

template <>
inline constexpr auto type_policy_v<strict> = overflow_policy::strict;

// is_unsigned_library_type (base + unsigned_integer_basis specialization)

namespace impl {

template <typename>
struct is_unsigned_library_type : std::false_type {};

template <typename>
struct is_signed_library_type : std::false_type {};

template <typename>
struct is_float_library_type : std::false_type {};

template <typename T, auto ErrorPolicy>
struct is_unsigned_library_type<unsigned_integer_basis<T, ErrorPolicy>> : std::true_type {};

template <typename T, auto ErrorPolicy>
struct is_signed_library_type<signed_integer_basis<T, ErrorPolicy>> : std::true_type {};

template <typename T, auto ErrorPolicy>
struct is_float_library_type<float_basis<T, ErrorPolicy>> : std::true_type {};

} // namespace impl

template <typename T>
inline constexpr bool is_unsigned_library_type_v = impl::is_unsigned_library_type<T>::value;

template <typename T>
inline constexpr bool is_signed_library_type_v = impl::is_signed_library_type<T>::value;

template <typename T>
inline constexpr bool is_float_library_type_v = impl::is_float_library_type<T>::value;

// underlying type trait (base + unsigned_integer_basis specialization)

namespace impl {

template <typename T>
struct underlying
{
    using type = std::remove_cv_t<std::remove_reference_t<T>>;
};

template <typename T, auto ErrorPolicy>
struct underlying<unsigned_integer_basis<T, ErrorPolicy>>
{
    using type = T;
};

template <typename T, auto ErrorPolicy>
struct underlying<signed_integer_basis<T, ErrorPolicy>>
{
    using type = T;
};

template <typename T, auto ErrorPolicy>
struct underlying<float_basis<T, ErrorPolicy>>
{
    using type = T;
};

} // namespace impl

// GCC 11 and 12 report the type of a class type template argument as const
template <typename T>
using underlying_type_t = typename impl::underlying<std::remove_cvref_t<T>>::type;

// valid_bound concept

template <typename T>
concept valid_bound = !std::is_same_v<std::remove_cv_t<T>, bool> &&
                      (is_unsigned_library_type_v<std::remove_cv_t<T>> || is_fundamental_unsigned_integral_v<T>);

// raw_value function

template <typename T>
    requires valid_bound<T>
constexpr auto raw_value(T val) noexcept
{
    if constexpr (is_unsigned_library_type_v<T>)
    {
        return static_cast<underlying_type_t<T>>(val);
    }
    else
    {
        return val;
    }
}

// valid_signed_bound concept

template <typename T>
concept valid_signed_bound = !std::is_same_v<std::remove_cv_t<T>, bool> &&
                      (is_signed_library_type_v<std::remove_cv_t<T>> || is_fundamental_signed_integral_v<T>);

// signed_raw_value function

template <typename T>
    requires valid_signed_bound<T>
constexpr auto signed_raw_value(T val) noexcept
{
    if constexpr (is_signed_library_type_v<T>)
    {
        return static_cast<underlying_type_t<T>>(val);
    }
    else
    {
        return val;
    }
}

// valid_float_bound concept

template <typename T>
concept valid_float_bound = is_compatible_float_type<T> || is_float_library_type_v<T>;

// float_raw_value function

template <typename T>
    requires valid_float_bound<T>
constexpr auto float_raw_value(T val) noexcept
{
    if constexpr (is_float_library_type_v<T>)
    {
        return static_cast<underlying_type_t<T>>(val);
    }
    else
    {
        return val;
    }
}

} // namespace boost::safe_numbers::detail

// Constrained forward declaration of bounded_uint
namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
class bounded_uint;

} // namespace boost::safe_numbers

// Constrained forward declaration of bounded_int
namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
class bounded_int;

} // namespace boost::safe_numbers

// Constrained forward declaration of bounded_float (requires float NTTP support)
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <auto Min, auto Max>
    requires (detail::valid_float_bound<decltype(Min)> &&
              detail::valid_float_bound<decltype(Max)> &&
              std::is_same_v<decltype(Min), decltype(Max)> &&
              detail::float_raw_value(Min) == detail::float_raw_value(Min) &&
              detail::float_raw_value(Max) == detail::float_raw_value(Max) &&
              detail::float_raw_value(Max) > detail::float_raw_value(Min))
class bounded_float;

} // namespace boost::safe_numbers

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

// bounded_uint specialization of is_unsigned_library_type
namespace boost::safe_numbers::detail::impl {

template <auto Min, auto Max>
struct is_unsigned_library_type<bounded_uint<Min, Max>> : std::true_type {};

} // namespace boost::safe_numbers::detail::impl

// bounded_int specialization of is_signed_library_type
namespace boost::safe_numbers::detail::impl {

template <auto Min, auto Max>
struct is_signed_library_type<bounded_int<Min, Max>> : std::true_type {};

} // namespace boost::safe_numbers::detail::impl

// bounded_float specialization of is_float_library_type
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

namespace boost::safe_numbers::detail::impl {

template <auto Min, auto Max>
struct is_float_library_type<bounded_float<Min, Max>> : std::true_type {};

} // namespace boost::safe_numbers::detail::impl

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

// is_bounded_type trait
namespace boost::safe_numbers::detail {

namespace impl {

template <typename>
struct is_bounded_type : std::false_type {};

template <auto Min, auto Max>
struct is_bounded_type<bounded_uint<Min, Max>> : std::true_type {};

template <auto Min, auto Max>
struct is_bounded_type<bounded_int<Min, Max>> : std::true_type {};

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
template <auto Min, auto Max>
struct is_bounded_type<bounded_float<Min, Max>> : std::true_type {};
#endif

} // namespace impl

template <typename T>
inline constexpr bool is_bounded_type_v = impl::is_bounded_type<T>::value;

// is_library_type

namespace impl {

template <typename>
struct is_library_type : std::false_type {};

template <typename T, auto ErrorPolicy>
struct is_library_type<unsigned_integer_basis<T, ErrorPolicy>> : std::true_type {};

template <typename T, auto ErrorPolicy>
struct is_library_type<signed_integer_basis<T, ErrorPolicy>> : std::true_type {};

template <typename T, auto ErrorPolicy>
struct is_library_type<float_basis<T, ErrorPolicy>> : std::true_type {};

template <auto Min, auto Max>
struct is_library_type<bounded_uint<Min, Max>> : std::true_type {};

template <auto Min, auto Max>
struct is_library_type<bounded_int<Min, Max>> : std::true_type {};

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
template <auto Min, auto Max>
struct is_library_type<bounded_float<Min, Max>> : std::true_type {};
#endif

template <typename>
struct is_integral_library_type : std::false_type {};

template <typename T, auto ErrorPolicy>
struct is_integral_library_type<unsigned_integer_basis<T, ErrorPolicy>> : std::true_type {};

template <typename T, auto ErrorPolicy>
struct is_integral_library_type<signed_integer_basis<T, ErrorPolicy>> : std::true_type {};

template <auto Min, auto Max>
struct is_integral_library_type<bounded_uint<Min, Max>> : std::true_type {};

template <auto Min, auto Max>
struct is_integral_library_type<bounded_int<Min, Max>> : std::true_type {};

} // namespace impl

namespace impl {

// Overload resolution prefers a library type base of the pointee over const void*
auto library_base_probe(const void*) -> std::false_type;

template <typename BasisType, auto ErrorPolicy>
auto library_base_probe(const unsigned_integer_basis<BasisType, ErrorPolicy>*) -> std::true_type;

template <typename BasisType, auto ErrorPolicy>
auto library_base_probe(const signed_integer_basis<BasisType, ErrorPolicy>*) -> std::true_type;

template <typename BasisType, auto ErrorPolicy>
auto library_base_probe(const float_basis<BasisType, ErrorPolicy>*) -> std::true_type;

template <auto Min, auto Max>
auto library_base_probe(const bounded_uint<Min, Max>*) -> std::true_type;

template <auto Min, auto Max>
auto library_base_probe(const bounded_int<Min, Max>*) -> std::true_type;

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
template <auto Min, auto Max>
auto library_base_probe(const bounded_float<Min, Max>*) -> std::true_type;
#endif

} // namespace impl

// A library type or a class derived from one. A private or ambiguous base, or two bases of
// different kinds, make the call ill-formed, which counts too. Two bases of one template do not
template <typename T>
concept library_type_or_derived =
    std::is_class_v<T> &&
    !requires(T* object) { { impl::library_base_probe(object) } -> std::same_as<std::false_type>; };

template <typename T>
inline constexpr bool is_library_type_v = impl::is_library_type<T>::value;

template <typename T>
inline constexpr bool is_integral_library_type_v = impl::is_integral_library_type<T>::value;

template <typename T>
concept library_type = is_library_type_v<T>;

template <typename T>
concept integral_library_type = is_integral_library_type_v<T>;

template <typename T>
concept unsigned_library_type = is_unsigned_library_type_v<T>;

template <typename T>
concept non_bounded_unsigned_library_type = is_unsigned_library_type_v<T> && !is_bounded_type_v<T>;

template <typename T>
concept non_bounded_integral_library_type = is_integral_library_type_v<T> && !is_bounded_type_v<T>;

template <typename T>
concept float_library_type = is_float_library_type_v<T>;

template <typename T>
concept non_bounded_float_library_type = is_float_library_type_v<T> && !is_bounded_type_v<T>;

// Arguments of the integer constructors that are not an integer type themselves

namespace impl {

// Only Clang has _BitInt in C++, and std::is_arithmetic does not cover it everywhere
template <typename T>
inline constexpr bool is_bit_int_v {false};

#if defined(__clang__) && defined(__BITINT_MAXWIDTH__)

#if defined(__has_warning)
#  if __has_warning("-Wbit-int-extension")
#    pragma clang diagnostic push
#    pragma clang diagnostic ignored "-Wbit-int-extension"
#    define BOOST_SAFE_NUMBERS_POP_BIT_INT_WARNING
#  endif
#endif

template <int N>
inline constexpr bool is_bit_int_v<_BitInt(N)> {true};

template <int N>
inline constexpr bool is_bit_int_v<unsigned _BitInt(N)> {true};

#ifdef BOOST_SAFE_NUMBERS_POP_BIT_INT_WARNING
#  pragma clang diagnostic pop
#  undef BOOST_SAFE_NUMBERS_POP_BIT_INT_WARNING
#endif

#endif // _BitInt

template <typename To>
struct arithmetic_probe
{
    static auto test(To) -> std::type_identity<To>;
};

// One overload per target, so that overload resolution ranks the conversions of the argument
template <typename... Types>
struct arithmetic_probe_set : arithmetic_probe<Types>...
{
    using arithmetic_probe<Types>::test...;
};

using arithmetic_probes = arithmetic_probe_set<
    bool, char, wchar_t, char8_t, char16_t, char32_t, float, double, long double,
    signed char, short, int, long, long long,
    unsigned char, unsigned short, unsigned int, unsigned long, unsigned long long,
    #ifdef BOOST_INT128_HAS_INT128
    int128::detail::builtin_i128, int128::detail::builtin_u128,
    #endif
    int128::int128, int128::uint128>;

template <typename T>
struct implicit_arithmetic
{
    using type = void;
};

template <typename T>
    requires requires { arithmetic_probes::test(std::declval<T>()); }
struct implicit_arithmetic<T>
{
    using type = typename decltype(arithmetic_probes::test(std::declval<T>()))::type;
};

// GCC ranks the conversion of an enumeration with underlying type bool to int above bool
template <typename T>
inline constexpr bool is_bool_enum_v {false};

template <typename T>
    requires std::is_enum_v<T>
inline constexpr bool is_bool_enum_v<T> {std::is_same_v<std::underlying_type_t<T>, bool>};

// True when To holds every value of From: an integer in an integer, or float in double
template <typename From, typename To>
consteval auto holds_every_value() noexcept -> bool
{
    if constexpr (std::is_same_v<From, To> || (std::is_same_v<From, float> && std::is_same_v<To, double>))
    {
        return true;
    }
    else if constexpr (fundamental_integer<From> && fundamental_integer<To>)
    {
        return all_values_fit_v<From, To>;
    }
    else
    {
        return false;
    }
}

template <typename Form, typename... Types>
consteval auto converts_to_any(arithmetic_probe_set<Types...>) noexcept -> bool
{
    return (std::is_convertible_v<Form, Types> || ...);
}

// True when an object passed as Form converts to no arithmetic type, or when the one the
// conversion picks fits To. An ambiguous pick does not
template <typename Form, typename To>
consteval auto form_keeps_value() noexcept -> bool
{
    if constexpr (converts_to_any<Form>(arithmetic_probes{}))
    {
        return holds_every_value<typename implicit_arithmetic<Form>::type, To>();
    }
    else
    {
        return true;
    }
}

// How an object is passed can select another conversion function, and the class may truncate
// in the narrower one. These are all eight forms (none, const, volatile and const volatile, as
// lvalue and rvalue), so every non-template conversion function is the best match for one of
// them and the check is complete for implicit arithmetic conversions. Explicit ones take no part
template <typename Class, typename To>
consteval auto keeps_value_in_every_form() noexcept -> bool
{
    if constexpr (std::is_class_v<Class> || std::is_union_v<Class>)
    {
        return form_keeps_value<Class&, To>() && form_keeps_value<Class&&, To>() &&
               form_keeps_value<const Class&, To>() && form_keeps_value<const Class&&, To>() &&
               form_keeps_value<volatile Class&, To>() && form_keeps_value<volatile Class&&, To>() &&
               form_keeps_value<const volatile Class&, To>() && form_keeps_value<const volatile Class&&, To>();
    }
    else
    {
        return true;
    }
}

} // namespace impl

// The arithmetic type that an implicit conversion of T picks among all of them, or void when
// there is none or more than one. T carries the value category and const of the argument
template <typename T>
using implicit_arithmetic_t = typename impl::implicit_arithmetic<T>::type;

// True when T converts to To implicitly, or has a conversion function to To, explicit or not,
// that an argument of type T can call. A class argument has two routes: such a function, which the
// copy constructor calls and nothing else may replace, and an implicit arithmetic conversion, which
// is range checked here and must not depend on how the object is passed
template <typename T, typename To>
concept converts_to_target =
    std::is_convertible_v<T, To> ||
    requires { std::declval<T>().operator To(); } ||
    requires { std::declval<T>().operator const To(); } ||
    requires { std::declval<T>().operator To&(); } ||
    requires { std::declval<T>().operator const To&(); } ||
    requires { std::declval<T>().operator To&&(); } ||
    requires { std::declval<T>().operator const To&&(); };

// A class or enumeration that converts to an integer type and is not a library type or derived
// from one. The order matters: the conversion is only looked up for arguments that can qualify.
// The value must not depend on how a class object is passed, see keeps_value_in_every_form
template <typename T>
concept indirect_integer = !std::is_arithmetic_v<std::remove_cvref_t<T>> &&
                           !fundamental_integer<std::remove_cvref_t<T>> &&
                           !library_type_or_derived<std::remove_cvref_t<T>> &&
                           !impl::is_bool_enum_v<std::remove_cvref_t<T>> &&
                           fundamental_integer<implicit_arithmetic_t<T>> &&
                           impl::keeps_value_in_every_form<std::remove_cvref_t<T>, implicit_arithmetic_t<T>>();

// The arithmetic types that are not integers here: floating, character, and _BitInt
template <typename T>
concept non_integer_arithmetic = (std::is_arithmetic_v<T> || impl::is_bit_int_v<std::remove_cv_t<T>>) &&
                                 !fundamental_integer<T> &&
                                 !std::is_same_v<std::remove_cv_t<T>, bool>;

// The implicit conversion of value, for an indirect_integer argument
template <fundamental_integer To>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto implicit_value(const To value) noexcept -> To
{
    return value;
}

// underlying specialization for bounded_uint

namespace impl {

template <auto Min, auto Max>
struct underlying<bounded_uint<Min, Max>>
{
    using type = typename underlying<typename bounded_uint<Min, Max>::basis_type>::type;
};

template <auto Min, auto Max>
struct underlying<bounded_int<Min, Max>>
{
    using type = typename underlying<typename bounded_int<Min, Max>::basis_type>::type;
};

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
template <auto Min, auto Max>
struct underlying<bounded_float<Min, Max>>
{
    using type = typename underlying<typename bounded_float<Min, Max>::basis_type>::type;
};
#endif

} // namespace impl

// Promotes an unsigned integer to the next higher type
// uint128 becomes bool so that we can static_assert on bool check that we can't widen uint128
template <fundamental_unsigned_integral T>
using promoted_type = std::conditional_t<std::is_same_v<T, std::uint8_t>, std::uint16_t,
                          std::conditional_t<std::is_same_v<T, std::uint16_t>, std::uint32_t,
                              std::conditional_t<std::is_same_v<T, std::uint32_t>, std::uint64_t,
                                  std::conditional_t<std::is_same_v<T, std::uint64_t>, int128::uint128, bool>>>>;

// Promotes a signed integer to the next higher type
// int128 becomes bool so that we can static_assert on bool check that we can't widen int128
template <fundamental_signed_integral T>
using signed_promoted_type = std::conditional_t<std::is_same_v<T, std::int8_t>, std::int16_t,
                                 std::conditional_t<std::is_same_v<T, std::int16_t>, std::int32_t,
                                     std::conditional_t<std::is_same_v<T, std::int32_t>, std::int64_t,
                                         std::conditional_t<std::is_same_v<T, std::int64_t>, int128::int128, bool>>>>;

} // namespace boost::safe_numbers::detail

#endif // BOOST_SAFE_NUMBERS_DETAIL_TYPE_TRAITS_HPP
