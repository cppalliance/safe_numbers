// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_CMATH_HPP
#define BOOST_SAFE_NUMBERS_CMATH_HPP

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#if (defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))
#include <cuda/std/cmath>
#else
#include <cmath>
#endif

#include <cstdint>
#include <limits>
#include <type_traits>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

// Namespace that actually provides the <cmath> functions. The wrappers delegate
// to it with an explicit qualification so there is no ADL or self-recursion.
#if (defined(BOOST_SAFE_NUMBERS_ENABLE_CUDA) && defined(__CUDACC__))
#  define BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS cuda::std
#else
#  define BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS std
#endif

namespace boost::safe_numbers {

#define BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(fn)                                                       \
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>                                                     \
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto fn(const T x) -> T                           \
{                                                                                                       \
    using underlying_type = detail::underlying_type_t<T>;                                               \
    return T{detail::impl::check_cmath_result<underlying_type>(                                          \
        BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::fn(static_cast<underlying_type>(x)), #fn)};                  \
}

#define BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(fn)                                                      \
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>                                                     \
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto fn(const T x, const T y) -> T                \
{                                                                                                       \
    using underlying_type = detail::underlying_type_t<T>;                                               \
    return T{detail::impl::check_cmath_result<underlying_type>(                                          \
        BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::fn(static_cast<underlying_type>(x),                          \
                                               static_cast<underlying_type>(y)), #fn)};                  \
}

// Trigonometric
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(sin)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(cos)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(tan)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(asin)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(acos)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(atan)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(atan2)

// Hyperbolic
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(sinh)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(cosh)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(tanh)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(asinh)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(acosh)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(atanh)

// Exponential and logarithmic
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(exp)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(exp2)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(expm1)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(log)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(log2)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(log10)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(log1p)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(logb)

// Power and root
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(sqrt)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(cbrt)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(pow)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(hypot)

// Error and gamma
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(erf)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(erfc)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(tgamma)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(lgamma)

// Nearest integer (floating-point result)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(floor)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(ceil)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(trunc)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(round)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(nearbyint)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(rint)

// Absolute value
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(abs)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY(fabs)

// Remainder, difference, min/max, sign manipulation
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(fmod)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(remainder)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(fdim)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(fmin)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(fmax)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(copysign)
BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY(nextafter)

// Fused multiply-add
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto fma(const T x, const T y, const T z) -> T
{
    using underlying_type = detail::underlying_type_t<T>;
    return T{detail::impl::check_cmath_result<underlying_type>(
        BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::fma(static_cast<underlying_type>(x),
                                                static_cast<underlying_type>(y),
                                                static_cast<underlying_type>(z)), "fma")};
}

// Scaling by a power of two (integer exponent input, floating-point result)
BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto ldexp(const T x, const int exp) -> T
{
    using underlying_type = detail::underlying_type_t<T>;
    return T{detail::impl::check_cmath_result<underlying_type>(
        BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::ldexp(static_cast<underlying_type>(x), exp), "ldexp")};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto scalbn(const T x, const int exp) -> T
{
    using underlying_type = detail::underlying_type_t<T>;
    return T{detail::impl::check_cmath_result<underlying_type>(
        BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::scalbn(static_cast<underlying_type>(x), exp), "scalbn")};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto scalbln(const T x, const long exp) -> T
{
    using underlying_type = detail::underlying_type_t<T>;
    return T{detail::impl::check_cmath_result<underlying_type>(
        BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::scalbln(static_cast<underlying_type>(x), exp), "scalbln")};
}

// ------------------------------
// Classification predicates
// ------------------------------
// These inspect a value and never throw, so they are the escape hatch for code
// that needs to reason about infinities and NANs. They are genuinely constexpr
// because they delegate to the library's own constexpr classification helpers.

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isnan(const T x) noexcept -> bool
{
    return detail::impl::constexpr_isnan(static_cast<detail::underlying_type_t<T>>(x));
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isinf(const T x) noexcept -> bool
{
    return detail::impl::constexpr_isinf(static_cast<detail::underlying_type_t<T>>(x));
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isfinite(const T x) noexcept -> bool
{
    const auto v {static_cast<detail::underlying_type_t<T>>(x)};
    return !detail::impl::constexpr_isinf(v) && !detail::impl::constexpr_isnan(v);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isnormal(const T x) noexcept -> bool
{
    return detail::impl::constexpr_isnormal(static_cast<detail::underlying_type_t<T>>(x));
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto signbit(const T x) noexcept -> bool
{
    return detail::impl::constexpr_signbit(static_cast<detail::underlying_type_t<T>>(x));
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto fpclassify(const T x) noexcept -> int
{
    return detail::impl::constexpr_fpclassify(static_cast<detail::underlying_type_t<T>>(x));
}

// Non-signaling comparison predicates: ordered comparisons that return false
// (rather than raising) when an operand is NAN.

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isunordered(const T x, const T y) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<T>;
    return detail::impl::constexpr_isnan(static_cast<underlying_type>(x)) ||
           detail::impl::constexpr_isnan(static_cast<underlying_type>(y));
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isgreater(const T x, const T y) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<T>;
    return !isunordered(x, y) && static_cast<underlying_type>(x) > static_cast<underlying_type>(y);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isgreaterequal(const T x, const T y) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<T>;
    return !isunordered(x, y) && static_cast<underlying_type>(x) >= static_cast<underlying_type>(y);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto isless(const T x, const T y) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<T>;
    return !isunordered(x, y) && static_cast<underlying_type>(x) < static_cast<underlying_type>(y);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto islessequal(const T x, const T y) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<T>;
    return !isunordered(x, y) && static_cast<underlying_type>(x) <= static_cast<underlying_type>(y);
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto islessgreater(const T x, const T y) noexcept -> bool
{
    using underlying_type = detail::underlying_type_t<T>;
    const auto a {static_cast<underlying_type>(x)};
    const auto b {static_cast<underlying_type>(y)};
    return !isunordered(x, y) && (a < b || a > b);
}

// ------------------------------
// Integer-returning functions
// ------------------------------
// These return the safe integer type that matches the width of the std return
// type. A non-finite input, or a finite one whose rounded value does not fit i64,
// has an unspecified std result (and raises FE_INVALID), so it is reported as a
// domain error instead. Not constexpr: the underlying std functions are not
// constexpr in C++20/23.
//
// lround and lrint delegate to llround and llrint: the result type is i64 and
// long is 32 bits on Windows and 32-bit targets.

namespace detail::impl {

// True when the rounded value of the finite v lies in [INT64_MIN, INT64_MAX], in any rounding
// mode. Below 2^63 every float or double is an integer (ulp >= 1), so rounding leaves the values
// next to the limit unchanged and the test is the exact interval [-2^63, 2^63).
template <typename F>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] constexpr auto fits_i64(const F v) noexcept -> bool
{
    static_assert(std::is_same_v<F, float> || std::is_same_v<F, double>, "ulp at 2^63 must be at least 1");

    constexpr F limit {static_cast<F>(0x1p63)};
    return v >= -limit && v < limit;
}

// llround of a finite v that fits_i64. From 2^(digits - 1) on every value is an integer already, so
// it only converts: newlib (Cygwin) loses bits 32 to 41 of llround(double) above 2^52.
template <typename F>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto llround_in_range(const F v) noexcept -> std::int64_t
{
    constexpr F integral_from {static_cast<F>(std::uint64_t{1} << (std::numeric_limits<F>::digits - 1))};

    if (v >= integral_from || v <= -integral_from)
    {
        return static_cast<std::int64_t>(v);
    }

    return static_cast<std::int64_t>(BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::llround(v));
}

// ilogb of a subnormal v, taken from its bits as a multiple of denorm_min(), which is a normal value.
// With DAZ set ilogb(v) itself may see a zero (Intel's math library does).
template <typename F>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto ilogb_subnormal(const F v) noexcept -> std::int32_t
{
    constexpr auto denorm_exponent {std::numeric_limits<F>::min_exponent - std::numeric_limits<F>::digits};
    const auto multiple {static_cast<F>(magnitude_bits(v))};

    return static_cast<std::int32_t>(BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::ilogb(multiple) + denorm_exponent);
}

} // namespace detail::impl

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto lround(const T x) -> i64
{
    using underlying_type = detail::underlying_type_t<T>;
    const auto v {static_cast<underlying_type>(x)};
    if (detail::impl::constexpr_isnan(v) || detail::impl::constexpr_isinf(v) || !detail::impl::fits_i64(v))
    {
        detail::impl::throw_cmath_domain<underlying_type>("lround");
    }
    return i64{detail::impl::llround_in_range(v)};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto llround(const T x) -> i64
{
    using underlying_type = detail::underlying_type_t<T>;
    const auto v {static_cast<underlying_type>(x)};
    if (detail::impl::constexpr_isnan(v) || detail::impl::constexpr_isinf(v) || !detail::impl::fits_i64(v))
    {
        detail::impl::throw_cmath_domain<underlying_type>("llround");
    }
    return i64{detail::impl::llround_in_range(v)};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto lrint(const T x) -> i64
{
    using underlying_type = detail::underlying_type_t<T>;
    const auto v {static_cast<underlying_type>(x)};
    if (detail::impl::constexpr_isnan(v) || detail::impl::constexpr_isinf(v) || !detail::impl::fits_i64(v))
    {
        detail::impl::throw_cmath_domain<underlying_type>("lrint");
    }
    return i64{static_cast<std::int64_t>(BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::llrint(v))};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto llrint(const T x) -> i64
{
    using underlying_type = detail::underlying_type_t<T>;
    const auto v {static_cast<underlying_type>(x)};
    if (detail::impl::constexpr_isnan(v) || detail::impl::constexpr_isinf(v) || !detail::impl::fits_i64(v))
    {
        detail::impl::throw_cmath_domain<underlying_type>("llrint");
    }
    return i64{static_cast<std::int64_t>(BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::llrint(v))};
}

BOOST_SAFE_NUMBERS_EXPORT template <detail::non_bounded_float_library_type T>
BOOST_SAFE_NUMBERS_HOST_DEVICE [[nodiscard]] auto ilogb(const T x) -> i32
{
    using underlying_type = detail::underlying_type_t<T>;
    const auto v {static_cast<underlying_type>(x)};
    const auto cls {detail::impl::constexpr_fpclassify(v)};
    if (cls == FP_NAN || cls == FP_INFINITE || cls == FP_ZERO)
    {
        detail::impl::throw_cmath_domain<underlying_type>("ilogb");
    }

    if (cls == FP_SUBNORMAL)
    {
        return i32{detail::impl::ilogb_subnormal(v)};
    }

    return i32{static_cast<std::int32_t>(BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS::ilogb(v))};
}

#undef BOOST_SAFE_NUMBERS_DETAIL_FLOAT_UNARY
#undef BOOST_SAFE_NUMBERS_DETAIL_FLOAT_BINARY

} // namespace boost::safe_numbers

#undef BOOST_SAFE_NUMBERS_DETAIL_CMATH_NS

#endif // BOOST_SAFE_NUMBERS_CMATH_HPP
