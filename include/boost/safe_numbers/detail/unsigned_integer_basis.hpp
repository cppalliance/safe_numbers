// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_UNSIGNED_INTEGER_BASIS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_UNSIGNED_INTEGER_BASIS_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/int128/bit.hpp>
#include <boost/safe_numbers/detail/compile_assert_operands.hpp>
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

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
class unsigned_integer_basis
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

    static_assert(!is_overflow_policy_v<ErrorPolicy> || is_valid_type_policy<ErrorPolicy>(basis_kind::unsigned_integer),
                  "unsigned_integer_basis supports overflow_policy::throw_exception, "
                  "overflow_policy::saturate, and overflow_policy::strict");

    // Exposed so that generic code and tests can query the type-level policy
    static constexpr auto error_policy {ErrorPolicy};

    // Public only so that the type is structural (a bound of bounded types): not part of the API
    BasisType basis_ {0U};

    constexpr unsigned_integer_basis() noexcept = default;

    // Only a deduced BasisType, so that nothing converts to it on the way in. A default
    // template argument would let a braced list such as u8({flags[0]}) do that
    template <typename T>
        requires std::is_same_v<T, BasisType>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(const T val) noexcept : basis_{val} {}

    // Other integer types are range checked and throw std::domain_error whatever the policy is
    template <fundamental_integer T>
        requires (!std::is_same_v<T, BasisType>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(const T val)
        noexcept(all_values_fit_v<T, BasisType>)
        : basis_{convert_integer<BasisType>(val)} {}

    // Floating, character and _BitInt arguments are rejected
    template <non_integer_arithmetic T>
    explicit constexpr unsigned_integer_basis(T) = delete;

    // A class or enumeration converts implicitly to one integer type, which is then used.
    // An enumeration is taken by value, so that a bit-field can be an argument
    template <typename T>
        requires (std::is_enum_v<T> && indirect_integer<T>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(const T val)
        noexcept(all_values_fit_v<implicit_arithmetic_t<T>, BasisType>)
        : unsigned_integer_basis{implicit_value<implicit_arithmetic_t<T>>(val)} {}

    // A class that converts to this type itself, also explicitly, is left to the copy
    // constructor, which T&& would otherwise beat
    template <typename T>
        requires (!std::is_enum_v<std::remove_cvref_t<T>> && indirect_integer<T&&> &&
                  !converts_to_target<T&&, unsigned_integer_basis>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(T&& val)
        noexcept(std::is_nothrow_convertible_v<T&&, implicit_arithmetic_t<T&&>> &&
                 all_values_fit_v<implicit_arithmetic_t<T&&>, BasisType>)
        : unsigned_integer_basis{implicit_value<implicit_arithmetic_t<T&&>>(std::forward<T>(val))} {}

    template <typename T>
        requires std::is_same_v<T, bool>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(T) noexcept
    {
        static_assert(dependent_false<T>, "Construction from bool is not allowed");
    }

    // Conversion from another safe integer type with the same policy. A value that this type can
    // not hold throws std::domain_error whatever the policy is
    template <fundamental_unsigned_integral OtherBasis>
        requires (!std::is_same_v<OtherBasis, BasisType>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(const unsigned_integer_basis<OtherBasis, ErrorPolicy> val)
        noexcept(all_values_fit_v<OtherBasis, BasisType>)
        : basis_{convert_integer<BasisType>(static_cast<OtherBasis>(val))} {}

    template <fundamental_signed_integral OtherBasis>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr unsigned_integer_basis(const signed_integer_basis<OtherBasis, ErrorPolicy> val)
        noexcept(all_values_fit_v<OtherBasis, BasisType>)
        : basis_{convert_integer<BasisType>(static_cast<OtherBasis>(val))} {}

    template <fundamental_unsigned_integral OtherBasis>
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator OtherBasis() const;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator BasisType() const noexcept { return basis_;}

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator<=>(unsigned_integer_basis lhs, unsigned_integer_basis rhs) noexcept
        -> std::strong_ordering = default;

    // Same-type operators are hidden friends so that implicit conversions
    // (e.g. from std::reference_wrapper) work. Long bodies live in binary_*.
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator+(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_add(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator-(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_sub(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator*(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_mul(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator/(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_div(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator%(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_mod(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator~(unsigned_integer_basis lhs) noexcept -> unsigned_integer_basis
    {
        return unsigned_integer_basis{static_cast<BasisType>(~lhs.basis_)};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator&(unsigned_integer_basis lhs, unsigned_integer_basis rhs) noexcept
        -> unsigned_integer_basis
    {
        return unsigned_integer_basis{static_cast<BasisType>(lhs.basis_ & rhs.basis_)};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator|(unsigned_integer_basis lhs, unsigned_integer_basis rhs) noexcept
        -> unsigned_integer_basis
    {
        return unsigned_integer_basis{static_cast<BasisType>(lhs.basis_ | rhs.basis_)};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator^(unsigned_integer_basis lhs, unsigned_integer_basis rhs) noexcept
        -> unsigned_integer_basis
    {
        return unsigned_integer_basis{static_cast<BasisType>(lhs.basis_ ^ rhs.basis_)};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator<<(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_shl(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC friend constexpr auto operator>>(unsigned_integer_basis lhs, unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
    {
        return binary_shr(lhs, rhs);
    }

    template <fundamental_unsigned_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator+=(unsigned_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    template <fundamental_unsigned_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator-=(unsigned_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    template <fundamental_unsigned_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator*=(unsigned_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    template <fundamental_unsigned_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator/=(unsigned_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    template <fundamental_unsigned_integral OtherBasis, auto OtherPolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator%=(unsigned_integer_basis<OtherBasis, OtherPolicy> rhs)
        noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator&=(unsigned_integer_basis rhs) noexcept -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator|=(unsigned_integer_basis rhs) noexcept -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator^=(unsigned_integer_basis rhs) noexcept -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator<<=(unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator>>=(unsigned_integer_basis rhs)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++()
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++(int)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--()
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--(int)
        noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator+() const noexcept -> unsigned_integer_basis { return *this; }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator-() const noexcept
    {
        static_assert(dependent_false<BasisType>, "Unary minus is deliberately disabled for unsigned safe integers");
        return *this; // LCOV_EXCL_LINE : deliberately unreachable
    }
};

// Helper to map BasisType to a short name for diagnostic messages.
template <typename BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto unsigned_type_name() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "u8";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "u16";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "u32";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "u64";
    }
    else
    {
        return "u128";
    }
}

// Device-friendly error message helpers returning const char* string literals
// These avoid std::string concatenation which is not available on CUDA device

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto overflow_add_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Overflow detected in u8 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Overflow detected in u16 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Overflow detected in u32 addition";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Overflow detected in u64 addition";
    }
    else
    {
        return "Overflow detected in u128 addition";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto underflow_sub_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Underflow detected in u8 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Underflow detected in u16 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Underflow detected in u32 subtraction";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Underflow detected in u64 subtraction";
    }
    else
    {
        return "Underflow detected in u128 subtraction";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto overflow_mul_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Overflow detected in u8 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Overflow detected in u16 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Overflow detected in u32 multiplication";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Overflow detected in u64 multiplication";
    }
    else
    {
        return "Overflow detected in u128 multiplication";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto div_by_zero_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Unsigned u8 division by zero";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Unsigned u16 division by zero";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Unsigned u32 division by zero";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Unsigned u64 division by zero";
    }
    else
    {
        return "Unsigned u128 division by zero";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto mod_by_zero_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Unsigned u8 modulo by zero";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Unsigned u16 modulo by zero";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Unsigned u32 modulo by zero";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Unsigned u64 modulo by zero";
    }
    else
    {
        return "Unsigned u128 modulo by zero";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto overflow_inc_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Overflow detected in u8 increment";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Overflow detected in u16 increment";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Overflow detected in u32 increment";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Overflow detected in u64 increment";
    }
    else
    {
        return "Overflow detected in u128 increment";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto underflow_dec_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Underflow detected in u8 decrement";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Underflow detected in u16 decrement";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Underflow detected in u32 decrement";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Underflow detected in u64 decrement";
    }
    else
    {
        return "Underflow detected in u128 decrement";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto left_shift_overflow_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Left shift past the end of u8 type width";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Left shift past the end of u16 type width";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Left shift past the end of u32 type width";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Left shift past the end of u64 type width";
    }
    else
    {
        return "Left shift past the end of u128 type width";
    }
}

template <fundamental_unsigned_integral BasisType>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto right_shift_overflow_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint8_t>)
    {
        return "Right shift past the end of u8 type width";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
    {
        return "Right shift past the end of u16 type width";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
    {
        return "Right shift past the end of u32 type width";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
    {
        return "Right shift past the end of u64 type width";
    }
    else
    {
        return "Right shift past the end of u128 type width";
    }
}

template <fundamental_unsigned_integral BasisType, fundamental_unsigned_integral OtherBasis>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto overflow_conversion_msg() noexcept -> const char*
{
    if constexpr (std::is_same_v<BasisType, std::uint16_t> && std::is_same_v<OtherBasis, std::uint8_t>)
    {
        return "Overflow in u16 to u8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t> && std::is_same_v<OtherBasis, std::uint8_t>)
    {
        return "Overflow in u32 to u8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint32_t> && std::is_same_v<OtherBasis, std::uint16_t>)
    {
        return "Overflow in u32 to u16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t> && std::is_same_v<OtherBasis, std::uint8_t>)
    {
        return "Overflow in u64 to u8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t> && std::is_same_v<OtherBasis, std::uint16_t>)
    {
        return "Overflow in u64 to u16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, std::uint64_t> && std::is_same_v<OtherBasis, std::uint32_t>)
    {
        return "Overflow in u64 to u32 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::uint128> && std::is_same_v<OtherBasis, std::uint8_t>)
    {
        return "Overflow in u128 to u8 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::uint128> && std::is_same_v<OtherBasis, std::uint16_t>)
    {
        return "Overflow in u128 to u16 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::uint128> && std::is_same_v<OtherBasis, std::uint32_t>)
    {
        return "Overflow in u128 to u32 conversion";
    }
    else if constexpr (std::is_same_v<BasisType, int128::uint128> && std::is_same_v<OtherBasis, std::uint64_t>)
    {
        return "Overflow in u128 to u64 conversion";
    }
    else
    {
        return "Overflow in unsigned integer conversion";
    }
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
template <fundamental_unsigned_integral OtherBasis>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr unsigned_integer_basis<BasisType, ErrorPolicy>::operator OtherBasis() const
{
    if constexpr (sizeof(OtherBasis) < sizeof(BasisType))
    {
        if (basis_ > static_cast<BasisType>(std::numeric_limits<OtherBasis>::max()))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, (overflow_conversion_msg<BasisType, OtherBasis>()));
        }
    }

    return static_cast<OtherBasis>(basis_);
}

// ------------------------------
// Addition
// ------------------------------

namespace impl {

#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_add_overflow) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_add(const T lhs, const T rhs, T& result)
{
    return __builtin_add_overflow(lhs, rhs, &result);
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_add(const T lhs, const T rhs, T& result)
{
    if constexpr (std::is_same_v<T, std::uint8_t>)
    {
        return _addcarry_u8(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint16_t>)
    {
        return _addcarry_u16(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint32_t>)
    {
        return _addcarry_u32(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint64_t>)
    {
        return _addcarry_u64(0, lhs, rhs, &result);
    }
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_add(const T lhs, const T rhs, T& result)
{
    if constexpr (std::is_same_v<T, std::uint8_t>)
    {
        return _addcarry_u8(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint16_t>)
    {
        return _addcarry_u16(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint32_t>)
    {
        return _addcarry_u32(0, lhs, rhs, &result);
    }
    else
    {
        // x86 windows does not provide _addcarry_u64 so fall back to normal impl
        result = lhs + rhs;
        return result < lhs;
    }
}

#endif

template <std::unsigned_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE bool unsigned_no_intrin_add(const T lhs, const T rhs, T& result) noexcept
{
    if constexpr (std::is_same_v<T, std::uint8_t> || std::is_same_v<T, std::uint16_t>)
    {
        result = static_cast<T>(static_cast<std::uint32_t>(lhs + rhs));
    }
    else
    {
        result = static_cast<T>(lhs + rhs);
    }

    return result < lhs;
}

BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE bool unsigned_no_intrin_add(const int128::uint128& lhs, const int128::uint128& rhs, int128::uint128& result) noexcept
{
    result = lhs + rhs;
    return result < lhs;
}

} // namespace impl

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct add_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        auto handle_overflow = [&res]
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            // Saturation produces a defined value, so it must keep evaluating at
            // constant evaluation time instead of failing the build with a throw
            if (std::is_constant_evaluated() && !policy_equals<Policy>(overflow_policy::saturate) && !is_user_handler_v<Policy>)
            {
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u8 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u16 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u32 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u64 addition")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u128 addition")); // LCOV_EXCL_LINE
                }
            }
            else
            #endif
            {
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
                {
                    static_cast<void>(res);
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, overflow_add_msg<BasisType>());
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
                {
                    res = std::numeric_limits<BasisType>::max();
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::strict))
                {
                    static_cast<void>(res);
                    std::exit(EXIT_FAILURE);
                }
                else if constexpr (is_user_handler_v<Policy>)
                {
                    res = Policy.on_error(error_kind::overflow, res, overflow_add_msg<BasisType>());
                }
                else
                {
                    static_cast<void>(res);
                    BOOST_SAFE_NUMBERS_UNREACHABLE;
                }
            }
        };

        // A constant operation that overflows is a build error under the error policies
        // (throw_exception, strict); saturate/checked/overflow_tuple return a defined
        // value and are excluded.
        #if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_add_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        if constexpr (!std::is_same_v<BasisType, int128::uint128>)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            if (!std::is_constant_evaluated())
            {
                const bool overflowed {impl::unsigned_intrin_add(lhs_basis, rhs_basis, res)};

                #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
                {
                    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_sum_fits(lhs_basis, rhs_basis, !overflowed), "unsigned addition overflow", lhs_basis, rhs_basis);
                }
                #endif

                if (overflowed)
                {
                    handle_overflow();
                }

                return result_type{res};
            }

            #endif
        }

        #endif // BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_add_overflow) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)

        const bool overflowed {impl::unsigned_no_intrin_add(lhs_basis, rhs_basis, res)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_sum_fits(lhs_basis, rhs_basis, !overflowed), "unsigned addition overflow", lhs_basis, rhs_basis);
        }
        #endif

        if (overflowed)
        {
            handle_overflow();
        }

        return result_type{res};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct add_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto overflowed {impl::unsigned_no_intrin_add(lhs_basis, rhs_basis, res)};
        return std::make_pair(result_type{res}, overflowed);
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct add_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto overflowed {impl::unsigned_no_intrin_add(lhs_basis, rhs_basis, res)};
        return overflowed ? std::nullopt : std::make_optional(result_type{res});
    }
};

// Partial specialization for widening policy
template <fundamental_unsigned_integral BasisType>
struct add_helper<overflow_policy::widen, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
    {
        using promoted_type = promoted_type<BasisType>;
        static_assert(!std::is_same_v<promoted_type, bool>, "Widening policy with uint128 is not supported");

        using result_type = unsigned_integer_basis<promoted_type, TypePolicy>;
        return result_type{static_cast<promoted_type>(static_cast<promoted_type>(static_cast<BasisType>(lhs)) + static_cast<BasisType>(rhs))};
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto add_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return add_helper<Policy, BasisType>::apply(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_add(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis<BasisType, ErrorPolicy>
{
    // Here we do repeat some logic in the above add_impls
    // The reason for this is to significantly improve constexpr error messages.
    // We go from this:
    /*
    clang-darwin.compile.c++ ../../../bin.v2/libs/safe_numbers/test/compile_fail_basic_usage_constexpr.test/clang-darwin-21/debug/arm_64/cxxstd-20-iso/threading-multi/visibility-hidden/compile_fail_basic_usage_constexpr.o
    ../examples/compile_fail_basic_usage_constexpr.cpp:18:22: error: constexpr variable 'z' must be initialized by a constant expression
    18 |         constexpr u8 z {x + y};
    |                      ^ ~~~~~~~
    ../../../boost/safe_numbers/detail/unsigned_integer_basis.hpp:228:21: note: subexpression not valid in a constant expression
    228 |                     throw std::overflow_error("Overflow detected in u8 addition");
    |                     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ../../../boost/safe_numbers/detail/unsigned_integer_basis.hpp:292:13: note: in call to 'handle_overflow.operator()()'
    292 |             handle_overflow();
    |             ^~~~~~~~~~~~~~~~~
    ../../../boost/safe_numbers/detail/unsigned_integer_basis.hpp:383:12: note: in call to 'apply({255}, {2})'
    383 |     return add_helper<Policy, BasisType>::apply(lhs, rhs);
    |            ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ../../../boost/safe_numbers/detail/unsigned_integer_basis.hpp:390:12: note: in call to 'add_impl<boost::safe_numbers::overflow_policy::throw_exception, unsigned char>({255}, {2})'
    390 |     return add_impl<overflow_policy::throw_exception>(lhs, rhs);
    |            ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ../examples/compile_fail_basic_usage_constexpr.cpp:18:25: note: in call to 'operator+<unsigned char>({255}, {2})'
    18 |         constexpr u8 z {x + y};
    |                         ^~~~~
    1 error generated.

    to this:

    clang-darwin.compile.c++ ../../../bin.v2/libs/safe_numbers/test/compile_fail_basic_usage_constexpr.test/clang-darwin-21/debug/arm_64/cxxstd-20-iso/threading-multi/visibility-hidden/compile_fail_basic_usage_constexpr.o
    ../examples/compile_fail_basic_usage_constexpr.cpp:18:22: error: constexpr variable 'z' must be initialized by a constant expression
    18 |         constexpr u8 z {x + y};
    |                      ^ ~~~~~~~
    ../../../boost/safe_numbers/detail/unsigned_integer_basis.hpp:397:17: note: subexpression not valid in a constant expression
    397 |                 throw std::overflow_error("Overflow detected in u8 addition");
    |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ../examples/compile_fail_basic_usage_constexpr.cpp:18:25: note: in call to 'operator+<unsigned char>({255}, {2})'
    18 |         constexpr u8 z {x + y};
    |                         ^~~~~
    1 error generated.
    */

    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    // Only the throwing policy needs the duplicated diagnostics; the test is if constexpr
    // so the throw is discarded where the operator is noexcept (GCC -Wterminate)
    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
    {
        if (std::is_constant_evaluated())
        {
            BasisType res {};
            if (impl::unsigned_no_intrin_add(static_cast<BasisType>(lhs), static_cast<BasisType>(rhs), res))
            {
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u8 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u16 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u32 addition")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u64 addition")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u128 addition")); // LCOV_EXCL_LINE
                }
            }

            return unsigned_integer_basis<BasisType, ErrorPolicy>{res};
        }
    }

    #endif

    return add_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

} // namespace boost::safe_numbers::detail

// The static_assert is the error. The result type of a comparison is declared, so that a
// rewritten operator does not fail on it first, and its value is usable where the call is
#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP_RETURNING(OP_NAME, OP_SYMBOL, RESULT, ...)                                                         \
template <boost::safe_numbers::detail::fundamental_unsigned_integral LHSBasis, auto LHSPolicy,                                                                  \
          boost::safe_numbers::detail::fundamental_unsigned_integral RHSBasis, auto RHSPolicy>                                                                  \
    requires (!std::is_same_v<LHSBasis, RHSBasis> || boost::safe_numbers::detail::policies_differ<LHSPolicy, RHSPolicy>())                                                                                \
BOOST_SAFE_NUMBERS_HOST_DEVICE                                                                                                                              \
constexpr RESULT OP_SYMBOL(const boost::safe_numbers::detail::unsigned_integer_basis<LHSBasis, LHSPolicy>,                                                     \
                           const boost::safe_numbers::detail::unsigned_integer_basis<RHSBasis, RHSPolicy>)                                                     \
{                                                                                                                                                              \
    if constexpr (std::is_same_v<LHSBasis, RHSBasis>)                                                                                                         \
    {                                                                                                                                                          \
        static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>,                                                                        \
                      "Can not perform " OP_NAME " between same width types with different overflow policies "                                                 \
                      "(e.g. u8 and sat_u8): convert explicitly through basis_type first");                                                                    \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::uint8_t>)                                                                                                 \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::uint16_t>)                                                                                                \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u8 and u16");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint32_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u8 and u32");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint64_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u8 and u64");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::uint128>)                                                                                \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u8 and u128");                \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u8 and unknown type");        \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::uint16_t>)                                                                                               \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::uint8_t>)                                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u16 and u8");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint32_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u16 and u32");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint64_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u16 and u64");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::uint128>)                                                                                \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u16 and u128");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u16 and unknown type");       \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::uint32_t>)                                                                                               \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::uint8_t>)                                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u32 and u8");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint16_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u32 and u16");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint64_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u32 and u64");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::uint128>)                                                                                \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u32 and u128");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u32 and unknown type");       \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, std::uint64_t>)                                                                                               \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::uint8_t>)                                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u64 and u8");                 \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint16_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u64 and u16");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint32_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u64 and u32");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, boost::int128::uint128>)                                                                                \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u64 and u128");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u64 and unknown type");       \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else if constexpr (std::is_same_v<LHSBasis, boost::int128::uint128>)                                                                                    \
    {                                                                                                                                                          \
        if constexpr (std::is_same_v<RHSBasis, std::uint8_t>)                                                                                                 \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u128 and u8");                \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint16_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u128 and u16");               \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint32_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u128 and u32");               \
        }                                                                                                                                                      \
        else if constexpr (std::is_same_v<RHSBasis, std::uint64_t>)                                                                                           \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u128 and u64");               \
        }                                                                                                                                                      \
        else                                                                                                                                                   \
        {                                                                                                                                                      \
            static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " between u128 and unknown type");      \
        }                                                                                                                                                      \
    }                                                                                                                                                          \
    else                                                                                                                                                       \
    {                                                                                                                                                          \
        static_assert(boost::safe_numbers::detail::dependent_false<LHSBasis, RHSBasis>, "Can not perform " OP_NAME " on mixed width unsigned integer types");  \
    }                                                                                                                                                          \
                                                                                                                                                               \
    return __VA_ARGS__;                                                                                                                                        \
}

#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP(OP_NAME, OP_SYMBOL)                                                                                \
    BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP_RETURNING(OP_NAME, OP_SYMBOL, auto,                                                                    \
        boost::safe_numbers::detail::unsigned_integer_basis<LHSBasis, LHSPolicy>(LHSBasis{0}))

namespace boost::safe_numbers::detail {

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP_RETURNING("comparison", operator<=>, std::strong_ordering, std::strong_ordering::equal)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP_RETURNING("equality", operator==, bool, false)

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("addition", operator+)

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
template <fundamental_unsigned_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator+=(const unsigned_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this + rhs;
    return *this;
}

// ------------------------------
// Subtraction
// ------------------------------

namespace impl {

#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_sub_overflow) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_sub(T lhs, T rhs, T& result)
{
    return __builtin_sub_overflow(lhs, rhs, &result);
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_sub(T lhs, T rhs, T& result)
{
    if constexpr (std::is_same_v<T, std::uint8_t>)
    {
        return _subborrow_u8(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint16_t>)
    {
        return _subborrow_u16(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint32_t>)
    {
        return _subborrow_u32(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint64_t>)
    {
        return _subborrow_u64(0, lhs, rhs, &result);
    }
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_sub(T lhs, T rhs, T& result)
{
    if constexpr (std::is_same_v<T, std::uint8_t>)
    {
        return _subborrow_u8(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint16_t>)
    {
        return _subborrow_u16(0, lhs, rhs, &result);
    }
    else if constexpr (std::is_same_v<T, std::uint32_t>)
    {
        return _subborrow_u32(0, lhs, rhs, &result);
    }
    else
    {
        // x86 windows does not provide _subborrow_u64 so fall back to normal impl
        result = lhs - rhs;
        return result > lhs;
    }
}

#endif

template <std::unsigned_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE bool unsigned_no_intrin_sub(const T lhs, const T rhs, T& result) noexcept
{
    if constexpr (std::is_same_v<T, std::uint8_t> || std::is_same_v<T, std::uint16_t>)
    {
        result = static_cast<T>(static_cast<std::uint32_t>(lhs - rhs));
    }
    else
    {
        result = static_cast<T>(lhs - rhs);
    }

    return result > lhs;
}

BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE bool unsigned_no_intrin_sub(const int128::uint128& lhs, const int128::uint128& rhs, int128::uint128& result) noexcept
{
    result = lhs - rhs;
    return result > lhs;
}

} // namespace impl

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct sub_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        auto handle_underflow = [&res]
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            // Saturation produces a defined value, so it must keep evaluating at
            // constant evaluation time instead of failing the build with a throw
            if (std::is_constant_evaluated() && !policy_equals<Policy>(overflow_policy::saturate) && !is_user_handler_v<Policy>)
            {
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u8 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u16 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u32 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u64 subtraction")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u128 subtraction")); // LCOV_EXCL_LINE
                }
            }
            else
            #endif
            {
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
                {
                    static_cast<void>(res);
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, underflow_sub_msg<BasisType>());
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
                {
                    res = std::numeric_limits<BasisType>::min();
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::strict))
                {
                    static_cast<void>(res);
                    std::exit(EXIT_FAILURE);
                }
                else if constexpr (is_user_handler_v<Policy>)
                {
                    res = Policy.on_error(error_kind::underflow, res, underflow_sub_msg<BasisType>());
                }
                else
                {
                    static_cast<void>(res);
                    BOOST_SAFE_NUMBERS_UNREACHABLE;
                }
            }
        };

        if constexpr (!std::is_same_v<BasisType, int128::uint128>)
        {
            #if (BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_sub_overflow) || BOOST_SAFE_NUMBERS_HAS_BUILTIN(_subborrow_u64) || defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN)) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            if (!std::is_constant_evaluated())
            {
                const bool underflowed {impl::unsigned_intrin_sub(lhs_basis, rhs_basis, res)};

                // A constant subtraction that underflows is a build error under the error
                // policies (throw_exception, strict); value policies are excluded.
                #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
                {
                    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_difference_fits(lhs_basis, rhs_basis, !underflowed), "unsigned subtraction underflow", lhs_basis, rhs_basis);
                }
                #endif

                if (underflowed)
                {
                    handle_underflow();
                }

                return result_type{res};
            }

            #endif
        }

        const bool underflowed {impl::unsigned_no_intrin_sub(lhs_basis, rhs_basis, res)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_difference_fits(lhs_basis, rhs_basis, !underflowed), "unsigned subtraction underflow", lhs_basis, rhs_basis);
        }
        #endif

        if (underflowed)
        {
            handle_underflow();
        }

        return result_type{res};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct sub_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto underflowed {impl::unsigned_no_intrin_sub(lhs_basis, rhs_basis, res)};
        return std::make_pair(result_type{res}, underflowed);
    }
};

// Partial specialization for checked policy
template <fundamental_unsigned_integral BasisType>
struct sub_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto underflowed {impl::unsigned_no_intrin_sub(lhs_basis, rhs_basis, res)};
        return underflowed ? std::nullopt : std::make_optional(result_type{res});
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto sub_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return sub_helper<Policy, BasisType>::apply(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_sub(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
    {
        if (std::is_constant_evaluated())
        {
            BasisType res {};
            if (impl::unsigned_no_intrin_sub(static_cast<BasisType>(lhs), static_cast<BasisType>(rhs), res))
            {
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u8 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u16 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u32 subtraction")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u64 subtraction")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("Underflow detected in u128 subtraction")); // LCOV_EXCL_LINE
                }
            }

            return unsigned_integer_basis<BasisType, ErrorPolicy>{res};
        }
    }

    #endif

    return sub_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("subtraction", operator-)

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
template <fundamental_unsigned_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator-=(const unsigned_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this - rhs;
    return *this;
}

// ------------------------------
// Multiplication
// ------------------------------

namespace impl {

#if BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_mul_overflow) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_mul(const T lhs, const T rhs, T& result)
{
    return __builtin_mul_overflow(lhs, rhs, &result);
}

#ifdef BOOST_INT128_HAS_INT128

inline BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_ATTRIBUTE bool unsigned_intrin_mul(const int128::uint128 lhs, const int128::uint128 rhs, int128::uint128& result)
{
    __uint128_t builtin_result;
    const auto overflow {__builtin_mul_overflow(static_cast<__uint128_t>(lhs), static_cast<__uint128_t>(rhs), &builtin_result)};
    result = builtin_result;
    return overflow;
}

#endif

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_mul(const T lhs, const T rhs, T& result)
{
    if constexpr (std::is_same_v<T, std::uint64_t>)
    {
        std::uint64_t high;
        result = _umul128(lhs, rhs, &high);
        return high != 0U;
    }
    else
    {
        static_assert(sizeof(T) < sizeof(std::uint64_t));

        using promoted_type = std::conditional_t<std::is_same_v<T, std::uint8_t>, std::uint_fast16_t,
                                 std::conditional_t<std::is_same_v<T, std::uint16_t>, std::uint_fast32_t, std::uint_fast64_t>>;

        const auto temp {static_cast<promoted_type>(lhs) * rhs};
        result = static_cast<T>(temp);
        return temp > static_cast<promoted_type>(std::numeric_limits<T>::max());
    }
}

#elif defined(BOOST_SAFENUMBERS_HAS_WINDOWS_ARM64_INTRIN) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

template <std::unsigned_integral T>
bool BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE unsigned_intrin_mul(const T lhs, const T rhs, T& result)
{
    if constexpr (std::is_same_v<T, std::uint64_t>)
    {
        result = lhs * rhs;
        return __umulh(lhs, rhs) != 0U;
    }
    else
    {
        static_assert(sizeof(T) < sizeof(std::uint64_t));

        using promoted_type = std::conditional_t<std::is_same_v<T, std::uint8_t>, std::uint_fast16_t,
                                 std::conditional_t<std::is_same_v<T, std::uint16_t>, std::uint_fast32_t, std::uint_fast64_t>>;

        const auto temp {static_cast<promoted_type>(lhs) * rhs};
        result = static_cast<T>(temp);
        return temp > static_cast<promoted_type>(std::numeric_limits<T>::max());
    }
}

#endif

template <std::unsigned_integral T>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE bool no_intrin_mul(const T lhs, const T rhs, T& result)
{
    using promoted_type = std::conditional_t<std::is_same_v<T, std::uint8_t>, std::uint_fast16_t,
                             std::conditional_t<std::is_same_v<T, std::uint16_t>, std::uint_fast32_t,
                                std::conditional_t<std::is_same_v<T, std::uint32_t>, std::uint_fast64_t, int128::uint128>>>;

    const auto temp {static_cast<promoted_type>(lhs) * rhs};
    result = static_cast<T>(temp);
    return temp > static_cast<promoted_type>(std::numeric_limits<T>::max());
}

BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE bool no_intrin_mul(const int128::uint128& lhs, const int128::uint128& rhs, int128::uint128& result) noexcept
{
    result = lhs * rhs;
    return rhs != 0U && lhs > (std::numeric_limits<int128::uint128>::max() / rhs);
}

} // namespace impl

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct mul_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        auto handle_overflow = [&res]
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            // Saturation produces a defined value, so it must keep evaluating at
            // constant evaluation time instead of failing the build with a throw
            if (std::is_constant_evaluated() && !policy_equals<Policy>(overflow_policy::saturate) && !is_user_handler_v<Policy>)
            {
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u8 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u16 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u32 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u64 multiplication")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u128 multiplication")); // LCOV_EXCL_LINE
                }
            }
            else
            #endif
            {
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
                {
                    static_cast<void>(res);
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, overflow_mul_msg<BasisType>());
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
                {
                    res = std::numeric_limits<BasisType>::max();
                }
                else if constexpr (policy_equals<Policy>(overflow_policy::strict))
                {
                    static_cast<void>(res);
                    std::exit(EXIT_FAILURE);
                }
                else if constexpr (is_user_handler_v<Policy>)
                {
                    res = Policy.on_error(error_kind::overflow, res, overflow_mul_msg<BasisType>());
                }
                else
                {
                    static_cast<void>(res);
                    BOOST_SAFE_NUMBERS_UNREACHABLE;
                }
            }
        };

        // We have an intrin path, but only with __builtin_mul_overflow
        #if BOOST_SAFE_NUMBERS_HAS_BUILTIN(_umul128) || !defined(BOOST_INT128_HAS_INT128)
        if constexpr (!std::is_same_v<BasisType, int128::uint128>)
        #endif
        {
            #if (BOOST_SAFE_NUMBERS_HAS_BUILTIN(__builtin_mul_overflow) || BOOST_SAFE_NUMBERS_HAS_BUILTIN(_umul128)) && !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

            if (!std::is_constant_evaluated())
            {
                const bool overflowed {impl::unsigned_intrin_mul(lhs_basis, rhs_basis, res)};

                // A constant multiplication that overflows is a build error under the error
                // policies (throw_exception, strict); value policies are excluded.
                #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
                if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
                {
                    BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_product_fits(lhs_basis, rhs_basis, !overflowed), "unsigned multiplication overflow", lhs_basis, rhs_basis);
                }
                #endif

                if (overflowed)
                {
                    handle_overflow();
                }

                return result_type{res};
            }

            #endif
        }

        const bool overflowed {impl::no_intrin_mul(lhs_basis, rhs_basis, res)};

        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(ca_product_fits(lhs_basis, rhs_basis, !overflowed), "unsigned multiplication overflow", lhs_basis, rhs_basis);
        }
        #endif

        if (overflowed)
        {
            handle_overflow();
        }

        return result_type{res};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct mul_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto overflowed {impl::no_intrin_mul(lhs_basis, rhs_basis, res)};
        return std::make_pair(result_type{res}, overflowed);
    }
};

