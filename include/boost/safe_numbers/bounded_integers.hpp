// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_BOUNDED_INTEGERS_HPP
#define BOOST_SAFE_NUMBERS_BOUNDED_INTEGERS_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/int128/string.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <boost/throw_exception.hpp>
#include <concepts>
#include <compare>
#include <limits>
#include <stdexcept>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <optional>
#include <string>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers {

namespace detail {

template <fundamental_unsigned_integral T>
auto to_string_val(T val) -> std::string
{
    using std::to_string;
    using boost::int128::to_string;
    return to_string(val);
}

template <fundamental_signed_integral T>
auto to_string_val(T val) -> std::string
{
    using std::to_string;
    using boost::int128::to_string;
    return to_string(val);
}

// Range checks that take the bounds as runtime parameters. A bound of 0 reaches
// the comparison as a parameter rather than a literal, so an unsigned check does
// not trip the "pointless comparison of unsigned integer with zero" diagnostic
// (for example NVCC warning 186) when Min is 0.
template <typename U>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto out_of_bounds(const U value, const U min_val, const U max_val) noexcept -> bool
{
    return value < min_val || value > max_val;
}

template <typename U>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto below_bound(const U value, const U min_val) noexcept -> bool
{
    return value < min_val;
}

} // namespace detail

BOOST_SAFE_NUMBERS_EXPORT template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
class bounded_uint
{
public:

    using basis_type = std::conditional_t<(std::numeric_limits<std::uint8_t>::max() >= detail::raw_value(Max)), u8,
                           std::conditional_t<(std::numeric_limits<std::uint16_t>::max() >= detail::raw_value(Max)), u16,
                               std::conditional_t<(std::numeric_limits<std::uint32_t>::max() >= detail::raw_value(Max)), u32,
                                   std::conditional_t<(std::numeric_limits<std::uint64_t>::max() >= detail::raw_value(Max)), u64, u128>>>>;

private:

    using underlying_type = detail::underlying_type_t<basis_type>;
    basis_type basis_ {};

    // Hands the declared domain to the optimizer whenever a value leaves the type, so
    // that a check on the receiving type which the domain makes impossible (the overflow
    // check of a wider addition or multiplication, for example) can be deleted. Runtime
    // only: constant evaluation already knows the value.
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr void assume_domain() const noexcept
    {
        if constexpr (std::is_integral_v<underlying_type>)
        {
            if (!detail::is_constant_evaluated())
            {
                // The bounds are folded to constants first so the assumption is a pure
                // comparison; a bound equal to the type's own limit is left out
                constexpr auto lo {static_cast<underlying_type>(detail::raw_value(Min))};
                constexpr auto hi {static_cast<underlying_type>(detail::raw_value(Max))};
                constexpr bool has_lo {lo > std::numeric_limits<underlying_type>::min()};
                constexpr bool has_hi {hi < std::numeric_limits<underlying_type>::max()};
                const auto raw {static_cast<underlying_type>(basis_)};

                if constexpr (has_lo && has_hi)
                {
                    BOOST_SAFE_NUMBERS_ASSUME(raw >= lo && raw <= hi);
                }
                else if constexpr (has_lo)
                {
                    BOOST_SAFE_NUMBERS_ASSUME(raw >= lo);
                }
                else if constexpr (has_hi)
                {
                    BOOST_SAFE_NUMBERS_ASSUME(raw <= hi);
                }
            }
        }
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto add_op(bounded_uint lhs, bounded_uint rhs) -> bounded_uint;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto sub_op(bounded_uint lhs, bounded_uint rhs) -> bounded_uint;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto mul_op(bounded_uint lhs, bounded_uint rhs) -> bounded_uint;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto div_op(bounded_uint lhs, bounded_uint rhs) -> bounded_uint;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto mod_op(bounded_uint lhs, bounded_uint rhs) -> bounded_uint;

public:

    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(const basis_type val)
    {
        constexpr auto min_raw {static_cast<underlying_type>(detail::raw_value(Min))};
        constexpr auto max_raw {static_cast<underlying_type>(detail::raw_value(Max))};
        constexpr auto min_val {basis_type{min_raw}};
        constexpr auto max_val {basis_type{max_raw}};

        if (val < min_val || val > max_val)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (detail::is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint value out of range")); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint value out of range");
            }
        }

