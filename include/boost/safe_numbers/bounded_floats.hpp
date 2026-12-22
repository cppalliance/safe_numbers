// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_BOUNDED_FLOATS_HPP
#define BOOST_SAFE_NUMBERS_BOUNDED_FLOATS_HPP

#include <boost/safe_numbers/detail/config.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/detail/throw_exception.hpp>
#include <boost/safe_numbers/detail/float_basis.hpp>
#include <boost/safe_numbers/floats.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <boost/throw_exception.hpp>
#include <bit>
#include <concepts>
#include <compare>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

// bounded_float requires C++20 floating-point non-type template parameters (P1907R1).
// On compilers without that support (notably Clang 13-15) this header expands to
// nothing, and any reference to bounded_float will fail with a "no such type" error.
// Users can test for availability with BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT.
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

namespace boost::safe_numbers {

namespace detail {

// Narrowing may overflow to inf by design; the result is checked afterwards
#ifdef _MSC_VER
#  pragma warning(push)
#  pragma warning(disable:4756)
#endif

// Converts a float or double to To. A finite value that narrows to infinity throws std::overflow_error.
// The rounded result is classified by its bit pattern, so every rounding mode is honored and
// excess precision (x87) can not hide the overflow: the bits are read from the stored value.
template <typename To, typename From>
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto checked_float_narrow(const From raw) -> To
{
    if constexpr (sizeof(To) < sizeof(From))
    {
        using bit_type = std::conditional_t<std::is_same_v<To, float>, std::uint32_t, std::uint64_t>;
        constexpr bit_type sign_mask {bit_type{1} << (std::numeric_limits<bit_type>::digits - 1)};
        constexpr auto inf_bits {std::bit_cast<bit_type>(std::numeric_limits<To>::infinity())};

        const auto result {static_cast<To>(raw)};
        const auto bits {static_cast<bit_type>(std::bit_cast<bit_type>(result) & ~sign_mask)};

        if (bits == inf_bits && !impl::constexpr_isinf(raw))
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (std::is_constant_evaluated())
            {
                throw std::overflow_error("bounded_float narrowing conversion overflow"); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::overflow_error, "bounded_float narrowing conversion overflow");
            }
        }

        return result;
    }
    else
    {
        return static_cast<To>(raw);
    }
}

#ifdef _MSC_VER
#  pragma warning(pop)
#endif

namespace impl {

// True when Class offers From, explicit functions included, and From may hold a value that
// Float can not
template <typename Class, typename Float, typename From>
consteval auto is_wider_than_float() noexcept -> bool
{
    if constexpr (std::is_floating_point_v<From>)
    {
        return !std::is_same_v<From, Float> && sizeof(From) >= sizeof(Float) && offers_conversion_v<Class, From>;
    }
    else if constexpr (fundamental_integer<From>)
    {
        constexpr auto value_bits {static_cast<int>(sizeof(From) * 8U) - (fundamental_signed_integral<From> ? 1 : 0)};
        return value_bits > std::numeric_limits<Float>::digits && offers_conversion_v<Class, From>;
    }
    else
    {
        return false;
    }
}

template <typename Class, typename Float, typename... Types>
consteval auto has_wider_than_float(arithmetic_probe_set<Types...>) noexcept -> bool
{
    return (is_wider_than_float<Class, Float, Types>() || ...);
}

} // namespace impl

} // namespace detail

template <auto Min, auto Max>
    requires (detail::valid_float_bound<decltype(Min)> &&
              detail::valid_float_bound<decltype(Max)> &&
              std::is_same_v<decltype(Min), decltype(Max)> &&
              detail::float_raw_value(Min) == detail::float_raw_value(Min) &&
              detail::float_raw_value(Max) == detail::float_raw_value(Max) &&
              detail::float_raw_value(Max) > detail::float_raw_value(Min))
class bounded_float
{
public:

    // basis_type follows the bound's underlying type rather than fitting smallest type like for integers
    // This preserves the precision that the user may want
    using basis_type = std::conditional_t<
        std::is_same_v<detail::underlying_type_t<decltype(Min)>, float>,
        f32, f64>;

private:

    using underlying_type = detail::underlying_type_t<basis_type>;
    basis_type basis_ {};

    // Performs the implicit conversion of a class type once
    BOOST_SAFE_NUMBERS_HOST_DEVICE static constexpr auto implicit_underlying(const underlying_type val) noexcept -> underlying_type
    {
        return val;
    }

public:

    // Also takes a class that converts to basis_type itself, such as std::reference_wrapper<f32>.
    // Nothing else converts to basis_type implicitly, so no value can change on the way
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_float(const basis_type val)
    {
        const auto raw {static_cast<underlying_type>(val)};

        // NaN comparisons are unordered: a naked range check would silently accept NaN.
        if (detail::impl::constexpr_isnan(raw))
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (std::is_constant_evaluated())
            {
                throw std::domain_error("bounded_float NaN value"); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_float NaN value");
            }
        }

        constexpr auto min_raw {static_cast<underlying_type>(detail::float_raw_value(Min))};
        constexpr auto max_raw {static_cast<underlying_type>(detail::float_raw_value(Max))};

        if (raw < min_raw || raw > max_raw)
        {
            #if !defined(BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT)
            if (std::is_constant_evaluated())
            {
                throw std::domain_error("bounded_float value out of range"); // LCOV_EXCL_LINE
            }
            else
            #endif
            {
                BOOST_SAFE_NUMBERS_THROW_EXCEPTION(std::domain_error, "bounded_float value out of range");
            }
        }

        basis_ = val;
    }

    // Only underlying_type itself. Without a default template argument nested braces can not
    // convert to it either
    template <typename T>
        requires std::is_same_v<T, underlying_type>
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_float(const T val) : bounded_float{basis_type{val}} {}

    // A class or union is accepted only when its implicit conversion picks exactly underlying_type
    // and it offers no wider one: overload resolution can prefer the narrower function
    template <typename T>
        requires ((std::is_class_v<std::remove_cvref_t<T>> || std::is_union_v<std::remove_cvref_t<T>>) &&
                  !detail::is_library_type_v<std::remove_cvref_t<T>> &&
                  std::is_same_v<detail::implicit_arithmetic_t<T&&>, underlying_type> &&
                  !detail::impl::has_wider_than_float<std::remove_cvref_t<T>, underlying_type>(detail::impl::arithmetic_probes{}))
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_float(T&& val)
        : bounded_float{implicit_underlying(std::forward<T>(val))} {}

    // Every integer, other arithmetic or enumeration type would convert to underlying_type, so reject it
    template <typename T>
        requires (detail::fundamental_integer<T> ||
                  (!std::is_same_v<T, underlying_type> && !std::is_class_v<T> && !std::is_union_v<T> &&
                   std::is_convertible_v<T, underlying_type>))
    BOOST_SAFE_NUMBERS_HOST_DEVICE explicit constexpr bounded_float(T) = delete;

    // A finite value that narrows to infinity throws std::overflow_error, as for builtin targets
    template <typename OtherBasis>
        requires (detail::is_compatible_float_type<OtherBasis>)
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator OtherBasis() const
    {
        return detail::checked_float_narrow<OtherBasis>(static_cast<underlying_type>(basis_));
    }

    template <auto Min2, auto Max2>
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] explicit constexpr operator bounded_float<Min2, Max2>() const
    {
        using target_basis = typename bounded_float<Min2, Max2>::basis_type;
        using target_underlying = detail::underlying_type_t<target_basis>;
        const auto narrowed {detail::checked_float_narrow<target_underlying>(static_cast<underlying_type>(basis_))};
        return bounded_float<Min2, Max2>{target_basis{narrowed}};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto to_basis() const noexcept -> basis_type { return basis_; }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator==(bounded_float lhs, bounded_float rhs) noexcept -> bool = default;

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator<=>(bounded_float lhs, bounded_float rhs) noexcept
        -> std::partial_ordering = default;

    // Same-type arithmetic is a hidden friend so that implicit conversions
    // (e.g. from std::reference_wrapper) work. Each operator delegates to the
    // float_basis arithmetic, then the constructor re-validates against [Min, Max].
    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator+(bounded_float lhs, bounded_float rhs) -> bounded_float
    {
        return bounded_float{lhs.basis_ + rhs.basis_};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator-(bounded_float lhs, bounded_float rhs) -> bounded_float
    {
        return bounded_float{lhs.basis_ - rhs.basis_};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator*(bounded_float lhs, bounded_float rhs) -> bounded_float
    {
        return bounded_float{lhs.basis_ * rhs.basis_};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] friend constexpr auto operator/(bounded_float lhs, bounded_float rhs) -> bounded_float
    {
        return bounded_float{lhs.basis_ / rhs.basis_};
    }

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator+=(bounded_float<Min, Max> rhs) -> bounded_float&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator-=(bounded_float<Min, Max> rhs) -> bounded_float&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator*=(bounded_float<Min, Max> rhs) -> bounded_float&;

    BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto operator/=(bounded_float<Min, Max> rhs) -> bounded_float&;
};

// ------------------------------
// Compound assignment
// ------------------------------

template <auto Min, auto Max>
    requires (detail::valid_float_bound<decltype(Min)> &&
              detail::valid_float_bound<decltype(Max)> &&
              std::is_same_v<decltype(Min), decltype(Max)> &&
              detail::float_raw_value(Min) == detail::float_raw_value(Min) &&
              detail::float_raw_value(Max) == detail::float_raw_value(Max) &&
              detail::float_raw_value(Max) > detail::float_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_float<Min, Max>::operator+=(bounded_float<Min, Max> rhs) -> bounded_float&
{
    *this = *this + rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_float_bound<decltype(Min)> &&
              detail::valid_float_bound<decltype(Max)> &&
              std::is_same_v<decltype(Min), decltype(Max)> &&
              detail::float_raw_value(Min) == detail::float_raw_value(Min) &&
              detail::float_raw_value(Max) == detail::float_raw_value(Max) &&
              detail::float_raw_value(Max) > detail::float_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_float<Min, Max>::operator-=(bounded_float<Min, Max> rhs) -> bounded_float&
{
    *this = *this - rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_float_bound<decltype(Min)> &&
              detail::valid_float_bound<decltype(Max)> &&
              std::is_same_v<decltype(Min), decltype(Max)> &&
              detail::float_raw_value(Min) == detail::float_raw_value(Min) &&
              detail::float_raw_value(Max) == detail::float_raw_value(Max) &&
              detail::float_raw_value(Max) > detail::float_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_float<Min, Max>::operator*=(bounded_float<Min, Max> rhs) -> bounded_float&
{
    *this = *this * rhs;
    return *this;
}

template <auto Min, auto Max>
    requires (detail::valid_float_bound<decltype(Min)> &&
              detail::valid_float_bound<decltype(Max)> &&
              std::is_same_v<decltype(Min), decltype(Max)> &&
              detail::float_raw_value(Min) == detail::float_raw_value(Min) &&
              detail::float_raw_value(Max) == detail::float_raw_value(Max) &&
              detail::float_raw_value(Max) > detail::float_raw_value(Min))
BOOST_SAFE_NUMBERS_HOST_DEVICE constexpr auto bounded_float<Min, Max>::operator/=(bounded_float<Min, Max> rhs) -> bounded_float&
{
    *this = *this / rhs;
    return *this;
}

} // namespace boost::safe_numbers

// Mixed-bounds blocking for bounded_float

// The static_assert is the error. The result type of a comparison is declared and its value
// is usable where the call is, so that no second error follows
#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP_RETURNING(OP_NAME, OP_SYMBOL, RESULT, ...)                                      \
template <auto LHSMin, auto LHSMax, auto RHSMin, auto RHSMax>                                                                            \
    requires (LHSMin != RHSMin || LHSMax != RHSMax)                                                                                      \
constexpr RESULT OP_SYMBOL(const boost::safe_numbers::bounded_float<LHSMin, LHSMax>,                                                     \
                           const boost::safe_numbers::bounded_float<RHSMin, RHSMax>)                                                     \
{                                                                                                                                         \
    static_assert(boost::safe_numbers::detail::dependent_false<                                                                          \
                      boost::safe_numbers::bounded_float<LHSMin, LHSMax>,                                                                \
                      boost::safe_numbers::bounded_float<RHSMin, RHSMax>>,                                                               \
                  "Can not perform " OP_NAME " between bounded_float types with different bounds. "                                      \
                  "Both operands must have the same Min and Max.");                                                                      \
                                                                                                                                          \
    return __VA_ARGS__;                                                                                                                  \
}

#define BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP(OP_NAME, OP_SYMBOL)                                                             \
    BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP_RETURNING(OP_NAME, OP_SYMBOL, auto,                                                 \
        boost::safe_numbers::bounded_float<LHSMin, LHSMax>(typename boost::safe_numbers::bounded_float<LHSMin, LHSMax>::basis_type{boost::safe_numbers::detail::underlying_type_t<boost::safe_numbers::bounded_float<LHSMin, LHSMax>>{0}}))

namespace boost::safe_numbers {

BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP_RETURNING("comparison", operator<=>, std::partial_ordering, std::partial_ordering::equivalent)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP_RETURNING("equality", operator==, bool, false)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP("addition", operator+)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP("subtraction", operator-)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP("multiplication", operator*)
BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP("division", operator/)

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP
#undef BOOST_SAFE_NUMBERS_DEFINE_MIXED_BOUNDED_FLOAT_OP_RETURNING

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

#endif // BOOST_SAFE_NUMBERS_BOUNDED_FLOATS_HPP