// Partial specialization for checked policy
template <fundamental_unsigned_integral BasisType>
struct mul_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto lhs_basis {static_cast<BasisType>(lhs)};
        const auto rhs_basis {static_cast<BasisType>(rhs)};
        BasisType res {};

        // No overflow intrinsic here on purpose: the *.with.overflow intrinsics
        // block loop vectorization when the flag is consumed as a value, while
        // this compare form vectorizes and emits the same scalar code.
        const auto overflowed {impl::no_intrin_mul(lhs_basis, rhs_basis, res)};
        return overflowed ? std::nullopt : std::make_optional(result_type{res});
    }
};

// Partial specialization for widening policy
template <fundamental_unsigned_integral BasisType>
struct mul_helper<overflow_policy::widen, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
    {
        using promoted_type = promoted_type<BasisType>;
        static_assert(!std::is_same_v<promoted_type, bool>, "Widening policy with uint128 is not supported");

        using result_type = unsigned_integer_basis<promoted_type, TypePolicy>;
        return result_type{static_cast<promoted_type>(static_cast<promoted_type>(static_cast<BasisType>(lhs)) * static_cast<BasisType>(rhs))};
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto mul_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return mul_helper<Policy, BasisType>::apply(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_mul(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
    {
        if (std::is_constant_evaluated())
        {
            BasisType res {};
            if (impl::no_intrin_mul(static_cast<BasisType>(lhs), static_cast<BasisType>(rhs), res))
            {
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u8 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u16 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u32 multiplication")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u64 multiplication")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("Overflow detected in u128 multiplication")); // LCOV_EXCL_LINE
                }
            }

            return unsigned_integer_basis<BasisType, ErrorPolicy>{res};
        }
    }

    #endif

    return mul_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("multiplication", operator*)

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
template <fundamental_unsigned_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator*=(const unsigned_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this * rhs;
    return *this;
}

