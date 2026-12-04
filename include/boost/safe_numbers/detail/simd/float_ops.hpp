// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_FLOAT_OPS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_FLOAT_OPS_HPP

#include <boost/safe_numbers/detail/simd/vec.hpp>
#include <boost/safe_numbers/detail/simd/unsigned_ops.hpp>
#include <boost/safe_numbers/detail/float_basis.hpp>

// IEEE 754 lane arithmetic overflows to infinity by design, and the kernels test for it
#ifdef _MSC_VER
#  pragma warning(push)
#  pragma warning(disable:4756)
#endif

namespace boost::safe_numbers::detail::simd_impl {

// ------------------------------
// Lane kernels
// ------------------------------

// Floating point lane arithmetic is never undefined behavior: it rounds, overflows to
// infinity, and produces NaN as IEEE 754 specifies. The checked scalar operators report an
// error exactly when the result is not finite (their classifiers only choose which one),
// so the error lanes are those outside [lowest, max]. Both comparisons are false for NaN.

enum class float_op_kind
{
    add,
    sub,
    mul,
    div
};

template <float_op_kind Op, typename B, int N>
constexpr auto float_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept -> storage_t<B, N>
{
    if constexpr (Op == float_op_kind::add)
    {
        return lhs + rhs;
    }
    else if constexpr (Op == float_op_kind::sub)
    {
        return lhs - rhs;
    }
    else if constexpr (Op == float_op_kind::mul)
    {
        return lhs * rhs;
    }
    else
    {
        return lhs / rhs;
    }
}

template <typename B, int N>
constexpr auto finite_lanes(const storage_t<B, N>& res) noexcept -> mask_t<B, N>
{
    using storage_type = storage_t<B, N>;

    return (res <= storage_type{std::numeric_limits<B>::max()}) && (res >= storage_type{std::numeric_limits<B>::lowest()});
}

// The element's own scalar operator, which classifies and reports a failing lane
template <float_op_kind Op, typename T>
constexpr auto float_scalar_op(const T lhs, const T rhs) -> T
{
    if constexpr (Op == float_op_kind::add)
    {
        return lhs + rhs;
    }
    else if constexpr (Op == float_op_kind::sub)
    {
        return lhs - rhs;
    }
    else if constexpr (Op == float_op_kind::mul)
    {
        return lhs * rhs;
    }
    else
    {
        return lhs / rhs;
    }
}

// Saturate is raw IEEE 754 arithmetic with no check at all. Every other policy tests the
// mask once and replays the scalar operator lane by lane only when some lane failed.
// Testing that every lane is finite saves negating the mask on the hot path.
template <float_op_kind Op, typename T, int N>
constexpr auto float_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto res {float_lanes<Op, basis_type, N>(access::data(lhs), access::data(rhs))};

    if constexpr (policy_equals<T::error_policy>(overflow_policy::saturate))
    {
        return access::make<V>(res);
    }
    else
    {
        if (!all_of(finite_lanes<basis_type, N>(res))) [[unlikely]]
        {
            return replay_binary(lhs, rhs, [](const T x, const T y) { return float_scalar_op<Op>(x, y); });
        }

        return access::make<V>(res);
    }
}

template <float_op_kind Op, typename T, int N>
constexpr auto float_overflowing_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) noexcept
    -> std::pair<simd::vec<T, N>, typename simd::vec<T, N>::mask_type>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto res {float_lanes<Op, basis_type, N>(access::data(lhs), access::data(rhs))};
    return std::pair<V, typename V::mask_type>{access::make<V>(res), !finite_lanes<basis_type, N>(res)};
}

// ------------------------------
// Increment, decrement, conversions
// ------------------------------

template <typename T, int N>
    requires is_float_element_v<T>
constexpr auto increment(adl_tag, const simd::vec<T, N>& v) noexcept -> simd::vec<T, N>
{
    static_assert(dependent_false<T>, "Increment is deliberately not provided for floating point safe types");
    return v; // LCOV_EXCL_LINE : deliberately unreachable
}

template <typename T, int N>
    requires is_float_element_v<T>
constexpr auto decrement(adl_tag, const simd::vec<T, N>& v) noexcept -> simd::vec<T, N>
{
    static_assert(dependent_false<T>, "Decrement is deliberately not provided for floating point safe types");
    return v; // LCOV_EXCL_LINE : deliberately unreachable
}

// Between policies of one width every lane is copied unchanged, as
// To{static_cast<basis_type>(x)} does. The scalar f32 and f64 do not convert to each other.
template <typename To, typename From, int N>
    requires (is_float_element_v<To> && is_float_element_v<From>)
constexpr auto convert_elements(adl_tag, std::type_identity<To>, const simd::vec<From, N>& v) noexcept -> simd::vec<To, N>
{
    static_assert(std::is_same_v<typename To::basis_type, typename From::basis_type>,
                  "simd::vec can not convert between f32 and f64 elements, because the scalar types can not: "
                  "copy the raw lanes out with operator std::array<basis_type, N>() and convert each value explicitly");

    if constexpr (std::is_same_v<typename To::basis_type, typename From::basis_type>)
    {
        return access::make<simd::vec<To, N>>(access::data(v));
    }
    else
    {
        return simd::vec<To, N>{}; // LCOV_EXCL_LINE : rejected above
    }
}