        basis_ = val;
    }

    // Only underlying_type itself, not what converts to it. Without a default template argument
    // nested braces can not convert to it either
    template <typename T>
        requires std::is_same_v<T, underlying_type>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(const T val) : bounded_uint{basis_type{val}} {}

    // Any other integer type is compared with the bounds by value, before it is narrowed
    template <detail::fundamental_integer T>
        requires (!std::is_same_v<T, underlying_type>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(const T val)
    {
        constexpr auto min_raw {static_cast<underlying_type>(detail::raw_value(Min))};
        constexpr auto max_raw {static_cast<underlying_type>(detail::raw_value(Max))};

        if (detail::integer_less(val, min_raw) || detail::integer_less(max_raw, val))
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (detail::is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint value out of range")); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint value out of range");
            }
        }

        basis_ = basis_type{static_cast<underlying_type>(val)};
    }

    // An enumeration or class type converts once, then its value is checked as that integer type.
    // An enumeration is taken by value, so that a bit-field can be an argument
    template <typename T>
        requires (std::is_enum_v<T> && detail::indirect_integer<T>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(const T val)
        : bounded_uint{detail::implicit_value<detail::implicit_arithmetic_t<T>>(val)} {}

    // A class that converts to this type, also explicitly, or implicitly to basis_type is left
    // to their constructors, which T&& would otherwise beat
    template <typename T>
        requires (!std::is_enum_v<std::remove_cvref_t<T>> && detail::indirect_integer<T&&> &&
                  !detail::converts_to_target<T&&, bounded_uint> && !std::is_convertible_v<T&&, basis_type>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(T&& val)
        : bounded_uint{detail::implicit_value<detail::implicit_arithmetic_t<T&&>>(std::forward<T>(val))} {}

    // Floating and character types would be narrowed or reinterpreted
    template <detail::non_integer_arithmetic T>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(T) = delete;

    template <typename T>
        requires std::is_same_v<T, bool>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_uint(T) noexcept
    {
        static_assert(detail::dependent_false<T>, "Construction from bool is not allowed");
    }

    template <typename OtherBasis>
        requires (detail::is_unsigned_library_type_v<OtherBasis> || detail::is_fundamental_unsigned_integral_v<OtherBasis>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator OtherBasis() const
    {
        assume_domain();
        const auto raw {static_cast<detail::underlying_type_t<basis_type>>(basis_)};

        if constexpr (sizeof(OtherBasis) < sizeof(basis_type))
        {
            using raw_other = detail::underlying_type_t<OtherBasis>;
            if (raw > static_cast<detail::underlying_type_t<basis_type>>(std::numeric_limits<raw_other>::max()))
            {
                #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
                if (detail::is_constant_evaluated())
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint conversion overflow")); // LCOV_EXCL_LINE
                }
                else
                #endif
                {
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint conversion overflow");
                }
            }

            return static_cast<OtherBasis>(static_cast<raw_other>(raw));
        }
        else
        {
            return static_cast<OtherBasis>(static_cast<detail::underlying_type_t<OtherBasis>>(raw));
        }
    }

    template <auto Min2, auto Max2>
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator bounded_uint<Min2, Max2>() const
    {
        assume_domain();
        using target_basis = typename bounded_uint<Min2, Max2>::basis_type;
        using target_underlying = detail::underlying_type_t<target_basis>;
        using source_underlying = detail::underlying_type_t<basis_type>;

        // The range is tested in the wider of the two types, before any narrowing
        using wide_type = std::conditional_t<(sizeof(source_underlying) >= sizeof(target_underlying)), source_underlying, target_underlying>;
        constexpr auto min_raw {static_cast<wide_type>(static_cast<target_underlying>(detail::raw_value(Min2)))};
        constexpr auto max_raw {static_cast<wide_type>(static_cast<target_underlying>(detail::raw_value(Max2)))};
        const auto raw {static_cast<wide_type>(static_cast<source_underlying>(basis_))};

        if (detail::out_of_bounds(raw, min_raw, max_raw))
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (detail::is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint value out of range")); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint value out of range");
            }
        }

        return bounded_uint<Min2, Max2>{target_basis{static_cast<target_underlying>(raw)}};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator basis_type() const noexcept { assume_domain(); return basis_; }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator underlying_type() const noexcept { assume_domain(); return static_cast<underlying_type>(basis_); }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator<=>(bounded_uint lhs, bounded_uint rhs) noexcept
        -> std::strong_ordering = default;

    // Same-type arithmetic is a hidden friend so that implicit conversions
    // (e.g. from std::reference_wrapper) work. Bodies are defined out of class.
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator+(bounded_uint lhs, bounded_uint rhs) -> bounded_uint
    {
        return add_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator-(bounded_uint lhs, bounded_uint rhs) -> bounded_uint
    {
        return sub_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator*(bounded_uint lhs, bounded_uint rhs) -> bounded_uint
    {
        return mul_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator/(bounded_uint lhs, bounded_uint rhs) -> bounded_uint
    {
        return div_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator%(bounded_uint lhs, bounded_uint rhs) -> bounded_uint
    {
        return mod_op(lhs, rhs);
    }


    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator+=(bounded_uint<Min, Max> rhs) -> bounded_uint&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator-=(bounded_uint<Min, Max> rhs) -> bounded_uint&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator*=(bounded_uint<Min, Max> rhs) -> bounded_uint&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator/=(bounded_uint<Min, Max> rhs) -> bounded_uint&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++() -> bounded_uint&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++(int) -> bounded_uint;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--() -> bounded_uint&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--(int) -> bounded_uint;
};

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::add_op(const bounded_uint lhs, const bounded_uint rhs) -> bounded_uint
{
    using basis = typename bounded_uint<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    underlying res {};
    if (detail::impl::unsigned_no_intrin_add(lhs_raw, rhs_raw, res))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_uint addition overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_uint addition overflow");
        }
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint addition result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint addition result out of range");
        }
    }

    return bounded_uint<Min, Max>{basis{res}};
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::sub_op(const bounded_uint lhs, const bounded_uint rhs) -> bounded_uint
{
    using basis = typename bounded_uint<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    underlying res {};
    if (detail::impl::unsigned_no_intrin_sub(lhs_raw, rhs_raw, res))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("bounded_uint subtraction underflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, "bounded_uint subtraction underflow");
        }
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint subtraction result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint subtraction result out of range");
        }
    }

    return bounded_uint<Min, Max>{basis{res}};
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::mul_op(const bounded_uint lhs, const bounded_uint rhs) -> bounded_uint
{
    using basis = typename bounded_uint<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    underlying res {};
    if (detail::impl::no_intrin_mul(lhs_raw, rhs_raw, res))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_uint multiplication overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_uint multiplication overflow");
        }
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint multiplication result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint multiplication result out of range");
        }
    }

    return bounded_uint<Min, Max>{basis{res}};
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::div_op(const bounded_uint lhs, const bounded_uint rhs) -> bounded_uint
{
    using basis = typename bounded_uint<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    if (rhs_raw == 0U) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint division by zero")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint division by zero");
        }
    }

    underlying res {};
    if constexpr (std::is_same_v<underlying, std::uint8_t> || std::is_same_v<underlying, std::uint16_t>)
    {
        res = static_cast<underlying>(lhs_raw / rhs_raw);
    }
    else
    {
        res = lhs_raw / rhs_raw;
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint division result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint division result out of range");
        }
    }

    return bounded_uint<Min, Max>{basis{res}};
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::mod_op(const bounded_uint lhs, const bounded_uint rhs) -> bounded_uint
{
    using basis = typename bounded_uint<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    if (rhs_raw == 0U) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint modulo by zero")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint modulo by zero");
        }
    }

    underlying res {};
    if constexpr (std::is_same_v<underlying, std::uint8_t> || std::is_same_v<underlying, std::uint16_t>)
    {
        res = static_cast<underlying>(lhs_raw % rhs_raw);
    }
    else
    {
        res = lhs_raw % rhs_raw;
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint modulo result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint modulo result out of range");
        }
    }

    return bounded_uint<Min, Max>{basis{res}};
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator+=(bounded_uint<Min, Max> rhs) -> bounded_uint&
{
    *this = *this + rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator-=(bounded_uint<Min, Max> rhs) -> bounded_uint&
{
    *this = *this - rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator*=(bounded_uint<Min, Max> rhs) -> bounded_uint&
{
    *this = *this * rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator/=(bounded_uint<Min, Max> rhs) -> bounded_uint&
{
    *this = *this / rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator++() -> bounded_uint&
{
    using underlying = detail::underlying_type_t<basis_type>;
    constexpr auto max_raw {static_cast<underlying>(detail::raw_value(Max))};
    const auto raw {static_cast<underlying>(static_cast<basis_type>(*this))};

    underlying res {};
    if (detail::impl::unsigned_no_intrin_add(raw, static_cast<underlying>(1U), res))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_uint increment overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_uint increment overflow");
        }
    }

    if (res > max_raw)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint increment result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint increment result out of range");
        }
    }

    *this = bounded_uint{basis_type{res}};
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator++(int) -> bounded_uint
{
    auto tmp {*this};
    ++(*this);
    return tmp;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator--() -> bounded_uint&
{
    using underlying = detail::underlying_type_t<basis_type>;
    constexpr auto min_raw {static_cast<underlying>(detail::raw_value(Min))};
    const auto raw {static_cast<underlying>(static_cast<basis_type>(*this))};

    underlying res {};
    if (detail::impl::unsigned_no_intrin_sub(raw, static_cast<underlying>(1U), res))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("bounded_uint decrement underflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, "bounded_uint decrement underflow");
        }
    }

    if (detail::below_bound(res, min_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_uint decrement result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_uint decrement result out of range");
        }
    }

    *this = bounded_uint{basis_type{res}};
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_bound<decltype(Min)> &&
              detail::valid_bound<decltype(Max)> &&
              detail::raw_value(Max) > detail::raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_uint<Min, Max>::operator--(int) -> bounded_uint
{
    auto tmp {*this};
    --(*this);
    return tmp;
}

} // namespace boost::safe_numbers

// ============================================================
// bounded_int
// ============================================================

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_EXPORT template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
class bounded_int
{
public:

    using basis_type = std::conditional_t<
        (detail::signed_raw_value(Min) >= std::numeric_limits<std::int8_t>::min() &&
         detail::signed_raw_value(Max) <= std::numeric_limits<std::int8_t>::max()), i8,
        std::conditional_t<
            (detail::signed_raw_value(Min) >= std::numeric_limits<std::int16_t>::min() &&
             detail::signed_raw_value(Max) <= std::numeric_limits<std::int16_t>::max()), i16,
            std::conditional_t<
                (detail::signed_raw_value(Min) >= std::numeric_limits<std::int32_t>::min() &&
                 detail::signed_raw_value(Max) <= std::numeric_limits<std::int32_t>::max()), i32,
                std::conditional_t<
                    (detail::signed_raw_value(Min) >= std::numeric_limits<std::int64_t>::min() &&
                     detail::signed_raw_value(Max) <= std::numeric_limits<std::int64_t>::max()), i64, i128>>>>;

private:

    using underlying_type = detail::underlying_type_t<basis_type>;
    basis_type basis_ {};

    // Hands the declared domain to the optimizer whenever a value leaves the type, so
    // that a check on the receiving type which the domain makes impossible (the overflow
    // check of a wider addition or multiplication, for example) can be deleted. Runtime
    // only: constant evaluation already knows the value.
    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr void assume_domain() const noexcept
    {
        if constexpr (std::is_integral_v<underlying_type>)
        {
            if (!detail::is_constant_evaluated())
            {
                // The bounds are folded to constants first so the assumption is a pure
                // comparison; a bound equal to the type's own limit is left out
                constexpr auto lo {static_cast<underlying_type>(detail::signed_raw_value(Min))};
                constexpr auto hi {static_cast<underlying_type>(detail::signed_raw_value(Max))};
                constexpr bool has_lo {lo > std::numeric_limits<underlying_type>::min()};
                constexpr bool has_hi {hi < std::numeric_limits<underlying_type>::max()};
                const auto raw {static_cast<underlying_type>(basis_)};

                if constexpr (has_lo && has_hi)
                {
                    BOOST_SAFE_NUMBERS_ASSUME(raw >= lo && raw <= hi);
                }
                else if constexpr (has_lo)
                {
                    BOOST_SAFE_NUMBERS_ASSUME(raw >= lo);
                }
                else if constexpr (has_hi)
                {
                    BOOST_SAFE_NUMBERS_ASSUME(raw <= hi);
                }
            }
        }
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto add_op(bounded_int lhs, bounded_int rhs) -> bounded_int;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto sub_op(bounded_int lhs, bounded_int rhs) -> bounded_int;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto mul_op(bounded_int lhs, bounded_int rhs) -> bounded_int;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto div_op(bounded_int lhs, bounded_int rhs) -> bounded_int;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] static constexpr auto mod_op(bounded_int lhs, bounded_int rhs) -> bounded_int;

public:

    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(const basis_type val)
    {
        constexpr auto min_raw {static_cast<underlying_type>(detail::signed_raw_value(Min))};
        constexpr auto max_raw {static_cast<underlying_type>(detail::signed_raw_value(Max))};
        constexpr auto min_val {basis_type{min_raw}};
        constexpr auto max_val {basis_type{max_raw}};

        if (val < min_val || val > max_val)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (detail::is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int value out of range")); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int value out of range");
            }
        }

        basis_ = val;
    }

    // Only underlying_type itself, not what converts to it. Without a default template argument
    // nested braces can not convert to it either
    template <typename T>
        requires std::is_same_v<T, underlying_type>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(const T val) : bounded_int{basis_type{val}} {}

    // Any other integer type is compared with the bounds by value, before it is narrowed
    template <detail::fundamental_integer T>
        requires (!std::is_same_v<T, underlying_type>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(const T val)
    {
        constexpr auto min_raw {static_cast<underlying_type>(detail::signed_raw_value(Min))};
        constexpr auto max_raw {static_cast<underlying_type>(detail::signed_raw_value(Max))};

        if (detail::integer_less(val, min_raw) || detail::integer_less(max_raw, val))
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (detail::is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int value out of range")); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int value out of range");
            }
        }

        basis_ = basis_type{static_cast<underlying_type>(val)};
    }

    // An enumeration or class type converts once, then its value is checked as that integer type.
    // An enumeration is taken by value, so that a bit-field can be an argument
    template <typename T>
        requires (std::is_enum_v<T> && detail::indirect_integer<T>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(const T val)
        : bounded_int{detail::implicit_value<detail::implicit_arithmetic_t<T>>(val)} {}

    // A class that converts to this type, also explicitly, or implicitly to basis_type is left
    // to their constructors, which T&& would otherwise beat
    template <typename T>
        requires (!std::is_enum_v<std::remove_cvref_t<T>> && detail::indirect_integer<T&&> &&
                  !detail::converts_to_target<T&&, bounded_int> && !std::is_convertible_v<T&&, basis_type>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(T&& val)
        : bounded_int{detail::implicit_value<detail::implicit_arithmetic_t<T&&>>(std::forward<T>(val))} {}

    // Floating and character types would be narrowed or reinterpreted
    template <detail::non_integer_arithmetic T>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(T) = delete;

    template <typename T>
        requires std::is_same_v<T, bool>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_int(T) noexcept
    {
        static_assert(detail::dependent_false<T>, "Construction from bool is not allowed");
    }

    template <typename OtherBasis>
        requires (detail::is_signed_library_type_v<OtherBasis> || detail::is_fundamental_signed_integral_v<OtherBasis>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator OtherBasis() const
    {
        assume_domain();
        const auto raw {static_cast<detail::underlying_type_t<basis_type>>(basis_)};

        if constexpr (sizeof(OtherBasis) < sizeof(basis_type))
        {
            using raw_other = detail::underlying_type_t<OtherBasis>;
            if (raw > static_cast<detail::underlying_type_t<basis_type>>(std::numeric_limits<raw_other>::max()) ||
                raw < static_cast<detail::underlying_type_t<basis_type>>(std::numeric_limits<raw_other>::min()))
            {
                #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
                if (detail::is_constant_evaluated())
                {
                    BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int conversion overflow")); // LCOV_EXCL_LINE
                }
                else
                #endif
                {
                    BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int conversion overflow");
                }
            }

            return static_cast<OtherBasis>(static_cast<raw_other>(raw));
        }
        else
        {
            return static_cast<OtherBasis>(static_cast<detail::underlying_type_t<OtherBasis>>(raw));
        }
    }

    template <auto Min2, auto Max2>
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator bounded_int<Min2, Max2>() const
    {
        assume_domain();
        using target_basis = typename bounded_int<Min2, Max2>::basis_type;
        using target_underlying = detail::underlying_type_t<target_basis>;
        using source_underlying = detail::underlying_type_t<basis_type>;

        // The range is tested in the wider of the two types, before any narrowing
        using wide_type = std::conditional_t<(sizeof(source_underlying) >= sizeof(target_underlying)), source_underlying, target_underlying>;
        constexpr auto min_raw {static_cast<wide_type>(static_cast<target_underlying>(detail::signed_raw_value(Min2)))};
        constexpr auto max_raw {static_cast<wide_type>(static_cast<target_underlying>(detail::signed_raw_value(Max2)))};
        const auto raw {static_cast<wide_type>(static_cast<source_underlying>(basis_))};

        if (detail::out_of_bounds(raw, min_raw, max_raw))
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (detail::is_constant_evaluated())
            {
                BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int value out of range")); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int value out of range");
            }
        }

        return bounded_int<Min2, Max2>{target_basis{static_cast<target_underlying>(raw)}};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator basis_type() const noexcept { assume_domain(); return basis_; }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator underlying_type() const noexcept { assume_domain(); return static_cast<underlying_type>(basis_); }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator<=>(bounded_int lhs, bounded_int rhs) noexcept
        -> std::strong_ordering = default;

    // Same-type arithmetic is a hidden friend so that implicit conversions
    // (e.g. from std::reference_wrapper) work. Bodies are defined out of class.
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator+(bounded_int lhs, bounded_int rhs) -> bounded_int
    {
        return add_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator-(bounded_int lhs, bounded_int rhs) -> bounded_int
    {
        return sub_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator*(bounded_int lhs, bounded_int rhs) -> bounded_int
    {
        return mul_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator/(bounded_int lhs, bounded_int rhs) -> bounded_int
    {
        return div_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator%(bounded_int lhs, bounded_int rhs) -> bounded_int
    {
        return mod_op(lhs, rhs);
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto operator+() const noexcept -> bounded_int { return *this; }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto operator-() const -> bounded_int;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator+=(bounded_int<Min, Max> rhs) -> bounded_int&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator-=(bounded_int<Min, Max> rhs) -> bounded_int&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator*=(bounded_int<Min, Max> rhs) -> bounded_int&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator/=(bounded_int<Min, Max> rhs) -> bounded_int&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++() -> bounded_int&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator++(int) -> bounded_int;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--() -> bounded_int&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator--(int) -> bounded_int;
};

// ------------------------------
// Unary negation
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator-() const -> bounded_int
{
    using underlying = detail::underlying_type_t<basis_type>;
    const auto raw {static_cast<underlying>(basis_)};

    if (raw == std::numeric_limits<underlying>::min()) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int negation overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int negation overflow");
        }
    }

    const auto negated {static_cast<underlying>(-raw)};
    return bounded_int{basis_type{negated}};
}

// ------------------------------
// Addition
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::add_op(const bounded_int lhs, const bounded_int rhs) -> bounded_int
{
    using basis = typename bounded_int<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::signed_raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::signed_raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    underlying res {};
    const auto status {detail::impl::signed_no_intrin_add(lhs_raw, rhs_raw, res)};
    if (status == detail::impl::signed_overflow_status::overflow)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int addition overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int addition overflow");
        }
    }
    else if (status == detail::impl::signed_overflow_status::underflow)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("bounded_int addition underflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, "bounded_int addition underflow");
        }
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int addition result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int addition result out of range");
        }
    }

    return bounded_int<Min, Max>{basis{res}};
}