// ------------------------------
// Division
// ------------------------------

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct div_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_div<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto divisor {static_cast<BasisType>(rhs)};

        // Divide-by-zero throws or exits under every policy that reaches this template
        // (throw_exception, saturate, strict), so a constant zero divisor is always a bug.
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (!is_user_handler_v<Policy>)
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(divisor != 0U, "unsigned division by zero", divisor);
        }
        #endif

        if (divisor == 0U) [[unlikely]]
        {
            if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, div_by_zero_msg<BasisType>());
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, div_by_zero_msg<BasisType>());
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                return result_type{Policy.on_error(error_kind::divide_by_zero, static_cast<BasisType>(lhs), div_by_zero_msg<BasisType>())};
            }
            else
            {
                BOOST_SAFE_NUMBERS_UNREACHABLE;
            }
        }

        if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
        {
            return result_type{static_cast<BasisType>(static_cast<BasisType>(lhs) / static_cast<BasisType>(rhs))};
        }
        else
        {
            return result_type{static_cast<BasisType>(lhs) / static_cast<BasisType>(rhs)};
        }
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct div_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto divisor {static_cast<BasisType>(rhs)};

        // overflow_tuple divide-by-zero throws, so a constant zero divisor is a build error
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(divisor != 0U, "unsigned division by zero", divisor);
        #endif

        if (divisor == 0U) [[unlikely]]
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, div_by_zero_msg<BasisType>());
        }

        if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
        {
            return std::make_pair(result_type{static_cast<BasisType>(static_cast<BasisType>(lhs) / divisor)}, false);
        }
        else
        {
            return std::make_pair(result_type{static_cast<BasisType>(lhs) / divisor}, false);
        }
    }
};

