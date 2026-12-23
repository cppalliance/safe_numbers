// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_SIGNED_INTEGER_BASIS_HPP
#define BOOST_SAFE_NUMBERS_SIGNED_INTEGER_BASIS_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/compile_assert_operands.hpp>
#include <boost/int128/bit.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <boost/core/bit.hpp>
#include <concepts>
#include <compare>
#include <limits>
#include <stdexcept>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <optional>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers::detail {

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
class signed_integer_basis
{
public:

    // This is exposed to the user so that they can convert back to built-in
    using basis_type = BasisType;

    static_assert(is_overflow_policy_v<ErrorPolicy> || error_handler_for<decltype(ErrorPolicy), BasisType>,
                  "ErrorPolicy must be a boost::safe_numbers::overflow_policy enumerator or a stateless "
                  "handler type providing on_error(error_kind, BasisType, const char*) returning BasisType");

    static_assert(!is_value_returning_policy<ErrorPolicy>(),
                  "overflow_tuple, checked, and widen change the result type of every operation, "
                  "so they can not be type-level policies: use the overflowing_*, checked_*, "
                  "and widening_* free functions instead");

    static_assert(!is_overflow_policy_v<ErrorPolicy> || is_valid_type_policy<ErrorPolicy>(basis_kind::signed_integer),
                  "signed_integer_basis supports overflow_policy::throw_exception, "
                  "overflow_policy::saturate, and overflow_policy::strict");

    // Exposed so that generic code and tests can query the type-level policy
    static constexpr auto error_policy {ErrorPolicy};

    // Public only so that the type is structural (a bound of bounded types): not part of the API
    BasisType basis_ {0U};

    constexpr signed_integer_basis() noexcept = default;

    // Only a deduced BasisType, so that nothing converts to it on the way in. A default
    // template argument would let a braced list such as u8({flags[0]}) do that
    template <typename T>
        requires std::is_same_v<T, BasisType>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(const T val) noexcept : basis_{val} {}