// ------------------------------
// Subtraction
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::sub_op(const bounded_int lhs, const bounded_int rhs) -> bounded_int
{
    using basis = typename bounded_int<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::signed_raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::signed_raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    underlying res {};
    const auto status {detail::impl::signed_no_intrin_sub(lhs_raw, rhs_raw, res)};
    if (status == detail::impl::signed_overflow_status::overflow)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int subtraction overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int subtraction overflow");
        }
    }
    else if (status == detail::impl::signed_overflow_status::underflow)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("bounded_int subtraction underflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, "bounded_int subtraction underflow");
        }
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int subtraction result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int subtraction result out of range");
        }
    }

    return bounded_int<Min, Max>{basis{res}};
}

// ------------------------------
// Multiplication
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::mul_op(const bounded_int lhs, const bounded_int rhs) -> bounded_int
{
    using basis = typename bounded_int<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::signed_raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::signed_raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    underlying res {};
    const auto status {detail::impl::signed_no_intrin_mul(lhs_raw, rhs_raw, res)};
    if (status == detail::impl::signed_overflow_status::overflow)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int multiplication overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int multiplication overflow");
        }
    }
    else if (status == detail::impl::signed_overflow_status::underflow)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("bounded_int multiplication underflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, "bounded_int multiplication underflow");
        }
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int multiplication result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int multiplication result out of range");
        }
    }

    return bounded_int<Min, Max>{basis{res}};
}