// Partial specialization for checked policy
template <fundamental_unsigned_integral BasisType>
struct div_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto divisor {static_cast<BasisType>(rhs)};
        if (divisor == 0U) [[unlikely]]
        {
            return std::nullopt;
        }

        if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
        {
            return std::make_optional(result_type{static_cast<BasisType>(static_cast<BasisType>(lhs) / divisor)});
        }
        else
        {
            return std::make_optional(result_type{static_cast<BasisType>(lhs) / divisor});
        }
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto div_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_equals<Policy>(overflow_policy::checked) || policy_is_nothrow_div<Policy, BasisType>())
{
    return div_helper<Policy, BasisType>::apply(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_div(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    // Divide-by-zero throws under both throw_exception and saturate,
    // so both keep the clean constant evaluation diagnostic
    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception) || policy_equals<ErrorPolicy>(overflow_policy::saturate))
    {
        if (std::is_constant_evaluated())
        {
            const auto divisor {static_cast<BasisType>(rhs)};
            if (divisor == 0U) [[unlikely]]
            {
                // The literal has to be at the throw, which is what the compiler quotes
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u8 division by zero")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u16 division by zero")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u32 division by zero")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u64 division by zero")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u128 division by zero")); // LCOV_EXCL_LINE
                }
            }

            if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
            {
                return unsigned_integer_basis<BasisType, ErrorPolicy>{static_cast<BasisType>(static_cast<BasisType>(lhs) / divisor)};
            }
            else
            {
                return unsigned_integer_basis<BasisType, ErrorPolicy>{static_cast<BasisType>(lhs) / divisor};
            }
        }
    }

    #endif

    return div_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("division", operator/)

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
template <fundamental_unsigned_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator/=(const unsigned_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this / rhs;
    return *this;
}