    // Other integer types are range checked and throw std::domain_error whatever the policy is
    template <fundamental_integer T>
        requires (!std::is_same_v<T, BasisType>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(const T val)
        noexcept(all_values_fit_v<T, BasisType>)
        : basis_{convert_integer<BasisType>(val)} {}

    // Floating, character and _BitInt arguments are rejected
    template <non_integer_arithmetic T>
    explicit constexpr signed_integer_basis(T) = delete;

    // A class or enumeration converts implicitly to one integer type, which is then used.
    // An enumeration is taken by value, so that a bit-field can be an argument
    template <typename T>
        requires (std::is_enum_v<T> && indirect_integer<T>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(const T val)
        noexcept(all_values_fit_v<implicit_arithmetic_t<T>, BasisType>)
        : signed_integer_basis{implicit_value<implicit_arithmetic_t<T>>(val)} {}

    // A class that converts to this type itself, also explicitly, is left to the copy
    // constructor, which T&& would otherwise beat
    template <typename T>
        requires (!std::is_enum_v<std::remove_cvref_t<T>> && indirect_integer<T&&> &&
                  !converts_to_target<T&&, signed_integer_basis>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(T&& val)
        noexcept(std::is_nothrow_convertible_v<T&&, implicit_arithmetic_t<T&&>> &&
                 all_values_fit_v<implicit_arithmetic_t<T&&>, BasisType>)
        : signed_integer_basis{implicit_value<implicit_arithmetic_t<T&&>>(std::forward<T>(val))} {}

    template <typename T>
        requires std::is_same_v<T, bool>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(T) noexcept
    {
        static_assert(dependent_false<T>, "Construction from bool is not allowed");
    }

    // Conversion from another safe integer type with the same policy. A value that this type can
    // not hold throws std::domain_error whatever the policy is
    template <fundamental_unsigned_integral OtherBasis>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(const unsigned_integer_basis<OtherBasis, ErrorPolicy> val)
        noexcept(all_values_fit_v<OtherBasis, BasisType>)
        : basis_{convert_integer<BasisType>(static_cast<OtherBasis>(val))} {}

    template <fundamental_signed_integral OtherBasis>
        requires (!std::is_same_v<OtherBasis, BasisType>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr signed_integer_basis(const signed_integer_basis<OtherBasis, ErrorPolicy> val)
        noexcept(all_values_fit_v<OtherBasis, BasisType>)
        : basis_{convert_integer<BasisType>(static_cast<OtherBasis>(val))} {}

    template <fundamental_signed_integral OtherBasis>
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator OtherBasis() const;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator BasisType() const noexcept { return basis_; }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator<=>(signed_integer_basis lhs, signed_integer_basis rhs) noexcept
        -> std::strong_ordering = default;

    // Same-type operators are hidden friends so that implicit conversions
    // (e.g. from std::reference_wrapper) work. Long bodies live in binary_*.
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator+(signed_integer_basis lhs, signed_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis
    {
        return binary_add(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator-(signed_integer_basis lhs, signed_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis
    {
        return binary_sub(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator*(signed_integer_basis lhs, signed_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis
    {
        return binary_mul(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator/(signed_integer_basis lhs, signed_integer_basis rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis
    {
        return binary_div(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator%(signed_integer_basis lhs, signed_integer_basis rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis
    {
        return binary_mod(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE friend constexpr auto operator~(signed_integer_basis lhs) noexcept -> signed_integer_basis
    {
        static_assert(dependent_false<BasisType>, "Bitwise NOT is deliberately disabled for signed safe integers (see Ada)");
        return lhs; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE friend constexpr auto operator&(signed_integer_basis lhs, signed_integer_basis) noexcept -> signed_integer_basis
    {
        static_assert(dependent_false<BasisType>, "Bitwise AND is deliberately disabled for signed safe integers (see Ada)");
        return lhs; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE friend constexpr auto operator|(signed_integer_basis lhs, signed_integer_basis) noexcept -> signed_integer_basis
    {
        static_assert(dependent_false<BasisType>, "Bitwise OR is deliberately disabled for signed safe integers (see Ada)");
        return lhs; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE friend constexpr auto operator^(signed_integer_basis lhs, signed_integer_basis) noexcept -> signed_integer_basis
    {
        static_assert(dependent_false<BasisType>, "Bitwise XOR is deliberately disabled for signed safe integers (see Ada)");
        return lhs; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE friend constexpr auto operator<<(signed_integer_basis lhs, signed_integer_basis) noexcept -> signed_integer_basis
    {
        static_assert(dependent_false<BasisType>, "Left shift is deliberately disabled for signed safe integers (see Ada)");
        return lhs; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE friend constexpr auto operator>>(signed_integer_basis lhs, signed_integer_basis) noexcept -> signed_integer_basis
    {
        static_assert(dependent_false<BasisType>, "Right shift is deliberately disabled for signed safe integers (see Ada)");
        return lhs; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto operator+() const noexcept -> signed_integer_basis;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto operator-() const
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis;

    template <fundamental_signed_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator+=(signed_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    template <fundamental_signed_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator-=(signed_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    template <fundamental_signed_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator*=(signed_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    template <fundamental_signed_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator/=(signed_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    template <fundamental_signed_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator%=(signed_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator&=(signed_integer_basis) -> signed_integer_basis&
    {
        static_assert(dependent_false<BasisType>, "Bitwise AND is deliberately disabled for signed safe integers (see Ada)");
        return *this; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator|=(signed_integer_basis) -> signed_integer_basis&
    {
        static_assert(dependent_false<BasisType>, "Bitwise OR is deliberately disabled for signed safe integers (see Ada)");
        return *this; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator^=(signed_integer_basis) -> signed_integer_basis&
    {
        static_assert(dependent_false<BasisType>, "Bitwise XOR is deliberately disabled for signed safe integers (see Ada)");
        return *this; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator<<=(signed_integer_basis) -> signed_integer_basis&
    {
        static_assert(dependent_false<BasisType>, "Left shift is deliberately disabled for signed safe integers (see Ada)");
        return *this; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator>>=(signed_integer_basis) -> signed_integer_basis&
    {
        static_assert(dependent_false<BasisType>, "Right shift is deliberately disabled for signed safe integers (see Ada)");
        return *this; // LCOV_EXCL_LINE : deliberately unreachable
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++()
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++(int)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--()
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--(int)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis;
};

// Helper for diagnostic messages
template <typename BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_type_name() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "i8";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "i16";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "i32";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "i64";
    }
    else
    {
        return "i128";
    }
}

// Device-friendly error message helpers returning const char* string literals

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_add_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow detected in i8 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow detected in i16 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow detected in i32 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow detected in i64 addition";
    }
    else
    {
        return "Overflow detected in i128 addition";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_underflow_add_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Underflow detected in i8 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Underflow detected in i16 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Underflow detected in i32 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Underflow detected in i64 addition";
    }
    else
    {
        return "Underflow detected in i128 addition";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_unary_minus_overflow_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow in i8 unary minus operator";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow in i16 unary minus operator";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow in i32 unary minus operator";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow in i64 unary minus operator";
    }
    else
    {
        return "Overflow in i128 unary minus operator";
    }
}

template <fundamental_signed_integral BasisType, fundamental_signed_integral OtherBasis>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_conversion_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int16_t> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Overflow in i16 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Overflow in i32 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t> && std::is_same_v<OtherBasis, std::int16_t>)
    {
        return "Overflow in i32 to i16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Overflow in i64 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t> && std::is_same_v<OtherBasis, std::int16_t>)
    {
        return "Overflow in i64 to i16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t> && std::is_same_v<OtherBasis, std::int32_t>)
    {
        return "Overflow in i64 to i32 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Overflow in i128 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int16_t>)
    {
        return "Overflow in i128 to i16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int32_t>)
    {
        return "Overflow in i128 to i32 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int64_t>)
    {
        return "Overflow in i128 to i64 conversion";
    }
    else
    {
        return "Overflow in signed integer conversion";
    }
}

template <fundamental_signed_integral BasisType, fundamental_signed_integral OtherBasis>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_underflow_conversion_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int16_t> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Underflow in i16 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Underflow in i32 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t> && std::is_same_v<OtherBasis, std::int16_t>)
    {
        return "Underflow in i32 to i16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Underflow in i64 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t> && std::is_same_v<OtherBasis, std::int16_t>)
    {
        return "Underflow in i64 to i16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t> && std::is_same_v<OtherBasis, std::int32_t>)
    {
        return "Underflow in i64 to i32 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int8_t>)
    {
        return "Underflow in i128 to i8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int16_t>)
    {
        return "Underflow in i128 to i16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int32_t>)
    {
        return "Underflow in i128 to i32 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::int128> && std::is_same_v<OtherBasis, std::int64_t>)
    {
        return "Underflow in i128 to i64 conversion";
    }
    else
    {
        return "Underflow in signed integer conversion";
    }
}

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
template <fundamental_signed_integral OtherBasis>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr signed_integer_basis<BasisType, ErrorPolicy>::operator OtherBasis() const
{
    if constexpr (sizeof(OtherBasis) < sizeof(BasisType))
    {
        if (basis_ > static_cast<BasisType>(std::numeric_limits<OtherBasis>::max()))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, (signed_overflow_conversion_msg<BasisType, OtherBasis>()));
        }
        else if (basis_ < static_cast<BasisType>(std::numeric_limits<OtherBasis>::min()))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, (signed_underflow_conversion_msg<BasisType, OtherBasis>()));
        }
    }

    return static_cast<OtherBasis>(basis_);
}

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_integer_basis<BasisType, ErrorPolicy>::operator+() const noexcept -> signed_integer_basis
{
    return signed_integer_basis{basis_};
}

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_integer_basis<BasisType, ErrorPolicy>::operator-() const
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis
{
    if (basis_ == std::numeric_limits<BasisType>::min()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, signed_unary_minus_overflow_msg<BasisType>());
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::saturate))
        {
            return signed_integer_basis{std::numeric_limits<BasisType>::max()};
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::strict))
        {
            std::exit(EXIT_FAILURE);
        }
        else
        {
            return signed_integer_basis{ErrorPolicy.on_error(error_kind::overflow, std::numeric_limits<BasisType>::min(), signed_unary_minus_overflow_msg<BasisType>())};
        }
    }

    return signed_integer_basis{static_cast<BasisType>(-basis_)};
}

// ------------------------------
// Addition
// ------------------------------

namespace impl {

enum class signed_overflow_status
{
    no_error,
    overflow,
    underflow
};

template <fundamental_signed_integral T>
struct make_unsigned_helper
{
    using type = std::make_unsigned_t<T>;
};

template <>
struct make_unsigned_helper<int128::int128>
{
    using type = int128::uint128;
};

template <fundamental_signed_integral T>
using make_unsigned_helper_t = typename make_unsigned_helper<T>::type;

// Determines the direction of signed overflow from the lhs operand.
// Signed addition overflow only occurs when both operands share the same sign,
// so the sign of lhs is sufficient to determine direction.
template <fundamental_signed_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE auto classify_signed_overflow(const T lhs) noexcept -> signed_overflow_status
{
    return lhs >= 0 ? signed_overflow_status::overflow : signed_overflow_status::underflow;
}

#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_add_overflow)

template <std::signed_integral T>
auto BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE signed_intrin_add(const T lhs, const T rhs, T& result) -> signed_overflow_status
{
    if (__builtin_add_overflow(lhs, rhs, &result))
    {
        return classify_signed_overflow(lhs);
    }

    return signed_overflow_status::no_error;
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

template <std::signed_integral T>
auto BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE signed_intrin_add(const T lhs, const T rhs, T& result) -> signed_overflow_status
{
    using unsigned_t = std::make_unsigned_t<T>;

    unsigned_t temp {};

    if constexpr (std::is_same_v<T, std::int8_t>)
    {
        _addcarry_u8(0, static_cast<std::uint8_t>(lhs), static_cast<std::uint8_t>(rhs), &temp);
    }
    else if constexpr (std::is_same_v<T, std::int16_t>)
    {
        _addcarry_u16(0, static_cast<std::uint16_t>(lhs), static_cast<std::uint16_t>(rhs), &temp);
    }
    else if constexpr (std::is_same_v<T, std::int32_t>)
    {
        _addcarry_u32(0, static_cast<std::uint32_t>(lhs), static_cast<std::uint32_t>(rhs), &temp);
    }
    #if defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)
    else if constexpr (std::is_same_v<T, std::int64_t>)
    {
        // x86 does not provide the _addcarry_u64 intrinsic
        temp = static_cast<std::uint64_t>(lhs) + static_cast<std::uint64_t>(rhs);
    }
    #else
    else if constexpr (std::is_same_v<T, std::int64_t>)
    {
        _addcarry_u64(0, static_cast<std::uint64_t>(lhs), static_cast<std::uint64_t>(rhs), &temp);
    }
    #endif

    result = static_cast<T>(temp);

    // _addcarry detects unsigned carry, not signed overflow
    // Signed overflow: both operands have the same sign but the result has a different sign
    const auto ulhs {static_cast<unsigned_t>(lhs)};
    const auto urhs {static_cast<unsigned_t>(rhs)};
    const auto has_overflow {static_cast<bool>(((~(ulhs ^ urhs)) & (ulhs ^ temp)) >> std::numeric_limits<T>::digits)};

    if (has_overflow)
    {
        return classify_signed_overflow(lhs);
    }

    return signed_overflow_status::no_error;
}

#endif

template <fundamental_signed_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE auto signed_no_intrin_add(const T lhs, const T rhs, T& result) noexcept -> signed_overflow_status
{
    using unsigned_t = make_unsigned_helper_t<T>;
    unsigned_t temp {};

    if constexpr (std::is_same_v<T, std::int8_t> || std::is_same_v<T, std::int16_t>)
    {
        temp = static_cast<unsigned_t>(static_cast<std::uint32_t>(lhs) + static_cast<std::uint32_t>(rhs));
    }
    else
    {
        temp = static_cast<unsigned_t>(lhs) + static_cast<unsigned_t>(rhs);
    }

    result = static_cast<T>(temp);

    // Signed overflow: both operands have the same sign but the result has a different sign
    const auto ulhs {static_cast<unsigned_t>(lhs)};
    const auto urhs {static_cast<unsigned_t>(rhs)};
    const auto has_overflow {static_cast<bool>(((~(ulhs ^ urhs)) & (ulhs ^ temp)) >> std::numeric_limits<T>::digits)};

    if (has_overflow)
    {
        return classify_signed_overflow(lhs);
    }

    return signed_overflow_status::no_error;
}

template <auto Policy, fundamental_signed_integral BasisType>
struct signed_add_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> signed_integer_basis<BasisType, TypePolicy>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        auto handle_error = [&result](signed_overflow_status status)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            // Saturation produces a defined value, so it must keep evaluating at
            // constant evaluation time instead of failing the build with a throw
            if (std::is_constant_evaluated() && !policy_equals<Policy>(overflow_policy::saturate) && !is_user_handler_v<Policy>)
            {
                if (status == signed_overflow_status::overflow)
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 addition")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 addition")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 addition")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 addition")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 addition")); // LCOV_EXCL_LINE
                    }
                }
                else
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i8 addition")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i16 addition")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i32 addition")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i64 addition")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i128 addition")); // LCOV_EXCL_LINE
                    }
                }
            }
            else
            #endif
            {
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
                {
                    static_cast<void>(result);

                    if (status == signed_overflow_status::overflow)
                    {
                        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_add_msg<BasisType>());
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, signed_underflow_add_msg<BasisType>());
                    }
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
                {
                    if (status == signed_overflow_status::overflow)
                    {
                        result = std::numeric_limits<BasisType>::max();
                    }
                    else
                    {
                        result = std::numeric_limits<BasisType>::min();
                    }
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::strict))
                {
                    static_cast<void>(result);
                    std::exit(EXIT_FAILURE);
                }
                else if constexpr (is_user_handler_v<Policy>)
                {
                    if (status == signed_overflow_status::overflow)
                    {
                        result = Policy.on_error(error_kind::overflow, result, signed_overflow_add_msg<BasisType>());
                    }
                    else
                    {
                        result = Policy.on_error(error_kind::underflow, result, signed_underflow_add_msg<BasisType>());
                    }
                }
                else
                {
                    static_cast<void>(result);
                    BOOST_SAFE_NUMBERS_UNREACHABLE;
                }
            }
        };

        // A constant operation that overflows is a build error under the error policies
        // (throw_exception, strict); saturate/checked/overflow_tuple return a defined value
        // and are excluded.
        #if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_add_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        if constexpr (!std::is_same_v<BasisType, int128::int128>)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            if (!std::is_constant_evaluated())
            {
                const auto status {impl::signed_intrin_add(lhs_basis, rhs_basis, result)};

                #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
                {
                    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_sum_fits(lhs_basis, rhs_basis, status == signed_overflow_status::no_error), "signed addition overflow", lhs_basis, rhs_basis);
                }
                #endif

                if (status != signed_overflow_status::no_error)
                {
                    handle_error(status);
                }

                return result_type{result};
            }

            #endif
        }

        #endif // BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_add_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        const auto status {impl::signed_no_intrin_add(lhs_basis, rhs_basis, result)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_sum_fits(lhs_basis, rhs_basis, status == signed_overflow_status::no_error), "signed addition overflow", lhs_basis, rhs_basis);
        }
        #endif

        if (status != signed_overflow_status::no_error)
        {
            handle_error(status);
        }

        return result_type{result};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_signed_integral BasisType>
struct signed_add_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<signed_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto status {impl::signed_no_intrin_add(lhs_basis, rhs_basis, result)};
        return std::make_pair(result_type{result}, status != signed_overflow_status::no_error);
    }
};

// Partial specialization for checked policy
template <fundamental_signed_integral BasisType>
struct signed_add_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<signed_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto status {impl::signed_no_intrin_add(lhs_basis, rhs_basis, result)};
        return status != signed_overflow_status::no_error
            ? std::nullopt
            : std::make_optional(result_type{result});
    }
};

// Partial specialization for widening policy
template <fundamental_signed_integral BasisType>
struct signed_add_helper<overflow_policy::widen, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
    {
        using promoted = signed_promoted_type<BasisType>;
        static_assert(!std::is_same_v<promoted, bool>, "Widening policy with int128 is not supported");

        using result_type = signed_integer_basis<promoted, TypePolicy>;
        return result_type{static_cast<promoted>(static_cast<promoted>(static_cast<BasisType>(lhs)) + static_cast<BasisType>(rhs))};
    }
};

template <auto Policy, fundamental_signed_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto add_impl(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                      const signed_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return signed_add_helper<Policy, BasisType>::apply(lhs,rhs);
}

} // namespace impl

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_add(const signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    // Only the throwing policy needs the duplicated diagnostics; the test is if constexpr
    // so the throw is discarded where the operator is noexcept (GCC -Wterminate)
    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
    {
        if (std::is_constant_evaluated())
        {
            BasisType res {};
            const auto status {impl::signed_no_intrin_add(static_cast<BasisType>(lhs), static_cast<BasisType>(rhs), res)};
            if (status == impl::signed_overflow_status::overflow)
            {
                if constexpr (std::is_same_v<BasisType, std::int8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 addition")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 addition")); // LCOV_EXCL_LINE
                }
            }
            else if (status == impl::signed_overflow_status::underflow)
            {
                if constexpr (std::is_same_v<BasisType, std::int8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i8 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i16 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i32 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i64 addition")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i128 addition")); // LCOV_EXCL_LINE
                }
            }

            return signed_integer_basis<BasisType, ErrorPolicy>{res};
        }
    }

    #endif

    return impl::signed_add_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

} // namespace boost::safe_numbers::detail

// The static_assert is the error. The result type of a comparison is declared, so that a
// rewritten operator does not fail on it first, and its value is usable where the call is
#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP_RETURNING(OP_NAME, OP_SYMBOL, RESULT, ...)                                                         \
template <boost::safe_numbers::detail::fundamental_signed_integral LHSBasis, auto LHSPolicy,                                                                                    \
          boost::safe_numbers::detail::fundamental_signed_integral RHSBasis, auto RHSPolicy>                                                                                    \
    requires (!std::is_same_v<LHSBasis, RHSBasis> || boost::safe_numbers::detail::policies_differ<LHSPolicy, RHSPolicy>())                                                                                                             \
BOOST_SAFE_NUMBERS_HOST_DEVICE                                                                                                                                 \
constexpr RESULT OP_SYMBOL(const boost::safe_numbers::detail::signed_integer_basis<LHSBasis, LHSPolicy>,                                                                  \
                           const boost::safe_numbers::detail::signed_integer_basis<RHSBasis, RHSPolicy>)                                                                  \
{                                                                                                                                                              \
    if constexpr (std::is_same_v<LHSBasis, RHSBasis>)                                                                                                         \
    {                                                                                                                                                         \
        static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>,                                                                       \
                      "Can not perform " OP_NAME " between same width types with different overflow policies "                                                \
                      "(e.g. i8 and sat_i8): convert explicitly through basis_type first");                                                                   \
    }                                                                                                                                                         \
    else if constexpr (std::is_same_v<LHSBasis, std::int8_t>)                                                                                                      \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::int16_t>)                                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i8 and i16");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int32_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i8 and i32");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int64_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i8 and i64");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::int128>)                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i8 and i128");                \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i8 and unknown type");        \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::int16_t>)                                                                                                \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::int8_t>)                                                                                                  \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i16 and i8");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int32_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i16 and i32");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int64_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i16 and i64");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::int128>)                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i16 and i128");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i16 and unknown type");       \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::int32_t>)                                                                                                \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::int8_t>)                                                                                                  \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i32 and i8");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int16_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i32 and i16");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int64_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i32 and i64");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::int128>)                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i32 and i128");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i32 and unknown type");       \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::int64_t>)                                                                                                \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::int8_t>)                                                                                                  \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i64 and i8");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int16_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i64 and i16");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int32_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i64 and i32");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::int128>)                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i64 and i128");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i64 and unknown type");       \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, boost::int128::int128>)                                                                                     \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::int8_t>)                                                                                                  \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i128 and i8");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int16_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i128 and i16");               \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int32_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i128 and i32");               \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::int64_t>)                                                                                            \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i128 and i64");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between i128 and unknown type");      \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else                                                                                                                                                       \
    {                                                                                                                                                          \
        static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " on mixed width signed integer types");    \
    }                                                                                                                                                          \
                                                                                                                                                               \
    return __VA_ARGS__;                                                                                                                                      \
}