// ------------------------------
// Division
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::div_op(const bounded_int lhs, const bounded_int rhs) -> bounded_int
{
    using basis = typename bounded_int<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::signed_raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::signed_raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    if (rhs_raw == static_cast<underlying>(0)) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int division by zero")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int division by zero");
        }
    }

    if (lhs_raw == std::numeric_limits<underlying>::min() &&
        rhs_raw == static_cast<underlying>(-1)) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int division overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int division overflow");
        }
    }

    // Fast path: 0 / x = 0
    if (lhs_raw == static_cast<underlying>(0))
    {
        return bounded_int<Min, Max>{basis{static_cast<underlying>(0)}};
    }

    underlying res {};
    if constexpr (std::is_same_v<underlying, std::int8_t> || std::is_same_v<underlying, std::int16_t>)
    {
        res = static_cast<underlying>(lhs_raw / rhs_raw);
    }
    else
    {
        res = lhs_raw / rhs_raw;
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int division result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int division result out of range");
        }
    }

    return bounded_int<Min, Max>{basis{res}};
}

// ------------------------------
// Modulo
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::mod_op(const bounded_int lhs, const bounded_int rhs) -> bounded_int
{
    using basis = typename bounded_int<Min, Max>::basis_type;
    using underlying = detail::underlying_type_t<basis>;
    constexpr auto min_raw {static_cast<underlying>(detail::signed_raw_value(Min))};
    constexpr auto max_raw {static_cast<underlying>(detail::signed_raw_value(Max))};
    const auto lhs_raw {static_cast<underlying>(static_cast<basis>(lhs))};
    const auto rhs_raw {static_cast<underlying>(static_cast<basis>(rhs))};

    if (rhs_raw == static_cast<underlying>(0)) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int modulo by zero")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int modulo by zero");
        }
    }

    if (lhs_raw == std::numeric_limits<underlying>::min() &&
        rhs_raw == static_cast<underlying>(-1)) [[unlikely]]
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int modulo overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int modulo overflow");
        }
    }

    // Fast path: 0 % x = 0
    if (lhs_raw == static_cast<underlying>(0))
    {
        return bounded_int<Min, Max>{basis{static_cast<underlying>(0)}};
    }

    underlying res {};
    if constexpr (std::is_same_v<underlying, std::int8_t> || std::is_same_v<underlying, std::int16_t>)
    {
        res = static_cast<underlying>(lhs_raw % rhs_raw);
    }
    else
    {
        res = lhs_raw % rhs_raw;
    }

    if (detail::out_of_bounds(res, min_raw, max_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int modulo result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int modulo result out of range");
        }
    }

    return bounded_int<Min, Max>{basis{res}};
}