// ------------------------------
// Modulo
// ------------------------------

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct mod_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_div<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto divisor {static_cast<BasisType>(rhs)};

        // Modulo-by-zero throws or exits under every policy that reaches this template
        // (throw_exception, saturate, strict), so a constant zero divisor is always a bug.
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (!is_user_handler_v<Policy>)
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(divisor != 0U, "unsigned modulo by zero", divisor);
        }
        #endif

        if (divisor == 0U) [[unlikely]]
        {
            if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, mod_by_zero_msg<BasisType>());
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, mod_by_zero_msg<BasisType>());
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                return result_type{Policy.on_error(error_kind::divide_by_zero, static_cast<BasisType>(lhs), mod_by_zero_msg<BasisType>())};
            }
            else
            {
                BOOST_SAFE_NUMBERS_UNREACHABLE;
            }
        }

        if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
        {
            return result_type{static_cast<BasisType>(static_cast<BasisType>(lhs) % static_cast<BasisType>(rhs))};
        }
        else
        {
            return result_type{static_cast<BasisType>(lhs) % static_cast<BasisType>(rhs)};
        }
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct mod_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto divisor {static_cast<BasisType>(rhs)};

        // overflow_tuple modulo-by-zero throws, so a constant zero divisor is a build error
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(divisor != 0U, "unsigned modulo by zero", divisor);
        #endif

        if (divisor == 0U) [[unlikely]]
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, mod_by_zero_msg<BasisType>());
        }

        if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
        {
            return std::make_pair(result_type{static_cast<BasisType>(static_cast<BasisType>(lhs) % divisor)}, false);
        }
        else
        {
            return std::make_pair(result_type{static_cast<BasisType>(lhs) % divisor}, false);
        }
    }
};