#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP(OP_NAME, OP_SYMBOL)                                                                                \
    BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP_RETURNING(OP_NAME, OP_SYMBOL, auto,                                                                    \
        boost::safe_numbers::detail::signed_integer_basis<LHSBasis, LHSPolicy>(LHSBasis{0}))


namespace boost::safe_numbers::detail {

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP_RETURNING("comparison", operator<=>, std::strong_ordering, std::strong_ordering::equal)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP_RETURNING("equality", operator==, bool, false)

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("addition", operator+)

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
template <fundamental_signed_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator+=(const signed_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    *this = *this + rhs;
    return *this;
}

// ------------------------------
// Subtraction
// ------------------------------

namespace impl {

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_sub_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow detected in i8 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow detected in i16 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow detected in i32 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow detected in i64 subtraction";
    }
    else
    {
        return "Overflow detected in i128 subtraction";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_underflow_sub_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Underflow detected in i8 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Underflow detected in i16 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Underflow detected in i32 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Underflow detected in i64 subtraction";
    }
    else
    {
        return "Underflow detected in i128 subtraction";
    }
}

#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_sub_overflow)

template <std::signed_integral T>
auto BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE signed_intrin_sub(const T lhs, const T rhs, T& result) -> signed_overflow_status
{
    if (__builtin_sub_overflow(lhs, rhs, &result))
    {
        return classify_signed_overflow(lhs);
    }

    return signed_overflow_status::no_error;
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

template <std::signed_integral T>
auto BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE signed_intrin_sub(const T lhs, const T rhs, T& result) -> signed_overflow_status
{
    using unsigned_t = std::make_unsigned_t<T>;

    unsigned_t temp {};

    if constexpr (std::is_same_v<T, std::int8_t>)
    {
        _subborrow_u8(0, static_cast<std::uint8_t>(lhs), static_cast<std::uint8_t>(rhs), &temp);
    }
    else if constexpr (std::is_same_v<T, std::int16_t>)
    {
        _subborrow_u16(0, static_cast<std::uint16_t>(lhs), static_cast<std::uint16_t>(rhs), &temp);
    }
    else if constexpr (std::is_same_v<T, std::int32_t>)
    {
        _subborrow_u32(0, static_cast<std::uint32_t>(lhs), static_cast<std::uint32_t>(rhs), &temp);
    }
    #if defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)
    else if constexpr (std::is_same_v<T, std::int64_t>)
    {
        // x86 does not provide the _subborrow_u64 intrinsic
        temp = static_cast<std::uint64_t>(lhs) - static_cast<std::uint64_t>(rhs);
    }
    #else
    else if constexpr (std::is_same_v<T, std::int64_t>)
    {
        _subborrow_u64(0, static_cast<std::uint64_t>(lhs), static_cast<std::uint64_t>(rhs), &temp);
    }
    #endif

    result = static_cast<T>(temp);

    // Signed subtraction overflow: operands have different signs and result sign differs from lhs
    const auto ulhs {static_cast<unsigned_t>(lhs)};
    const auto urhs {static_cast<unsigned_t>(rhs)};
    const auto has_overflow {static_cast<bool>(((ulhs ^ urhs) & (ulhs ^ temp)) >> std::numeric_limits<T>::digits)};

    if (has_overflow)
    {
        return classify_signed_overflow(lhs);
    }

    return signed_overflow_status::no_error;
}

#endif

template <fundamental_signed_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE auto signed_no_intrin_sub(const T lhs, const T rhs, T& result) noexcept -> signed_overflow_status
{
    using unsigned_t = make_unsigned_helper_t<T>;
    unsigned_t temp {};

    if constexpr (std::is_same_v<T, std::int8_t> || std::is_same_v<T, std::int16_t>)
    {
        temp = static_cast<unsigned_t>(static_cast<std::uint32_t>(lhs) - static_cast<std::uint32_t>(rhs));
    }
    else
    {
        temp = static_cast<unsigned_t>(lhs) - static_cast<unsigned_t>(rhs);
    }

    result = static_cast<T>(temp);

    // Signed subtraction overflow: operands have different signs and result sign differs from lhs
    const auto ulhs {static_cast<unsigned_t>(lhs)};
    const auto urhs {static_cast<unsigned_t>(rhs)};
    const auto has_overflow {static_cast<bool>(((ulhs ^ urhs) & (ulhs ^ temp)) >> std::numeric_limits<T>::digits)};

    if (has_overflow)
    {
        return classify_signed_overflow(lhs);
    }

    return signed_overflow_status::no_error;
}

template <auto Policy, fundamental_signed_integral BasisType>
struct signed_sub_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> signed_integer_basis<BasisType, TypePolicy>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        auto handle_error = [&result](signed_overflow_status status)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            // Saturation produces a defined value, so it must keep evaluating at
            // constant evaluation time instead of failing the build with a throw
            if (std::is_constant_evaluated() && !policy_equals<Policy>(overflow_policy::saturate) && !is_user_handler_v<Policy>)
            {
                if (status == signed_overflow_status::overflow)
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 subtraction")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 subtraction")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 subtraction")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 subtraction")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 subtraction")); // LCOV_EXCL_LINE
                    }
                }
                else
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i8 subtraction")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i16 subtraction")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i32 subtraction")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i64 subtraction")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i128 subtraction")); // LCOV_EXCL_LINE
                    }
                }
            }
            else
            #endif
            {
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
                {
                    static_cast<void>(result);

                    if (status == signed_overflow_status::overflow)
                    {
                        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_sub_msg<BasisType>());
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, signed_underflow_sub_msg<BasisType>());
                    }
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
                {
                    if (status == signed_overflow_status::overflow)
                    {
                        result = std::numeric_limits<BasisType>::max();
                    }
                    else
                    {
                        result = std::numeric_limits<BasisType>::min();
                    }
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::strict))
                {
                    static_cast<void>(result);
                    std::exit(EXIT_FAILURE);
                }
                else if constexpr (is_user_handler_v<Policy>)
                {
                    if (status == signed_overflow_status::overflow)
                    {
                        result = Policy.on_error(error_kind::overflow, result, signed_overflow_sub_msg<BasisType>());
                    }
                    else
                    {
                        result = Policy.on_error(error_kind::underflow, result, signed_underflow_sub_msg<BasisType>());
                    }
                }
                else
                {
                    static_cast<void>(result);
                    BOOST_SAFE_NUMBERS_UNREACHABLE;
                }
            }
        };

        // A constant operation that overflows is a build error under the error policies
        // (throw_exception, strict); saturate/checked/overflow_tuple return a defined value
        // and are excluded.
        #if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_sub_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        if constexpr (!std::is_same_v<BasisType, int128::int128>)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            if (!std::is_constant_evaluated())
            {
                const auto status {impl::signed_intrin_sub(lhs_basis, rhs_basis, result)};

                #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
                {
                    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_difference_fits(lhs_basis, rhs_basis, status == signed_overflow_status::no_error), "signed subtraction overflow", lhs_basis, rhs_basis);
                }
                #endif

                if (status != signed_overflow_status::no_error)
                {
                    handle_error(status);
                }

                return result_type{result};
            }

            #endif
        }

        #endif // BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_sub_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        const auto status {impl::signed_no_intrin_sub(lhs_basis, rhs_basis, result)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_difference_fits(lhs_basis, rhs_basis, status == signed_overflow_status::no_error), "signed subtraction overflow", lhs_basis, rhs_basis);
        }
        #endif

        if (status != signed_overflow_status::no_error)
        {
            handle_error(status);
        }

        return result_type{result};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_signed_integral BasisType>