// ------------------------------
// Compound assignment
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator+=(bounded_int<Min, Max> rhs) -> bounded_int&
{
    *this = *this + rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator-=(bounded_int<Min, Max> rhs) -> bounded_int&
{
    *this = *this - rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator*=(bounded_int<Min, Max> rhs) -> bounded_int&
{
    *this = *this * rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator/=(bounded_int<Min, Max> rhs) -> bounded_int&
{
    *this = *this / rhs;
    return *this;
}

// ------------------------------
// Increment / Decrement
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator++() -> bounded_int&
{
    using underlying = detail::underlying_type_t<basis_type>;
    constexpr auto max_raw {static_cast<underlying>(detail::signed_raw_value(Max))};
    const auto raw {static_cast<underlying>(static_cast<basis_type>(*this))};

    underlying res {};
    const auto status {detail::impl::signed_no_intrin_add(raw, static_cast<underlying>(1), res)};
    if (status != detail::impl::signed_overflow_status::no_error)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::overflow_error("bounded_int increment overflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_int increment overflow");
        }
    }

    if (res > max_raw)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int increment result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int increment result out of range");
        }
    }

    *this = bounded_int{basis_type{res}};
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator++(int) -> bounded_int
{
    auto tmp {*this};
    ++(*this);
    return tmp;
}

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator--() -> bounded_int&
{
    using underlying = detail::underlying_type_t<basis_type>;
    constexpr auto min_raw {static_cast<underlying>(detail::signed_raw_value(Min))};
    const auto raw {static_cast<underlying>(static_cast<basis_type>(*this))};

    underlying res {};
    const auto status {detail::impl::signed_no_intrin_sub(raw, static_cast<underlying>(1), res)};
    if (status != detail::impl::signed_overflow_status::no_error)
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::underflow_error("bounded_int decrement underflow")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::underflow_error, "bounded_int decrement underflow");
        }
    }

    if (detail::below_bound(res, min_raw))
    {
        #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
        if (detail::is_constant_evaluated())
        {
            BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(throw std::domain_error("bounded_int decrement result out of range")); // LCOV_EXCL_LINE
        }
        else
        #endif
        {
            BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_int decrement result out of range");
        }
    }

    *this = bounded_int{basis_type{res}};
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_signed_bound<decltype(Min)> &&
              detail::valid_signed_bound<decltype(Max)> &&
              detail::signed_raw_value(Max) > detail::signed_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_int<Min, Max>::operator--(int) -> bounded_int
{
    auto tmp {*this};
    --(*this);
    return tmp;
}

} // namespace boost::safe_numbers