// Partial specialization for checked policy
template <fundamental_unsigned_integral BasisType>
struct mod_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto divisor {static_cast<BasisType>(rhs)};
        if (divisor == 0U) [[unlikely]]
        {
            return std::nullopt;
        }

        if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
        {
            return std::make_optional(result_type{static_cast<BasisType>(static_cast<BasisType>(lhs) % divisor)});
        }
        else
        {
            return std::make_optional(result_type{static_cast<BasisType>(lhs) % divisor});
        }
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto mod_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_equals<Policy>(overflow_policy::checked) || policy_is_nothrow_div<Policy, BasisType>())
{
    return mod_helper<Policy, BasisType>::apply(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_mod(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis<BasisType, ErrorPolicy>
{
    #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)

    // Modulo-by-zero throws under both throw_exception and saturate,
    // so both keep the clean constant evaluation diagnostic
    if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception) || policy_equals<ErrorPolicy>(overflow_policy::saturate))
    {
        if (std::is_constant_evaluated())
        {
            const auto divisor {static_cast<BasisType>(rhs)};
            if (divisor == 0U) [[unlikely]]
            {
                // The literal has to be at the throw, which is what the compiler quotes
                if constexpr (std::is_same_v<BasisType, std::uint8_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u8 modulo by zero")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint16_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u16 modulo by zero")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint32_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u32 modulo by zero")); // LCOV_EXCL_LINE
                }
                else if constexpr (std::is_same_v<BasisType, std::uint64_t>)
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u64 modulo by zero")); // LCOV_EXCL_LINE
                }
                else
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("Unsigned u128 modulo by zero")); // LCOV_EXCL_LINE
                }
            }

            if constexpr (std::is_same_v<BasisType, std::uint8_t> || std::is_same_v<BasisType, std::uint16_t>)
            {
                return unsigned_integer_basis<BasisType, ErrorPolicy>{static_cast<BasisType>(static_cast<BasisType>(lhs) % divisor)};
            }
            else
            {
                return unsigned_integer_basis<BasisType, ErrorPolicy>{static_cast<BasisType>(lhs) % divisor};
            }
        }
    }

    #endif

    return mod_helper<ErrorPolicy, BasisType>::apply(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("modulo", operator%)

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
template <fundamental_unsigned_integral OtherBasisType, auto OtherPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator%=(const unsigned_integer_basis<OtherBasisType, OtherPolicy> rhs)
    noexcept(policy_is_nothrow_div<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this % rhs;
    return *this;
}

// ------------------------------
// Pre and post increment
// ------------------------------

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator++()
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    if (this->basis_ == std::numeric_limits<BasisType>::max()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, overflow_inc_msg<BasisType>());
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
            this->basis_ = ErrorPolicy.on_error(error_kind::overflow, std::numeric_limits<BasisType>::min(), overflow_inc_msg<BasisType>());
            return *this;
        }
    }

    ++this->basis_;
    return *this;
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator++(int)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
{
    if (this->basis_ == std::numeric_limits<BasisType>::max()) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, overflow_inc_msg<BasisType>());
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
            this->basis_ = ErrorPolicy.on_error(error_kind::overflow, std::numeric_limits<BasisType>::min(), overflow_inc_msg<BasisType>());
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

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator--()
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    if (this->basis_ == 0U) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, underflow_dec_msg<BasisType>());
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
            this->basis_ = ErrorPolicy.on_error(error_kind::underflow, std::numeric_limits<BasisType>::max(), underflow_dec_msg<BasisType>());
            return *this;
        }
    }

    --this->basis_;
    return *this;
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto unsigned_integer_basis<BasisType, ErrorPolicy>::operator--(int)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis
{
    if (this->basis_ == 0U) [[unlikely]]
    {
        if constexpr (policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, underflow_dec_msg<BasisType>());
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
            this->basis_ = ErrorPolicy.on_error(error_kind::underflow, std::numeric_limits<BasisType>::max(), underflow_dec_msg<BasisType>());
            return temp;
        }
    }

    const auto temp {*this};
    --this->basis_;
    return temp;
}