struct signed_sub_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<signed_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto status {impl::signed_no_intrin_sub(lhs_basis, rhs_basis, result)};
        return std::make_pair(result_type{result}, status != signed_overflow_status::no_error);
    }
};

// Partial specialization for checked policy
template <fundamental_signed_integral BasisType>
struct signed_sub_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<signed_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto status {impl::signed_no_intrin_sub(lhs_basis, rhs_basis, result)};
        return status != signed_overflow_status::no_error
            ? std::nullopt
            : std::make_optional(result_type{result});
    }
};

template <auto Policy, fundamental_signed_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto sub_impl(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                      const signed_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return signed_sub_helper<Policy, BasisType>::apply(lhs, rhs);
}

} // namespace impl

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_sub(const signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
    {
        if (std::is_constant_evaluated())
        {
            BasisType res {};
            const auto status {impl::signed_no_intrin_sub(static_cast<BasisType>(lhs), static_cast<BasisType>(rhs), res)};
            if (status == impl::signed_overflow_status::overflow)
            {
                if constexpr (std::is_same_v<BasisType, std::int8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 subtraction")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 subtraction")); // LCOV_EXCL_LINE
                }
            }
            else if (status == impl::signed_overflow_status::underflow)
            {
                if constexpr (std::is_same_v<BasisType, std::int8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i8 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i16 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i32 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i64 subtraction")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i128 subtraction")); // LCOV_EXCL_LINE
                }
            }

            return signed_integer_basis<BasisType, ErrorPolicy>{res};
        }
    }

    #endif

    return impl::signed_sub_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("subtraction", operator-)

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
template <fundamental_signed_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator-=(const signed_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    *this = *this - rhs;
    return *this;
}