template <typename To, typename From, int N>
    requires (is_float_element_v<To> != is_float_element_v<From>)
constexpr auto convert_elements(adl_tag, std::type_identity<To>, const simd::vec<From, N>&) -> simd::vec<To, N>
{
    static_assert(dependent_false<To, From>,
                  "simd::vec can not convert between floating point and integer elements, because the scalar "
                  "safe types can not: copy the raw lanes out with operator std::array<basis_type, N>() and "
                  "convert each value explicitly");

    return simd::vec<To, N>{}; // LCOV_EXCL_LINE : deliberately unreachable
}

} // namespace boost::safe_numbers::detail::simd_impl

namespace boost::safe_numbers::simd {

// ------------------------------
// Operators
// ------------------------------

// As for the scalar types, sat_f32 and sat_f64 never throw, and division uses the same
// noexcept condition as the other operators: IEEE 754 division by zero is an error lane
#define BOOST_SAFE_NUMBERS_SIMD_FLOAT_OPERATOR(OP_SYMBOL, OP_KIND)                                                 \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_float_element_v<T>                                                              \
[[nodiscard]] constexpr auto OP_SYMBOL(const vec<T, N>& lhs, const vec<T, N>& rhs)                                \
    noexcept(detail::policy_is_nothrow_arith<T::error_policy, typename T::basis_type>()) -> vec<T, N>             \
{                                                                                                                  \
    return detail::simd_impl::float_op<detail::simd_impl::float_op_kind::OP_KIND>(lhs, rhs);                       \
}

BOOST_SAFE_NUMBERS_SIMD_FLOAT_OPERATOR(operator+, add)
BOOST_SAFE_NUMBERS_SIMD_FLOAT_OPERATOR(operator-, sub)
BOOST_SAFE_NUMBERS_SIMD_FLOAT_OPERATOR(operator*, mul)
BOOST_SAFE_NUMBERS_SIMD_FLOAT_OPERATOR(operator/, div)

#undef BOOST_SAFE_NUMBERS_SIMD_FLOAT_OPERATOR

// The scalar f32 and f64 have no remainder, bitwise, or shift operators

#define BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(OP_SYMBOL, MESSAGE)                                                  \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_float_element_v<T>                                                              \
constexpr auto OP_SYMBOL(const vec<T, N>& lhs, const vec<T, N>&) noexcept -> vec<T, N>                            \
{                                                                                                                  \
    static_assert(detail::dependent_false<T>, MESSAGE);                                                            \
    return lhs; /* LCOV_EXCL_LINE : deliberately unreachable */                                                    \
}

BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(operator%, "There is no operator% for floating point safe types: C++ has no built-in floating point remainder operator")
BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(operator&, "Bitwise AND is deliberately disabled for floating point safe types")
BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(operator|, "Bitwise OR is deliberately disabled for floating point safe types")
BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(operator^, "Bitwise XOR is deliberately disabled for floating point safe types")
BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(operator<<, "Left shift is deliberately disabled for floating point safe types")
BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED(operator>>, "Right shift is deliberately disabled for floating point safe types")

#undef BOOST_SAFE_NUMBERS_SIMD_FLOAT_DISABLED

template <typename T, int N>
    requires detail::simd_impl::is_float_element_v<T>
constexpr auto operator~(const vec<T, N>& v) noexcept -> vec<T, N>
{
    static_assert(detail::dependent_false<T>, "Bitwise NOT is deliberately disabled for floating point safe types");
    return v; // LCOV_EXCL_LINE : deliberately unreachable
}

template <typename T, int N>
    requires detail::simd_impl::is_float_element_v<T>
constexpr auto operator-(const vec<T, N>& v) noexcept -> vec<T, N>
{
    static_assert(detail::dependent_false<T>, "Unary minus is deliberately not provided for floating point safe types");
    return v; // LCOV_EXCL_LINE : deliberately unreachable
}

// ------------------------------
// Overflowing family
// ------------------------------

// The raw IEEE 754 lanes and the mask of the lanes where the operator would have reported
// an error, which is every lane that is not finite. As for the scalar types, this is the
// only free function family for floating point elements.

#define BOOST_SAFE_NUMBERS_SIMD_FLOAT_OVERFLOWING(OP, OP_KIND)                                                     \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_float_element_v<T>                                                              \
[[nodiscard]] constexpr auto overflowing_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept                \
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>                                                         \
{                                                                                                                  \
    return detail::simd_impl::float_overflowing_op<detail::simd_impl::float_op_kind::OP_KIND>(lhs, rhs);           \
}

BOOST_SAFE_NUMBERS_SIMD_FLOAT_OVERFLOWING(add, add)
BOOST_SAFE_NUMBERS_SIMD_FLOAT_OVERFLOWING(sub, sub)
BOOST_SAFE_NUMBERS_SIMD_FLOAT_OVERFLOWING(mul, mul)
BOOST_SAFE_NUMBERS_SIMD_FLOAT_OVERFLOWING(div, div)

#undef BOOST_SAFE_NUMBERS_SIMD_FLOAT_OVERFLOWING

} // namespace boost::safe_numbers::simd

#ifdef _MSC_VER
#  pragma warning(pop)
#endif

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_FLOAT_OPS_HPP