// Mixed-bounds blocking for bounded_int

// The static_assert is the error. The result type of a comparison is declared and its value
// is usable where the call is, so that no second error follows
#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP_RETURNING(OP_NAME, OP_SYMBOL, RESULT, ...)                                      \
template <auto LHSMin, auto LHSMax, auto RHSMin, auto RHSMax>                                                                          \
    requires (LHSMin != RHSMin || LHSMax != RHSMax)                                                                                     \
constexpr RESULT OP_SYMBOL(const boost::safe_numbers::bounded_int<LHSMin, LHSMax>,                                                     \
                           const boost::safe_numbers::bounded_int<RHSMin, RHSMax>)                                                      \
{                                                                                                                                       \
    static_assert(boost::safe_numbers::detail::dependent_false<                                                                         \
                      boost::safe_numbers::bounded_int<LHSMin, LHSMax>,                                                                 \
                      boost::safe_numbers::bounded_int<RHSMin, RHSMax>>,                                                                \
                  "Can not perform " OP_NAME " between bounded_int types with different bounds. "                                        \
                  "Both operands must have the same Min and Max.");                                                                      \
                                                                                                                                        \
    return __VA_ARGS__;                                                                                                                \
}

#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP(OP_NAME, OP_SYMBOL)                                                             \
    BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP_RETURNING(OP_NAME, OP_SYMBOL, auto,                                                 \
        boost::safe_numbers::bounded_int<LHSMin, LHSMax>(typename boost::safe_numbers::bounded_int<LHSMin, LHSMax>::basis_type{boost::safe_numbers::detail::underlying_type_t<boost::safe_numbers::bounded_int<LHSMin, LHSMax>>{0}}))

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP_RETURNING("comparison", operator<=>, std::strong_ordering, std::strong_ordering::equal)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP_RETURNING("equality", operator==, bool, false)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP("addition", operator+)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP("subtraction", operator-)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP("multiplication", operator*)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP("division", operator/)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP("modulo", operator%)

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP
#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_INT_OP_RETURNING