// ------------------------------
// Multiplication
// ------------------------------

namespace impl {

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_mul_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow detected in i8 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow detected in i16 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow detected in i32 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow detected in i64 multiplication";
    }
    else
    {
        return "Overflow detected in i128 multiplication";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_underflow_mul_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Underflow detected in i8 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Underflow detected in i16 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Underflow detected in i32 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Underflow detected in i64 multiplication";
    }
    else
    {
        return "Underflow detected in i128 multiplication";
    }
}

// Before Clang 20 a signed __int128 __builtin_mul_overflow can call __muloti4, which only
// compiler-rt has, so a libgcc link fails (AArch64 among others). The fast path is for GCC,
// Clang 20, and Clang 14 on x86-64 or Apple; signed_no_intrin_mul serves the rest.
#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_mul_overflow) && defined(BOOST_INT128_HAS_INT128) && \
    (!defined(__clang__) || __clang_major__ >= 20 || (__clang_major__ >= 14 && (defined(__x86_64__) || defined(__APPLE__))))
#  define BOOST_SAFE_NUMBERS_HAS_INT128_SIGNED_INTRIN_MUL
#endif

#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_mul_overflow)

template <std::signed_integral T>
auto BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE signed_intrin_mul(const T lhs, const T rhs, T& result) -> signed_overflow_status
{
    if (__builtin_mul_overflow(lhs, rhs, &result))
    {
        return (lhs >= 0) == (rhs >= 0) ? signed_overflow_status::overflow : signed_overflow_status::underflow;
    }

    return signed_overflow_status::no_error;
}

#ifdef BOOST_SAFE_NUMBERS_HAS_INT128_SIGNED_INTRIN_MUL

inline BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE auto signed_intrin_mul(const int128::int128 lhs, const int128::int128 rhs, int128::int128& result) -> signed_overflow_status
{
    __int128_t builtin_result;
    const auto overflow {__builtin_mul_overflow(static_cast<__int128_t>(lhs), static_cast<__int128_t>(rhs), &builtin_result)};
    result = builtin_result;

    if (overflow)
    {
        return (lhs >= 0) == (rhs >= 0) ? signed_overflow_status::overflow : signed_overflow_status::underflow;
    }

    return signed_overflow_status::no_error;
}

#endif // BOOST_SAFE_NUMBERS_HAS_INT128_SIGNED_INTRIN_MUL

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

template <std::signed_integral T>
auto BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE signed_intrin_mul(const T lhs, const T rhs, T& result) -> signed_overflow_status
{
    if constexpr (std::is_same_v<T, std::int8_t> || std::is_same_v<T, std::int16_t>)
    {
        const auto wide {static_cast<std::int32_t>(lhs) * static_cast<std::int32_t>(rhs)};
        result = static_cast<T>(wide);

        if (wide > static_cast<std::int32_t>(std::numeric_limits<T>::max()))
        {
            return signed_overflow_status::overflow;
        }
        if (wide < static_cast<std::int32_t>(std::numeric_limits<T>::min()))
        {
            return signed_overflow_status::underflow;
        }

        return signed_overflow_status::no_error;
    }
    else if constexpr (std::is_same_v<T, std::int32_t>)
    {
        const auto wide {static_cast<std::int64_t>(lhs) * static_cast<std::int64_t>(rhs)};
        result = static_cast<T>(wide);

        if (wide > static_cast<std::int64_t>(std::numeric_limits<T>::max()))
        {
            return signed_overflow_status::overflow;
        }
        if (wide < static_cast<std::int64_t>(std::numeric_limits<T>::min()))
        {
            return signed_overflow_status::underflow;
        }

        return signed_overflow_status::no_error;
    }
    else if constexpr (std::is_same_v<T, std::int64_t>)
    {
        // The low 64 bits of the product, which is what an overflow hands to a handler
        result = static_cast<T>(static_cast<std::uint64_t>(lhs) * static_cast<std::uint64_t>(rhs));

        if (lhs == 0 || rhs == 0)
        {
            return signed_overflow_status::no_error;
        }

        if (lhs > 0)
        {
            if (rhs > 0)
            {
                if (lhs > std::numeric_limits<T>::max() / rhs)
                {
                    return signed_overflow_status::overflow;
                }
            }
            else
            {
                if (rhs < std::numeric_limits<T>::min() / lhs)
                {
                    return signed_overflow_status::underflow;
                }
            }
        }
        else
        {
            if (rhs > 0)
            {
                if (lhs < std::numeric_limits<T>::min() / rhs)
                {
                    return signed_overflow_status::underflow;
                }
            }
            else
            {
                if (lhs < std::numeric_limits<T>::max() / rhs)
                {
                    return signed_overflow_status::overflow;
                }
            }
        }

        return signed_overflow_status::no_error;
    }
}

#endif

template <fundamental_signed_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE auto signed_no_intrin_mul(const T lhs, const T rhs, T& result) noexcept -> signed_overflow_status
{
    if constexpr (std::is_same_v<T, int128::int128>)
    {
        if (lhs == 0 || rhs == 0)
        {
            result = 0;
            return signed_overflow_status::no_error;
        }

        // Use unsigned arithmetic for overflow detection (avoids int128 signed division issues)
        using unsigned_t = make_unsigned_helper_t<T>;

        // Compute absolute values in unsigned domain (two's complement negation)
        const auto abs_lhs = lhs < 0
            ? static_cast<unsigned_t>(~static_cast<unsigned_t>(lhs)) + unsigned_t{1}
            : static_cast<unsigned_t>(lhs);
        const auto abs_rhs = rhs < 0
            ? static_cast<unsigned_t>(~static_cast<unsigned_t>(rhs)) + unsigned_t{1}
            : static_cast<unsigned_t>(rhs);

        const auto result_negative = (lhs < 0) != (rhs < 0);

        // Maximum magnitude the result can have
        const auto max_magnitude = result_negative
            ? static_cast<unsigned_t>(std::numeric_limits<T>::max()) + unsigned_t{1}  // |min|
            : static_cast<unsigned_t>(std::numeric_limits<T>::max());

        // Unsigned overflow check (well-tested for uint128)
        // Always compute the wrapped product so overflow_tuple policy gets the correct value
        result = static_cast<T>(lhs * rhs);
        if (abs_rhs != unsigned_t{0} && abs_lhs > max_magnitude / abs_rhs)
        {
            return result_negative ? signed_overflow_status::underflow : signed_overflow_status::overflow;
        }

        return signed_overflow_status::no_error;
    }
    else if constexpr (std::is_same_v<T, std::int8_t> || std::is_same_v<T, std::int16_t>)
    {
        const auto wide {static_cast<std::int32_t>(lhs) * static_cast<std::int32_t>(rhs)};
        result = static_cast<T>(wide);

        if (wide > static_cast<std::int32_t>(std::numeric_limits<T>::max()))
        {
            return signed_overflow_status::overflow;
        }
        if (wide < static_cast<std::int32_t>(std::numeric_limits<T>::min()))
        {
            return signed_overflow_status::underflow;
        }

        return signed_overflow_status::no_error;
    }
    else if constexpr (std::is_same_v<T, std::int32_t>)
    {
        const auto wide {static_cast<std::int64_t>(lhs) * static_cast<std::int64_t>(rhs)};
        result = static_cast<T>(wide);

        if (wide > static_cast<std::int64_t>(std::numeric_limits<T>::max()))
        {
            return signed_overflow_status::overflow;
        }
        if (wide < static_cast<std::int64_t>(std::numeric_limits<T>::min()))
        {
            return signed_overflow_status::underflow;
        }

        return signed_overflow_status::no_error;
    }
    else // std::int64_t
    {
        const auto wide {static_cast<int128::int128>(lhs) * static_cast<int128::int128>(rhs)};
        result = static_cast<T>(wide);

        if (wide > static_cast<int128::int128>(std::numeric_limits<T>::max()))
        {
            return signed_overflow_status::overflow;
        }
        if (wide < static_cast<int128::int128>(std::numeric_limits<T>::min()))
        {
            return signed_overflow_status::underflow;
        }

        return signed_overflow_status::no_error;
    }
}