// ------------------------------
// Left Shift
// ------------------------------

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct shl_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;
        using core::bit_width;

        const auto raw_lhs {static_cast<BasisType>(lhs)};
        const auto raw_rhs {static_cast<BasisType>(rhs)};
        const auto lhs_width {static_cast<BasisType>(bit_width(raw_lhs))};
        constexpr auto digits {static_cast<BasisType>(std::numeric_limits<BasisType>::digits)};

        // Test the count on its own first: lhs_width + raw_rhs wraps for counts near the
        // maximum of u32, u64, and u128, which would let an out of range shift through
        const auto overflowed {raw_rhs >= digits || lhs_width + raw_rhs >= digits};

        // Left shift past the type width is an error under throw_exception and strict;
        // saturate/checked/overflow_tuple return a defined value, so they are excluded.
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            // The count alone, the value alone, and the pair only when neither explains the overflow
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(raw_rhs < digits, "unsigned left shift past type width", raw_rhs);
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(lhs_width < digits, "unsigned left shift past type width", raw_lhs);
            // Evaluated on its own, without short circuits: GCC 13 does not fold one long test of a 128-bit
            // shift, and Clang drops the location of a failure call it merges, which silences the report
            [[maybe_unused]] const bool explained {(static_cast<int>(raw_rhs >= digits) | static_cast<int>(lhs_width >= digits)) != 0};
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_BINARY(explained || !overflowed, "unsigned left shift past type width", raw_lhs, raw_rhs);
        }
        #endif

        if (overflowed)
        {
            if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, left_shift_overflow_msg<BasisType>());
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
            {
                return result_type{std::numeric_limits<BasisType>::max()};
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                const auto wrapped {static_cast<BasisType>(raw_lhs << (raw_rhs % static_cast<BasisType>(std::numeric_limits<BasisType>::digits)))};
                return result_type{Policy.on_error(error_kind::overflow, wrapped, left_shift_overflow_msg<BasisType>())};
            }
            else
            {
                BOOST_SAFE_NUMBERS_UNREACHABLE;
            }
        }

        return result_type{static_cast<BasisType>(raw_lhs << raw_rhs)};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct shl_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;
        using core::bit_width;

        const auto raw_lhs {static_cast<BasisType>(lhs)};
        const auto raw_rhs {static_cast<BasisType>(rhs)};
        const auto lhs_width {static_cast<BasisType>(bit_width(raw_lhs))};
        constexpr auto digits {static_cast<BasisType>(std::numeric_limits<BasisType>::digits)};

        // Test the count on its own first: lhs_width + raw_rhs wraps for counts near the
        // maximum of u32, u64, and u128, which would let an out of range shift through
        const auto overflowed {raw_rhs >= digits || lhs_width + raw_rhs >= digits};

        // Guard against UB: shifting by >= digits is undefined behavior
        if (raw_rhs >= digits)
        {
            return std::make_pair(result_type{BasisType{0}}, true);
        }

        return std::make_pair(result_type{static_cast<BasisType>(raw_lhs << raw_rhs)}, overflowed);
    }
};

// Partial specialization for checked policy
template <fundamental_unsigned_integral BasisType>
struct shl_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;
        using core::bit_width;

        const auto raw_lhs {static_cast<BasisType>(lhs)};
        const auto raw_rhs {static_cast<BasisType>(rhs)};
        const auto lhs_width {static_cast<BasisType>(bit_width(raw_lhs))};
        constexpr auto digits {static_cast<BasisType>(std::numeric_limits<BasisType>::digits)};

        // Test the count on its own first: lhs_width + raw_rhs wraps for counts near the
        // maximum of u32, u64, and u128, which would let an out of range shift through
        const auto overflowed {raw_rhs >= digits || lhs_width + raw_rhs >= digits};

        return overflowed ? std::nullopt : std::make_optional(result_type{static_cast<BasisType>(raw_lhs << raw_rhs)});
    }
};

// Partial specialization for widening policy: the checked left shift of the wider type
template <fundamental_unsigned_integral BasisType>
struct shl_helper<overflow_policy::widen, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    {
        if constexpr (std::is_same_v<BasisType, int128::uint128>)
        {
            static_assert(dependent_false<BasisType>, "Widening policy with uint128 is not supported");
            static_cast<void>(rhs);
            return lhs;
        }
        else
        {
            using wide_basis = promoted_type<BasisType>;
            using wide_type = unsigned_integer_basis<wide_basis>;

            // The default wider type throws, whatever the policy of the operands is
            const auto shifted {wide_type{static_cast<wide_basis>(static_cast<BasisType>(lhs))} <<
                                wide_type{static_cast<wide_basis>(static_cast<BasisType>(rhs))}};

            return unsigned_integer_basis<wide_basis, TypePolicy>{static_cast<wide_basis>(shifted)};
        }
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto shl_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(!policy_equals<Policy>(overflow_policy::widen) && policy_is_nothrow_arith<Policy, BasisType>())
{
    return shl_helper<Policy, BasisType>::apply(lhs, rhs);
}

// ------------------------------
// Right Shift
// ------------------------------

// Primary template for non-tuple policies
template <auto Policy, fundamental_unsigned_integral BasisType>
struct shr_helper
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs)
        noexcept(policy_is_nothrow_arith<Policy, BasisType>())
        -> unsigned_integer_basis<BasisType, TypePolicy>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto raw_lhs {static_cast<BasisType>(lhs)};
        const auto raw_rhs {static_cast<BasisType>(rhs)};
        const auto overflowed {raw_rhs >= static_cast<BasisType>(std::numeric_limits<BasisType>::digits)};

        // Right shift past the type width is an error under throw_exception and strict;
        // saturate/checked/overflow_tuple return a defined value, so they are excluded.
        #ifdef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
        if constexpr (policy_equals<Policy>(overflow_policy::throw_exception) || policy_equals<Policy>(overflow_policy::strict))
        {
            BOOST_SAFE_NUMBERS_DETAIL_ASSERT_UNARY(!overflowed, "unsigned right shift past type width", raw_rhs);
        }
        #endif

        if (overflowed)
        {
            if constexpr (policy_equals<Policy>(overflow_policy::throw_exception))
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, right_shift_overflow_msg<BasisType>());
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::saturate))
            {
                return result_type{BasisType{0}};
            }
            else if constexpr (policy_equals<Policy>(overflow_policy::strict))
            {
                std::exit(EXIT_FAILURE);
            }
            else if constexpr (is_user_handler_v<Policy>)
            {
                const auto wrapped {static_cast<BasisType>(raw_lhs >> (raw_rhs % static_cast<BasisType>(std::numeric_limits<BasisType>::digits)))};
                return result_type{Policy.on_error(error_kind::overflow, wrapped, right_shift_overflow_msg<BasisType>())};
            }
            else
            {
                BOOST_SAFE_NUMBERS_UNREACHABLE;
            }
        }

        return result_type{static_cast<BasisType>(raw_lhs >> raw_rhs)};
    }
};

// Partial specialization for overflow_tuple policy
template <fundamental_unsigned_integral BasisType>
struct shr_helper<overflow_policy::overflow_tuple, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::pair<unsigned_integer_basis<BasisType, TypePolicy>, bool>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto raw_lhs {static_cast<BasisType>(lhs)};
        const auto raw_rhs {static_cast<BasisType>(rhs)};
        const auto overflowed {raw_rhs >= static_cast<BasisType>(std::numeric_limits<BasisType>::digits)};

        if (overflowed)
        {
            return std::make_pair(result_type{BasisType{0}}, true);
        }

        return std::make_pair(result_type{static_cast<BasisType>(raw_lhs >> raw_rhs)}, false);
    }
};