// Bitwise operations blocking for bounded_int

#define BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP(OP_NAME, OP_SYMBOL)                                                   \
template <auto Min, auto Max>                                                                                                  \
constexpr auto OP_SYMBOL(const boost::safe_numbers::bounded_int<Min, Max>,                                                     \
                         const boost::safe_numbers::bounded_int<Min, Max>)                                                     \
{                                                                                                                              \
    static_assert(boost::safe_numbers::detail::dependent_false<boost::safe_numbers::bounded_int<Min, Max>>,                    \
                  "Can not perform " OP_NAME " between bounded_int types as the results would be non-sensical");               \
                                                                                                                               \
    return boost::safe_numbers::bounded_int<Min, Max>(                                                                         \
        typename boost::safe_numbers::bounded_int<Min, Max>::basis_type{boost::safe_numbers::detail::underlying_type_t<boost::safe_numbers::bounded_int<Min, Max>>{0}}); \
}

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP("and", operator&)
BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP("or", operator|)
BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP("xor", operator^)
BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP("right shift", operator>>)
BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP("left shift", operator<<)

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DEFINE_BOUNDED_INT_BITWISE_OP

// The static_assert is the error. The result type of a comparison is declared and its value
// is usable where the call is, so that no second error follows
#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP_RETURNING(OP_NAME, OP_SYMBOL, RESULT, ...)                                     \
template <auto LHSMin, auto LHSMax, auto RHSMin, auto RHSMax>                                                                          \
    requires (LHSMin != RHSMin || LHSMax != RHSMax)                                                                                     \