template <auto Policy, fundamental_signed_integral BasisType>
struct signed_mul_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> signed_integer_basis<BasisType, TypePolicy>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        auto handle_error = [&result](signed_overflow_status status)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            // Saturation produces a defined value, so it must keep evaluating at
            // constant evaluation time instead of failing the build with a throw
            if (std::is_constant_evaluated() && !policy_equals<Policy>(overflow_policy::saturate) && !is_user_handler_v<Policy>)
            {
                if (status == signed_overflow_status::overflow)
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 multiplication")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 multiplication")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 multiplication")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 multiplication")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 multiplication")); // LCOV_EXCL_LINE
                    }
                }
                else
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i8 multiplication")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i16 multiplication")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i32 multiplication")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i64 multiplication")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i128 multiplication")); // LCOV_EXCL_LINE
                    }
                }
            }
            else
            #endif
            {
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
                {
                    static_cast<void>(result);

                    if (status == signed_overflow_status::overflow)
                    {
                        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_mul_msg<BasisType>());
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, signed_underflow_mul_msg<BasisType>());
                    }
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
                {
                    if (status == signed_overflow_status::overflow)
                    {
                        result = std::numeric_limits<BasisType>::max();
                    }
                    else
                    {
                        result = std::numeric_limits<BasisType>::min();
                    }
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::strict))
                {
                    static_cast<void>(result);
                    std::exit(EXIT_FAILURE);
                }
                else if constexpr (is_user_handler_v<Policy>)
                {
                    if (status == signed_overflow_status::overflow)
                    {
                        result = Policy.on_error(error_kind::overflow, result, signed_overflow_mul_msg<BasisType>());
                    }
                    else
                    {
                        result = Policy.on_error(error_kind::underflow, result, signed_underflow_mul_msg<BasisType>());
                    }
                }
                else
                {
                    static_cast<void>(result);
                    BOOST_SAFE_NUMBERS_UNREACHABLE;
                }
            }
        };

        // A constant operation that overflows is a build error under the error policies
        // (throw_exception, strict); saturate/checked/overflow_tuple return a defined value
        // and are excluded.
        #if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_mul_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        // Route int128 through the intrin path only where the signed 128-bit
        // fast path links (GCC, clang >= 14); elsewhere it uses no_intrin.
        #if !defined(BOOST_SAFE_NUMBERS_HAS_INT128_SIGNED_INTRIN_MUL)
        if constexpr (!std::is_same_v<BasisType, int128::int128>)
        #endif
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            if (!std::is_constant_evaluated())
            {
                const auto status {impl::signed_intrin_mul(lhs_basis, rhs_basis, result)};

                #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
                {
                    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_product_fits(lhs_basis, rhs_basis, status == signed_overflow_status::no_error), "signed multiplication overflow", lhs_basis, rhs_basis);
                }
                #endif

                if (status != signed_overflow_status::no_error)
                {
                    handle_error(status);
                }

                return result_type{result};
            }

            #endif
        }

        #endif // BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_mul_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        const auto status {impl::signed_no_intrin_mul(lhs_basis, rhs_basis, result)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_product_fits(lhs_basis, rhs_basis, status == signed_overflow_status::no_error), "signed multiplication overflow", lhs_basis, rhs_basis);
        }
        #endif

        if (status != signed_overflow_status::no_error)
        {
            handle_error(status);
        }

        return result_type{result};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_signed_integral BasisType>
struct signed_mul_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<signed_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto status {impl::signed_no_intrin_mul(lhs_basis, rhs_basis, result)};
        return std::make_pair(result_type{result}, status != signed_overflow_status::no_error);
    }
};

// Partial specialization for checked policy
template <fundamental_signed_integral BasisType>
struct signed_mul_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<signed_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType result {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto status {impl::signed_no_intrin_mul(lhs_basis, rhs_basis, result)};
        return status != signed_overflow_status::no_error
            ? std::nullopt
            : std::make_optional(result_type{result});
    }
};

// Partial specialization for widening policy
template <fundamental_signed_integral BasisType>
struct signed_mul_helper<overflow_policy::widen, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
    {
        using promoted = signed_promoted_type<BasisType>;
        static_assert(!std::is_same_v<promoted, bool>, "Widening policy with int128 is not supported");

        using result_type = signed_integer_basis<promoted, TypePolicy>;
        return result_type{static_cast<promoted>(static_cast<promoted>(static_cast<BasisType>(lhs)) * static_cast<BasisType>(rhs))};
    }
};

template <auto Policy, fundamental_signed_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto mul_impl(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                      const signed_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return signed_mul_helper<Policy, BasisType>::apply(lhs, rhs);
}

} // namespace impl

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_mul(const signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
    {
        if (std::is_constant_evaluated())
        {
            BasisType res {};
            const auto status {impl::signed_no_intrin_mul(static_cast<BasisType>(lhs), static_cast<BasisType>(rhs), res)};
            if (status == impl::signed_overflow_status::overflow)
            {
                if constexpr (std::is_same_v<BasisType, std::int8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 multiplication")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 multiplication")); // LCOV_EXCL_LINE
                }
            }
            else if (status == impl::signed_overflow_status::underflow)
            {
                if constexpr (std::is_same_v<BasisType, std::int8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i8 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i16 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i32 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i64 multiplication")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in i128 multiplication")); // LCOV_EXCL_LINE
                }
            }

            return signed_integer_basis<BasisType, ErrorPolicy>{res};
        }
    }

    #endif

    return impl::signed_mul_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("multiplication", operator*)

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
template <fundamental_signed_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator*=(const signed_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    *this = *this * rhs;
    return *this;
}

// ------------------------------
// Division
// ------------------------------

namespace impl {

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_div_by_zero_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Division by zero in i8 division";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Division by zero in i16 division";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Division by zero in i32 division";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Division by zero in i64 division";
    }
    else
    {
        return "Division by zero in i128 division";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_div_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow detected in i8 division";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow detected in i16 division";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow detected in i32 division";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow detected in i64 division";
    }
    else
    {
        return "Overflow detected in i128 division";
    }
}

template <auto Policy, fundamental_signed_integral BasisType>
struct signed_div_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_div<Policy, BasisType>())
        -> signed_integer_basis<BasisType, TypePolicy>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        // Divide-by-zero throws or exits under every policy that reaches this template
        // (throw_exception, saturate, strict), so a constant zero divisor is a bug. Handlers are exempt.
        if constexpr (!is_user_handler_v<Policy>)
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(rhs_basis != BasisType{0}, "signed division by zero", rhs_basis);
        }

        // min / -1 overflow is an error under throw_exception and strict; saturate returns max.
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(!(lhs_basis == std::numeric_limits<BasisType>::min() && rhs_basis == static_cast<BasisType>(-1)), "signed division overflow (min / -1)", lhs_basis, rhs_basis);
        }
        #endif

        if (rhs_basis == BasisType{0}) [[unlikely]]
        {
            if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                return result_type{Policy.on_error(error_kind::divide_by_zero, lhs_basis, signed_div_by_zero_msg<BasisType>())};
            }
            else
            {
                #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
                if (std::is_constant_evaluated())
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i8 division")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i16 division")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i32 division")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i64 division")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i128 division")); // LCOV_EXCL_LINE
                    }
                }
                else
                #endif
                {
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, signed_div_by_zero_msg<BasisType>());
                }
            }
        }

        // Fast path: 0 / x = 0 for any non-zero x
        if (lhs_basis == BasisType{0})
        {
            return result_type{BasisType{0}};
        }

        // min / -1 is the only division that overflows (since -min > max in two's complement)
        if (lhs_basis == std::numeric_limits<BasisType>::min() &&
            rhs_basis == static_cast<BasisType>(-1)) [[unlikely]]
        {
            if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
            {
                return result_type{std::numeric_limits<BasisType>::max()};
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                return result_type{Policy.on_error(error_kind::overflow, std::numeric_limits<BasisType>::min(), signed_overflow_div_msg<BasisType>())};
            }
            else
            {
                #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
                if (std::is_constant_evaluated())
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 division")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 division")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 division")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 division")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 division")); // LCOV_EXCL_LINE
                    }
                }
                else
                #endif
                {
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_div_msg<BasisType>());
                }
            }
        }

        return result_type{static_cast<BasisType>(lhs_basis / rhs_basis)};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_signed_integral BasisType>