// Partial specialization for checked policy
template <fundamental_unsigned_integral BasisType>
struct shr_helper<overflow_policy::checked, BasisType>
{
    template <auto TypePolicy>
    BOOST_SAFE_NUMBERS_HOST_DEVICE
    [[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE static constexpr auto apply(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                              const unsigned_integer_basis<BasisType, TypePolicy> rhs) noexcept
        -> std::optional<unsigned_integer_basis<BasisType, TypePolicy>>
    {
        using result_type = unsigned_integer_basis<BasisType, TypePolicy>;

        const auto raw_lhs {static_cast<BasisType>(lhs)};
        const auto raw_rhs {static_cast<BasisType>(rhs)};
        const auto overflowed {raw_rhs >= static_cast<BasisType>(std::numeric_limits<BasisType>::digits)};

        return overflowed ? std::nullopt : std::make_optional(result_type{static_cast<BasisType>(raw_lhs >> raw_rhs)});
    }
};

template <auto Policy, fundamental_unsigned_integral BasisType, auto TypePolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto shr_impl(const unsigned_integer_basis<BasisType, TypePolicy> lhs,
                                      const unsigned_integer_basis<BasisType, TypePolicy> rhs)
    noexcept(policy_is_nothrow_arith<Policy, BasisType>())
{
    return shr_helper<Policy, BasisType>::apply(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_shl(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>())
{
    return shl_impl<ErrorPolicy>(lhs, rhs);
}

template <fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE constexpr auto binary_shr(const unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>())
{
    return shr_impl<ErrorPolicy>(lhs, rhs);
}

} // namespace boost::safe_numbers::detail

// ------------------------------
// Saturating Math
// ------------------------------

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_add(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::add_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating addition", saturating_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_sub(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::sub_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating subtraction", saturating_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_mul(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::mul_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating multiplication", saturating_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_div(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::div_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating division", saturating_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_mod(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::mod_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating modulo", saturating_mod)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_add(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::add_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing addition", overflowing_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_sub(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::sub_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing subtraction", overflowing_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_mul(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::mul_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing multiplication", overflowing_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_div(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::div_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing division", overflowing_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_mod(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::mod_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing modulo", overflowing_mod)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_add(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::add_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked addition", checked_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_sub(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::sub_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked subtraction", checked_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_mul(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::mul_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked multiplication", checked_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_div(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::div_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked division", checked_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_mod(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::mod_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked modulo", checked_mod)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_add(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::add_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict addition", strict_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_sub(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::sub_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict subtraction", strict_sub)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_mul(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::mul_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict multiplication", strict_mul)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_div(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::div_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict division", strict_div)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_mod(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::mod_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict modulo", strict_mod)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto widening_add(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                          const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
{
    return detail::add_impl<overflow_policy::widen>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("widening add", widening_add)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto widening_mul(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                          const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
{
    return detail::mul_impl<overflow_policy::widen>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("widening mul", widening_mul)

// ------------------------------
// Saturating Shift
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_shl(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::shl_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating left shift", saturating_shl)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto saturating_shr(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                            const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::shr_impl<overflow_policy::saturate>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("saturating right shift", saturating_shr)

// ------------------------------
// Overflowing Shift
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_shl(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::shl_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing left shift", overflowing_shl)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto overflowing_shr(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                             const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::pair<detail::unsigned_integer_basis<BasisType, ErrorPolicy>, bool>
{
    return detail::shr_impl<overflow_policy::overflow_tuple>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("overflowing right shift", overflowing_shr)

// ------------------------------
// Checked Shift
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_shl(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::shl_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked left shift", checked_shl)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
BOOST_SAFE_NUMBERS_HOST_DEVICE
[[nodiscard]] BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC constexpr auto checked_shr(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                         const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> std::optional<detail::unsigned_integer_basis<BasisType, ErrorPolicy>>
{
    return detail::shr_impl<overflow_policy::checked>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("checked right shift", checked_shr)

// ------------------------------
// Strict Shift
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_shl(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::shl_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict left shift", strict_shl)

BOOST_SAFE_NUMBERS_EXPORT template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto strict_shr(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                        const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs) noexcept
    -> detail::unsigned_integer_basis<BasisType, ErrorPolicy>
{
    return detail::shr_impl<overflow_policy::strict>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP("strict right shift", strict_shr)

// ------------------------------
// Generic policy-parameterized functions
// ------------------------------

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto add(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy != overflow_policy::throw_exception)
{
    if constexpr (Policy == overflow_policy::throw_exception)
    {
        // Operand types with a non-throwing type-level policy must not fall back to
        // their own operator, so route them straight to the throwing implementation
        if constexpr (detail::policy_equals<ErrorPolicy>(overflow_policy::throw_exception))
        {
            return lhs + rhs;
        }
        else
        {
            return detail::add_impl<overflow_policy::throw_exception>(lhs, rhs);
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

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto sub(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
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
            return detail::sub_impl<overflow_policy::throw_exception>(lhs, rhs);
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

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto mul(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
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
            return detail::mul_impl<overflow_policy::throw_exception>(lhs, rhs);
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

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto div(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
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
            return detail::div_impl<overflow_policy::throw_exception>(lhs, rhs);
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

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto mod(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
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
            return detail::mod_impl<overflow_policy::throw_exception>(lhs, rhs);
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

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto shl(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy != overflow_policy::throw_exception && Policy != overflow_policy::widen)
{
    return detail::shl_impl<Policy>(lhs, rhs);
}

BOOST_SAFE_NUMBERS_EXPORT template <overflow_policy Policy, detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
[[nodiscard]] constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto shr(const detail::unsigned_integer_basis<BasisType, ErrorPolicy> lhs,
                                 const detail::unsigned_integer_basis<BasisType, ErrorPolicy> rhs)
    noexcept(Policy != overflow_policy::throw_exception)
{
    // A right shift can not grow, so there is nothing for widen to do
    if constexpr (Policy == overflow_policy::widen)
    {
        static_assert(detail::dependent_false<BasisType>, "Policy is not supported for right shift");
    }
    else
    {
        return detail::shr_impl<Policy>(lhs, rhs);
    }
}

// ------------------------------
// Compound bitwise operators
// ------------------------------

template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
constexpr auto detail::unsigned_integer_basis<BasisType, ErrorPolicy>::operator&=(const unsigned_integer_basis rhs) noexcept
    -> unsigned_integer_basis&
{
    *this = *this & rhs;
    return *this;
}

template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
constexpr auto detail::unsigned_integer_basis<BasisType, ErrorPolicy>::operator|=(const unsigned_integer_basis rhs) noexcept
    -> unsigned_integer_basis&
{
    *this = *this | rhs;
    return *this;
}

template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
constexpr auto detail::unsigned_integer_basis<BasisType, ErrorPolicy>::operator^=(const unsigned_integer_basis rhs) noexcept
    -> unsigned_integer_basis&
{
    *this = *this ^ rhs;
    return *this;
}

template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto detail::unsigned_integer_basis<BasisType, ErrorPolicy>::operator<<=(const unsigned_integer_basis rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this << rhs;
    return *this;
}

template <detail::fundamental_unsigned_integral BasisType, auto ErrorPolicy>
constexpr BOOST_SAFE_NUMBERS_DETAIL_CA_INLINE_PUBLIC auto detail::unsigned_integer_basis<BasisType, ErrorPolicy>::operator>>=(const unsigned_integer_basis rhs)
    noexcept(policy_is_nothrow_arith<ErrorPolicy, BasisType>()) -> unsigned_integer_basis&
{
    *this = *this >> rhs;
    return *this;
}

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP
#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_UNSIGNED_INTEGER_OP_RETURNING

#endif // BOOST_SAFE_NUMBERS_DETAIL_UNSIGNED_INTEGER_BASIS_HPP