constexpr RESULT OP_SYMBOL(const boost::safe_numbers::bounded_uint<LHSMin, LHSMax>,                                                    \
                           const boost::safe_numbers::bounded_uint<RHSMin, RHSMax>)                                                     \
{                                                                                                                                       \
    static_assert(boost::safe_numbers::detail::dependent_false<                                                                         \
                      boost::safe_numbers::bounded_uint<LHSMin, LHSMax>,                                                                \
                      boost::safe_numbers::bounded_uint<RHSMin, RHSMax>>,                                                               \
                  "Can not perform " OP_NAME " between bounded_uint types with different bounds. "                                       \
                  "Both operands must have the same Min and Max.");                                                                      \
                                                                                                                                        \
    return __VA_ARGS__;                                                                                                                \
}

#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP(OP_NAME, OP_SYMBOL)                                                            \
    BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP_RETURNING(OP_NAME, OP_SYMBOL, auto,                                                \
        boost::safe_numbers::bounded_uint<LHSMin, LHSMax>(typename boost::safe_numbers::bounded_uint<LHSMin, LHSMax>::basis_type{boost::safe_numbers::detail::underlying_type_t<boost::safe_numbers::bounded_uint<LHSMin, LHSMax>>{0}}))

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP_RETURNING("comparison", operator<=>, std::strong_ordering, std::strong_ordering::equal)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP_RETURNING("equality", operator==, bool, false)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("addition", operator+)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("subtraction", operator-)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("multiplication", operator*)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("division", operator/)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("modulo", operator%)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("and", operator&)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("or", operator|)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("xor", operator^)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("right shift", operator>>)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP("left shift", operator<<)

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP
#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_UINT_OP_RETURNING

#define BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP(OP_NAME, OP_SYMBOL)                                                    \
template <auto Min, auto Max>                                                                                       \
constexpr auto OP_SYMBOL(const boost::safe_numbers::bounded_uint<Min, Max>,                                         \
                         const boost::safe_numbers::bounded_uint<Min, Max>)                                         \
{                                                                                                                   \
    static_assert(boost::safe_numbers::detail::dependent_false<boost::safe_numbers::bounded_uint<Min, Max>>,        \
                  "Can not perform " OP_NAME "between bounded_uint types as the results would be non-sensical");    \
                                                                                                                    \
    return boost::safe_numbers::bounded_uint<Min, Max>(                                                             \
        typename boost::safe_numbers::bounded_uint<Min, Max>::basis_type{boost::safe_numbers::detail::underlying_type_t<boost::safe_numbers::bounded_uint<Min, Max>>{0}}); \
}                                                                                                                   \

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP("and", operator&)
BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP("or", operator|)
BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP("xor", operator^)
BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP("right shift", operator>>)
BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP("left shift", operator<<)

}

#undef BOOST_SAFE_NUMBERS_DEFINE_BITWISE_OP

#endif // BOOST_SAFE_NUMBERS_BOUNDED_INTEGERS_HPP