struct signed_div_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        -> std::pair<signed_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};

        // overflow_tuple divide-by-zero throws, so a constant zero divisor is a build error
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(rhs_basis != BasisType{0}, "signed division by zero", rhs_basis);
        #endif

        if (rhs_basis == BasisType{0}) [[unlikely]]
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, signed_div_by_zero_msg<BasisType>());
        }

        if (lhs_basis == BasisType{0})
        {
            return std::make_pair(result_type{BasisType{0}}, false);
        }

        if (lhs_basis == std::numeric_limits<BasisType>::min() &&
            rhs_basis == static_cast<BasisType>(-1)) [[unlikely]]
        {
            // The wrapped result is min (since -min overflows back to min in two's complement)
            return std::make_pair(result_type{std::numeric_limits<BasisType>::min()}, true);
        }

        return std::make_pair(result_type{static_cast<BasisType>(lhs_basis / rhs_basis)}, false);
    }
};

// Partial specialization for checked policy
template <fundamental_signed_integral BasisType>
struct signed_div_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<signed_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};

        if (rhs_basis == BasisType{0}) [[unlikely]]
        {
            return std::nullopt;
        }

        if (lhs_basis == BasisType{0})
        {
            return std::make_optional(result_type{BasisType{0}});
        }

        if (lhs_basis == std::numeric_limits<BasisType>::min() &&
            rhs_basis == static_cast<BasisType>(-1)) [[unlikely]]
        {
            return std::nullopt;
        }

        return std::make_optional(result_type{static_cast<BasisType>(lhs_basis / rhs_basis)});
    }
};

template <auto Policy, fundamental_signed_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto div_impl(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                      const signed_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_equals<Policy>(overflow_policy::checked) || policy_is_nothrow_div<Policy, BasisType>())
{
    return signed_div_helper<Policy, BasisType>::apply(lhs, rhs);
}

} // namespace impl

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_div(const signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis<BasisType, ErrorPolicy>
{
    return impl::signed_div_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("division", operator/)

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
template <fundamental_signed_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator/=(const signed_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    *this = *this / rhs;
    return *this;
}

// ------------------------------
// Modulo
// ------------------------------

namespace impl {

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_mod_by_zero_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Division by zero in i8 modulo";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Division by zero in i16 modulo";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Division by zero in i32 modulo";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Division by zero in i64 modulo";
    }
    else
    {
        return "Division by zero in i128 modulo";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_mod_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow detected in i8 modulo";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow detected in i16 modulo";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow detected in i32 modulo";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow detected in i64 modulo";
    }
    else
    {
        return "Overflow detected in i128 modulo";
    }
}

template <auto Policy, fundamental_signed_integral BasisType>
struct signed_mod_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_div<Policy, BasisType>())
        -> signed_integer_basis<BasisType, TypePolicy>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        // Modulo-by-zero throws or exits under every policy that reaches this template
        // (throw_exception, saturate, strict), so a constant zero divisor is a bug. Handlers are exempt.
        if constexpr (!is_user_handler_v<Policy>)
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(rhs_basis != BasisType{0}, "signed modulo by zero", rhs_basis);
        }

        // min % -1 overflow is an error under throw_exception and strict; saturate returns 0.
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(!(lhs_basis == std::numeric_limits<BasisType>::min() && rhs_basis == static_cast<BasisType>(-1)), "signed modulo overflow (min % -1)", lhs_basis, rhs_basis);
        }
        #endif

        if (rhs_basis == BasisType{0}) [[unlikely]]
        {
            if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                return result_type{Policy.on_error(error_kind::divide_by_zero, lhs_basis, signed_mod_by_zero_msg<BasisType>())};
            }
            else
            {
                #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
                if (std::is_constant_evaluated())
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i8 modulo")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i16 modulo")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i32 modulo")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i64 modulo")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Division by zero in i128 modulo")); // LCOV_EXCL_LINE
                    }
                }
                else
                #endif
                {
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, signed_mod_by_zero_msg<BasisType>());
                }
            }
        }

        // Fast path: 0 % x = 0 for any non-zero x
        // Also avoids int128 software division assertion on zero dividend
        if (lhs_basis == BasisType{0})
        {
            return result_type{BasisType{0}};
        }

        // min % -1 is UB for built-in signed types (the implicit division overflows)
        // The mathematical result is 0, but we treat this as overflow consistent with min / -1
        if (lhs_basis == std::numeric_limits<BasisType>::min() &&
            rhs_basis == static_cast<BasisType>(-1)) [[unlikely]]
        {
            if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
            {
                // The mathematical result of min % -1 is 0
                return result_type{BasisType{0}};
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                // The mathematical result of min % -1 is 0
                return result_type{Policy.on_error(error_kind::overflow, BasisType{0}, signed_overflow_mod_msg<BasisType>())};
            }
            else
            {
                #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
                if (std::is_constant_evaluated())
                {
                    if constexpr (std::is_same_v<BasisType, std::int8_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i8 modulo")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i16 modulo")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i32 modulo")); // LCOV_EXCL_LINE
                    }
                    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i64 modulo")); // LCOV_EXCL_LINE
                    }
                    else
                    {
                        BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in i128 modulo")); // LCOV_EXCL_LINE
                    }
                }
                else
                #endif
                {
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_mod_msg<BasisType>());
                }
            }
        }

        return result_type{static_cast<BasisType>(lhs_basis % rhs_basis)};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_signed_integral BasisType>
struct signed_mod_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs)
        -> std::pair<signed_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};

        // overflow_tuple modulo-by-zero throws, so a constant zero divisor is a build error
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(rhs_basis != BasisType{0}, "signed modulo by zero", rhs_basis);
        #endif

        if (rhs_basis == BasisType{0}) [[unlikely]]
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, signed_mod_by_zero_msg<BasisType>());
        }

        if (lhs_basis == BasisType{0})
        {
            return std::make_pair(result_type{BasisType{0}}, false);
        }

        if (lhs_basis == std::numeric_limits<BasisType>::min() &&
            rhs_basis == static_cast<BasisType>(-1)) [[unlikely]]
        {
            // The mathematical result is 0, but the implied division overflows
            return std::make_pair(result_type{BasisType{0}}, true);
        }

        return std::make_pair(result_type{static_cast<BasisType>(lhs_basis % rhs_basis)}, false);
    }
};

// Partial specialization for checked policy
template <fundamental_signed_integral BasisType>
struct signed_mod_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                              const signed_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<signed_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = signed_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};

        if (rhs_basis == BasisType{0}) [[unlikely]]
        {
            return std::nullopt;
        }

        if (lhs_basis == BasisType{0})
        {
            return std::make_optional(result_type{BasisType{0}});
        }

        if (lhs_basis == std::numeric_limits<BasisType>::min() &&
            rhs_basis == static_cast<BasisType>(-1)) [[unlikely]]
        {
            return std::nullopt;
        }

        return std::make_optional(result_type{static_cast<BasisType>(lhs_basis % rhs_basis)});
    }
};

template <auto Policy, fundamental_signed_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto mod_impl(const signed_integer_basis<BasisType, TypePolicy> lhs,
                                      const signed_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_equals<Policy>(overflow_policy::checked) || policy_is_nothrow_div<Policy, BasisType>())
{
    return signed_mod_helper<Policy, BasisType>::apply(lhs, rhs);
}

} // namespace impl

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_mod(const signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis<BasisType, ErrorPolicy>
{
    return impl::signed_mod_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("modulo", operator%)

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
template <fundamental_signed_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator%=(const signed_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    *this = *this % rhs;
    return *this;
}

// ------------------------------
// Increment / Decrement error messages
// ------------------------------

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_overflow_inc_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Overflow detected in i8 increment";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Overflow detected in i16 increment";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Overflow detected in i32 increment";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Overflow detected in i64 increment";
    }
    else
    {
        return "Overflow detected in i128 increment";
    }
}

template <fundamental_signed_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto signed_underflow_dec_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::int8_t>)
    {
        return "Underflow detected in i8 decrement";
    }
    else if constexpr (std::is_same_v<BasisType, std::int16_t>)
    {
        return "Underflow detected in i16 decrement";
    }
    else if constexpr (std::is_same_v<BasisType, std::int32_t>)
    {
        return "Underflow detected in i32 decrement";
    }
    else if constexpr (std::is_same_v<BasisType, std::int64_t>)
    {
        return "Underflow detected in i64 decrement";
    }
    else
    {
        return "Underflow detected in i128 decrement";
    }
}

// ------------------------------
// Pre and post increment
// ------------------------------

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator++()
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    if (this->basis_ == std::numeric_limits<BasisType>::max()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_inc_msg<BasisType>());
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::saturate))
        {
            return *this;
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::strict))
        {
            std::exit(EXIT_FAILURE);
        }
        else
        {
            this->basis_ = ErrorPolicy.on_error(error_kind::overflow, std::numeric_limits<BasisType>::min(), signed_overflow_inc_msg<BasisType>());
            return *this;
        }
    }

    ++this->basis_;
    return *this;
}

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator++(int)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis
{
    if (this->basis_ == std::numeric_limits<BasisType>::max()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, signed_overflow_inc_msg<BasisType>());
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::saturate))
        {
            return *this;
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::strict))
        {
            std::exit(EXIT_FAILURE);
        }
        else
        {
            const auto temp {*this};
            this->basis_ = ErrorPolicy.on_error(error_kind::overflow, std::numeric_limits<BasisType>::min(), signed_overflow_inc_msg<BasisType>());
            return temp;
        }
    }

    const auto temp {*this};
    ++this->basis_;
    return temp;
}

// ------------------------------
// Pre and post decrement
// ------------------------------

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator--()
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis&
{
    if (this->basis_ == std::numeric_limits<BasisType>::min()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, signed_underflow_dec_msg<BasisType>());
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::saturate))
        {
            return *this;
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::strict))
        {
            std::exit(EXIT_FAILURE);
        }
        else
        {
            this->basis_ = ErrorPolicy.on_error(error_kind::underflow, std::numeric_limits<BasisType>::max(), signed_underflow_dec_msg<BasisType>());
            return *this;
        }
    }

    --this->basis_;
    return *this;
}

template <fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto signed_integer_basis<BasisType, ErrorPolicy>::operator--(int)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> signed_integer_basis
{
    if (this->basis_ == std::numeric_limits<BasisType>::min()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, signed_underflow_dec_msg<BasisType>());
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::saturate))
        {
            return *this;
        }
        else if constexpr (policy_equals<ErrorPolicy>(overflow_policy::strict))
        {
            std::exit(EXIT_FAILURE);
        }
        else
        {
            const auto temp {*this};
            this->basis_ = ErrorPolicy.on_error(error_kind::underflow, std::numeric_limits<BasisType>::max(), signed_underflow_dec_msg<BasisType>());
            return temp;
        }
    }

    const auto temp {*this};
    --this->basis_;
    return temp;
}

} // namespace boost::safe_numbers::detail

// ------------------------------
// Saturating Math
// ------------------------------

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_add(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::add_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("saturating addition", saturating_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_sub(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::sub_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("saturating subtraction", saturating_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_mul(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::mul_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("saturating multiplication", saturating_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_div(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::div_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("saturating division", saturating_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_mod(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::mod_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("saturating modulo", saturating_mod)

// ------------------------------
// Overflowing Math
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_add(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::signed_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::impl::add_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("overflowing addition", overflowing_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_sub(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::signed_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::impl::sub_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("overflowing subtraction", overflowing_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_mul(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::signed_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::impl::mul_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("overflowing multiplication", overflowing_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_div(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    -> std::pair<detail::signed_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::impl::div_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("overflowing division", overflowing_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_mod(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    -> std::pair<detail::signed_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::impl::mod_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("overflowing modulo", overflowing_mod)

// ------------------------------
// Checked Math
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_add(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::signed_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::impl::add_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("checked addition", checked_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_sub(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::signed_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::impl::sub_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("checked subtraction", checked_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_mul(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::signed_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::impl::mul_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("checked multiplication", checked_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_div(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::signed_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::impl::div_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("checked division", checked_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_mod(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::signed_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::impl::mod_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("checked modulo", checked_mod)

// ------------------------------
// Strict Math
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_add(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::add_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("strict addition", strict_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_sub(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::sub_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("strict subtraction", strict_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_mul(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::mul_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("strict multiplication", strict_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_div(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::div_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("strict division", strict_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_mod(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::signed_integer_basis<BasisType, ErrorPolicy>
{
    return detail::impl::mod_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("strict modulo", strict_mod)

// ------------------------------
// Widening Math
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto widening_add(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                          const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
{
    return detail::impl::add_impl<overflow_policy::widen>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("widening add", widening_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto widening_mul(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                          const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
{
    return detail::impl::mul_impl<overflow_policy::widen>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP("widening mul", widening_mul)

// ------------------------------
// Generic policy-parameterized functions
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto add(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy != overflow_policy::throw_exception)
{
    if constexpr (Policy == overflow_policy::throw_exception)
    {
        if constexpr (detail::policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            return lhs + rhs;
        }
        else
        {
            return detail::impl::add_impl<overflow_policy::throw_exception>(lhs, rhs);
        }
    }
    else if constexpr (Policy == overflow_policy::saturate)
    {
        return saturating_add(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::overflow_tuple)
    {
        return overflowing_add(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::checked)
    {
        return checked_add(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::strict)
    {
        return strict_add(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::widen)
    {
        return widening_add(lhs, rhs);
    }
    else
    {
        static_assert(detail::dependent_false<BasisType>, "Policy is not supported for addition");
    }
}

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto sub(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy != overflow_policy::throw_exception)
{
    if constexpr (Policy == overflow_policy::throw_exception)
    {
        if constexpr (detail::policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            return lhs - rhs;
        }
        else
        {
            return detail::impl::sub_impl<overflow_policy::throw_exception>(lhs, rhs);
        }
    }
    else if constexpr (Policy == overflow_policy::saturate)
    {
        return saturating_sub(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::overflow_tuple)
    {
        return overflowing_sub(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::checked)
    {
        return checked_sub(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::strict)
    {
        return strict_sub(lhs, rhs);
    }
    else
    {
        static_assert(detail::dependent_false<BasisType>, "Policy is not supported for subtraction");
    }
}

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto mul(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy != overflow_policy::throw_exception)
{
    if constexpr (Policy == overflow_policy::throw_exception)
    {
        if constexpr (detail::policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            return lhs * rhs;
        }
        else
        {
            return detail::impl::mul_impl<overflow_policy::throw_exception>(lhs, rhs);
        }
    }
    else if constexpr (Policy == overflow_policy::saturate)
    {
        return saturating_mul(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::overflow_tuple)
    {
        return overflowing_mul(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::checked)
    {
        return checked_mul(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::strict)
    {
        return strict_mul(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::widen)
    {
        return widening_mul(lhs, rhs);
    }
    else
    {
        static_assert(detail::dependent_false<BasisType>, "Policy is not supported for multiplication");
    }
}

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto div(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy == overflow_policy::checked || Policy == overflow_policy::strict)
{
    if constexpr (Policy == overflow_policy::throw_exception)
    {
        if constexpr (detail::policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            return lhs / rhs;
        }
        else
        {
            return detail::impl::div_impl<overflow_policy::throw_exception>(lhs, rhs);
        }
    }
    else if constexpr (Policy == overflow_policy::saturate)
    {
        return saturating_div(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::overflow_tuple)
    {
        return overflowing_div(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::checked)
    {
        return checked_div(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::strict)
    {
        return strict_div(lhs, rhs);
    }
    else
    {
        static_assert(detail::dependent_false<BasisType>, "Policy is not supported for division");
    }
}

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_signed_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto mod(const detail::signed_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::signed_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy == overflow_policy::checked || Policy == overflow_policy::strict)
{
    if constexpr (Policy == overflow_policy::throw_exception)
    {
        if constexpr (detail::policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            return lhs % rhs;
        }
        else
        {
            return detail::impl::mod_impl<overflow_policy::throw_exception>(lhs, rhs);
        }
    }
    else if constexpr (Policy == overflow_policy::saturate)
    {
        return saturating_mod(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::overflow_tuple)
    {
        return overflowing_mod(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::checked)
    {
        return checked_mod(lhs, rhs);
    }
    else if constexpr (Policy == overflow_policy::strict)
    {
        return strict_mod(lhs, rhs);
    }
    else
    {
        static_assert(detail::dependent_false<BasisType>, "Policy is not supported for modulo");
    }
}

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP
#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_SIGNED_INTEGER_OP_RETURNING

#endif //BOOST_SAFE_NUMBERS_SIGNED_INTEGER_BASIS_HPP
