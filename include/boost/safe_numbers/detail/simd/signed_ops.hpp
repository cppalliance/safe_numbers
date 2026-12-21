// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_SIGNED_OPS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_SIGNED_OPS_HPP

#include <boost/safe_numbers/detail/simd/vec.hpp>
#include <boost/safe_numbers/detail/simd/unsigned_ops.hpp>
#include <boost/safe_numbers/detail/signed_integer_basis.hpp>

namespace boost::safe_numbers::detail::simd_impl {

// ------------------------------
// Lane kernels
// ------------------------------

// Signed lane arithmetic would be undefined behavior on overflow, so + - * of the
// operands and the negations run in the unsigned lanes of the same width, where they
// wrap, and convert back (modular since C++20). The kernels share the policy
// machinery of the unsigned ones and add the direction of each error lane.

template <typename S, typename M>
struct signed_kernel_result
{
    S value;
    M error;
    M toward_min; // the error lanes whose saturated value is min rather than max
};

template <typename S, typename M>
signed_kernel_result(S, M, M) -> signed_kernel_result<S, M>;

template <typename B, int N>
using unsigned_lanes_t = storage_t<std::make_unsigned_t<B>, N>;

// Masks of signed and unsigned lanes of one width are the same type on both backends
// today; the explicit conversion keeps the kernels independent of that
template <typename To, typename M>
constexpr auto mask_cast(const M& m) noexcept -> To
{
    return static_cast<To>(m);
}

// MSVC 14.5 Win32 /O2 access-violates when these kernels are vectorized, including
// the lane-compare form. On that target they run one lane at a time, out of line.
#if !defined(BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR)
#  if defined(_MSC_VER) && !defined(__clang__) && defined(_M_IX86)
#    define BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR 1
#  else
#    define BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR 0
#  endif
#endif

#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_IX86)
#  define BOOST_SAFE_NUMBERS_SIMD_SIGNED_NOINLINE __declspec(noinline)
#else
#  define BOOST_SAFE_NUMBERS_SIMD_SIGNED_NOINLINE
#endif

// The scalar kernels build array backend lanes and masks, which std::simd does not have
#if BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR && defined(BOOST_SAFE_NUMBERS_HAS_STD_SIMD)
#  error "BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR requires the array backend (define BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND)"
#endif

#if BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR

// Packs scalar lane flags into the all-zeros / all-ones mask lanes the vector form uses.
template <typename B, int N>
constexpr auto scalar_signed_result(const storage_t<B, N>& value, const std::array<bool, static_cast<std::size_t>(N)>& error,
                                    const std::array<bool, static_cast<std::size_t>(N)>& toward_min) noexcept
{
    using mask_type = mask_t<B, N>;

    typename mask_type::lanes_type error_lanes {};
    typename mask_type::lanes_type toward_min_lanes {};

    for (int i {0}; i < N; ++i)
    {
        const auto idx {static_cast<std::size_t>(i)};
        error_lanes[idx] = mask_type::lane_of(error[idx]);
        toward_min_lanes[idx] = mask_type::lane_of(toward_min[idx]);
    }

    return signed_kernel_result{value, mask_type{raw_lanes, error_lanes}, mask_type{raw_lanes, toward_min_lanes}};
}

// The Win32 run-time kernels. MSVC rejects constant evaluation of any function that
// contains #pragma loop, so the loops can not live in the constexpr kernels.

template <typename B, int N>
BOOST_SAFE_NUMBERS_SIMD_SIGNED_NOINLINE
auto signed_add_scalar(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    using storage_type = storage_t<B, N>;
    using unsigned_basis = std::make_unsigned_t<B>;

    alignas(16) typename storage_type::lanes_type res {};
    std::array<bool, static_cast<std::size_t>(N)> error {};
    std::array<bool, static_cast<std::size_t>(N)> toward_min {};

    // Keep the loop scalar. The vectorizer is what faults on this target.
    #pragma loop(no_vector)
    for (int i {0}; i < N; ++i)
    {
        const B left {lhs[i]};
        const B right {rhs[i]};
        const B sum {static_cast<B>(static_cast<unsigned_basis>(left) + static_cast<unsigned_basis>(right))};
        const bool left_neg {left < static_cast<B>(0)};
        const bool sum_neg {sum < static_cast<B>(0)};

        res[static_cast<std::size_t>(i)] = sum;
        toward_min[static_cast<std::size_t>(i)] = left_neg;
        // Overflow when the operands share a sign and the result's sign differs
        error[static_cast<std::size_t>(i)] = (left_neg == (right < static_cast<B>(0))) && (left_neg != sum_neg);
    }

    return scalar_signed_result<B, N>(storage_type{res}, error, toward_min);
}

template <typename B, int N>
BOOST_SAFE_NUMBERS_SIMD_SIGNED_NOINLINE
auto signed_sub_scalar(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    using storage_type = storage_t<B, N>;
    using unsigned_basis = std::make_unsigned_t<B>;

    alignas(16) typename storage_type::lanes_type res {};
    std::array<bool, static_cast<std::size_t>(N)> error {};
    std::array<bool, static_cast<std::size_t>(N)> toward_min {};

    #pragma loop(no_vector)
    for (int i {0}; i < N; ++i)
    {
        const B left {lhs[i]};
        const B right {rhs[i]};
        const B diff {static_cast<B>(static_cast<unsigned_basis>(left) - static_cast<unsigned_basis>(right))};
        const bool left_neg {left < static_cast<B>(0)};
        const bool diff_neg {diff < static_cast<B>(0)};

        res[static_cast<std::size_t>(i)] = diff;
        toward_min[static_cast<std::size_t>(i)] = left_neg;
        // Overflow when the operands' signs differ and the result's sign differs from lhs's
        error[static_cast<std::size_t>(i)] = (left_neg != (right < static_cast<B>(0))) && (left_neg != diff_neg);
    }

    return scalar_signed_result<B, N>(storage_type{res}, error, toward_min);
}

template <typename B, int N>
BOOST_SAFE_NUMBERS_SIMD_SIGNED_NOINLINE
auto signed_mul_scalar(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    using storage_type = storage_t<B, N>;

    alignas(16) typename storage_type::lanes_type res {};
    std::array<bool, static_cast<std::size_t>(N)> error {};
    std::array<bool, static_cast<std::size_t>(N)> toward_min {};

    #pragma loop(no_vector)
    for (int i {0}; i < N; ++i)
    {
        const auto idx {static_cast<std::size_t>(i)};
        const B left {lhs[i]};
        const B right {rhs[i]};
        const bool negative {(left < static_cast<B>(0)) != (right < static_cast<B>(0))};

        if constexpr (sizeof(B) < sizeof(std::int64_t))
        {
            using wide_basis = signed_promoted_type<B>;
            const wide_basis wide {static_cast<wide_basis>(static_cast<wide_basis>(left) * static_cast<wide_basis>(right))};
            const bool out_of_range {wide > static_cast<wide_basis>(std::numeric_limits<B>::max()) ||
                                     wide < static_cast<wide_basis>(std::numeric_limits<B>::min())};

            res[idx] = static_cast<B>(wide);
            error[idx] = out_of_range;
        }
        else
        {
            // Same 32-bit split as the vector kernel. |min| = 2^63 is exact in an unsigned lane.
            using unsigned_basis = std::make_unsigned_t<B>;
            constexpr auto low_mask {static_cast<unsigned_basis>(0xFFFFFFFFU)};

            const auto magnitude_of {[](const B lane) -> unsigned_basis
            {
                const auto bits {static_cast<unsigned_basis>(lane)};
                return lane < static_cast<B>(0) ? static_cast<unsigned_basis>(0U) - bits : bits;
            }};

            const unsigned_basis left_mag {magnitude_of(left)};
            const unsigned_basis right_mag {magnitude_of(right)};
            const unsigned_basis left_lo {static_cast<unsigned_basis>(left_mag & low_mask)};
            const unsigned_basis left_hi {static_cast<unsigned_basis>(left_mag >> 32)};
            const unsigned_basis right_lo {static_cast<unsigned_basis>(right_mag & low_mask)};
            const unsigned_basis right_hi {static_cast<unsigned_basis>(right_mag >> 32)};
            const unsigned_basis low {static_cast<unsigned_basis>(left_lo * right_lo)};
            const unsigned_basis cross {static_cast<unsigned_basis>(left_hi * right_lo + left_lo * right_hi)};
            const unsigned_basis magnitude {static_cast<unsigned_basis>((cross << 32) + low)};
            const bool split_overflow {(left_hi != 0U && right_hi != 0U) || (cross >> 32) != 0U || magnitude < low};
            const unsigned_basis limit {negative
                ? static_cast<unsigned_basis>(static_cast<unsigned_basis>(std::numeric_limits<B>::max()) + 1U)
                : static_cast<unsigned_basis>(std::numeric_limits<B>::max())};
            const unsigned_basis wrapped {negative ? static_cast<unsigned_basis>(0U) - magnitude : magnitude};

            res[idx] = static_cast<B>(wrapped);
            error[idx] = split_overflow || magnitude > limit;
        }

        toward_min[idx] = negative;
    }

    return scalar_signed_result<B, N>(storage_type{res}, error, toward_min);
}

#endif // BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR

template <typename B, int N>
constexpr auto signed_add_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
#if BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR
    // Constant evaluation takes the vector form below
    if (!std::is_constant_evaluated())
    {
        return signed_add_scalar<B, N>(lhs, rhs);
    }
#endif

    using storage_type = storage_t<B, N>;
    using unsigned_storage = unsigned_lanes_t<B, N>;

    const storage_type zero {static_cast<B>(0)};
    const auto ulhs {static_cast<unsigned_storage>(lhs)};
    const auto urhs {static_cast<unsigned_storage>(rhs)};
    const auto res {static_cast<storage_type>(ulhs + urhs)};
    const auto toward_min {lhs < zero};
    // Overflow when the operands share a sign and the result's sign differs
    const auto error {(lhs < zero) == (rhs < zero) && toward_min != (res < zero)};

    return signed_kernel_result{res, error, toward_min};
}

template <typename B, int N>
constexpr auto signed_sub_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
#if BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR
    // Constant evaluation takes the vector form below
    if (!std::is_constant_evaluated())
    {
        return signed_sub_scalar<B, N>(lhs, rhs);
    }
#endif

    using storage_type = storage_t<B, N>;
    using unsigned_storage = unsigned_lanes_t<B, N>;

    const storage_type zero {static_cast<B>(0)};
    const auto ulhs {static_cast<unsigned_storage>(lhs)};
    const auto urhs {static_cast<unsigned_storage>(rhs)};
    const auto res {static_cast<storage_type>(ulhs - urhs)};
    const auto toward_min {lhs < zero};
    // Overflow when the operands' signs differ and the result's sign differs from lhs's
    const auto error {(lhs < zero) != (rhs < zero) && toward_min != (res < zero)};

    return signed_kernel_result{res, error, toward_min};
}

template <typename B, int N>
constexpr auto signed_mul_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
#if BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR
    // Constant evaluation takes the vector form below
    if (!std::is_constant_evaluated())
    {
        return signed_mul_scalar<B, N>(lhs, rhs);
    }
#endif

    using storage_type = storage_t<B, N>;
    using mask_type = mask_t<B, N>;

    const storage_type zero {static_cast<B>(0)};
    const auto negative {(lhs < zero) != (rhs < zero)};

    if constexpr (sizeof(B) < sizeof(std::int64_t))
    {
        // The exact product fits the doubled signed lane width, so the wide multiply
        // never overflows
        using wide_basis = signed_promoted_type<B>;
        using wide_storage = storage_t<wide_basis, N>;

        const auto wide {static_cast<wide_storage>(lhs) * static_cast<wide_storage>(rhs)};
        const auto out_of_range {(wide > wide_storage{static_cast<wide_basis>(std::numeric_limits<B>::max())}) ||
                                 (wide < wide_storage{static_cast<wide_basis>(std::numeric_limits<B>::min())})};

        return signed_kernel_result{static_cast<storage_type>(wide), mask_cast<mask_type>(out_of_range), negative};
    }
    else
    {
        // Multiply the magnitudes with the unsigned 32-bit split. |min| = 2^63 is exact in
        // an unsigned lane. A positive product may reach 2^63 - 1 and a negative one 2^63.
        using unsigned_basis = std::make_unsigned_t<B>;
        using unsigned_storage = unsigned_lanes_t<B, N>;
        using unsigned_mask = mask_t<unsigned_basis, N>;

        const unsigned_storage unsigned_zero {static_cast<unsigned_basis>(0U)};
        const auto ulhs {static_cast<unsigned_storage>(lhs)};
        const auto urhs {static_cast<unsigned_storage>(rhs)};

        const auto lhs_magnitude {select(mask_cast<unsigned_mask>(lhs < zero), unsigned_zero - ulhs, ulhs)};
        const auto rhs_magnitude {select(mask_cast<unsigned_mask>(rhs < zero), unsigned_zero - urhs, urhs)};
        const auto magnitude {mul_lanes<unsigned_basis, N>(lhs_magnitude, rhs_magnitude)};

        const auto negative_lanes {mask_cast<unsigned_mask>(negative)};
        const auto limit {select(negative_lanes,
                                 unsigned_storage{static_cast<unsigned_basis>(static_cast<unsigned_basis>(std::numeric_limits<B>::max()) + 1U)},
                                 unsigned_storage{static_cast<unsigned_basis>(std::numeric_limits<B>::max())})};

        // The wrapped product is the magnitude product with the product's sign
        const auto wrapped {select(negative_lanes, unsigned_zero - magnitude.value, magnitude.value)};
        const auto error {magnitude.error || (magnitude.value > limit)};

        return signed_kernel_result{static_cast<storage_type>(wrapped), mask_cast<mask_type>(error), negative};
    }
}

// ------------------------------
// Helpers
// ------------------------------

template <typename T>
constexpr auto min_of() noexcept
{
    return std::numeric_limits<typename T::basis_type>::min();
}

// The saturated value of each lane: min in the lanes that err toward min, else max
template <typename T, int N, typename Kernel>
constexpr auto saturated_lanes(const Kernel& lanes) noexcept
{
    using storage_type = typename simd::vec<T, N>::storage_type;
    return select(lanes.toward_min, storage_type{min_of<T>()}, storage_type{max_of<T>()});
}

// Lanes that divide min by -1, the only quotient that overflows
template <typename T, int N>
constexpr auto min_by_minus_one(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) noexcept
{
    using basis_type = typename T::basis_type;
    using storage_type = typename simd::vec<T, N>::storage_type;

    return (access::data(lhs) == storage_type{min_of<T>()}) &&
           (access::data(rhs) == storage_type{static_cast<basis_type>(-1)});
}

// The divisor with the min / -1 lanes replaced by 1, where min / 1 is min and min % 1 is 0,
// exactly the scalar fallback values. Precondition: no zero divisor lane.
template <typename T, int N, typename Mask>
constexpr auto safe_divisor(const simd::vec<T, N>& rhs, const Mask& overflow) noexcept
{
    using basis_type = typename T::basis_type;
    using storage_type = typename simd::vec<T, N>::storage_type;

    return select(overflow, storage_type{static_cast<basis_type>(1)}, access::data(rhs));
}

template <typename T, int N>
constexpr auto zero_divisor_lanes(const simd::vec<T, N>& rhs) noexcept
{
    using storage_type = typename simd::vec<T, N>::storage_type;
    return access::data(rhs) == storage_type{zero_of<T>()};
}

// ------------------------------
// Operations under an explicit policy
// ------------------------------

// The cold path replays through the scalar detail::impl::*_impl<Policy>, so the overflow
// and underflow classification, the messages, and the handler arguments are the scalar ones

template <auto Policy, typename T, int N>
constexpr auto signed_add_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using basis_type = typename T::basis_type;

    const auto lanes {signed_add_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, saturated_lanes<T, N>(lanes),
                                [](const T x, const T y) { return detail::impl::add_impl<Policy>(x, y); });
}

template <auto Policy, typename T, int N>
constexpr auto signed_sub_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using basis_type = typename T::basis_type;

    const auto lanes {signed_sub_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, saturated_lanes<T, N>(lanes),
                                [](const T x, const T y) { return detail::impl::sub_impl<Policy>(x, y); });
}

template <auto Policy, typename T, int N>
constexpr auto signed_mul_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using basis_type = typename T::basis_type;

    const auto lanes {signed_mul_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, saturated_lanes<T, N>(lanes),
                                [](const T x, const T y) { return detail::impl::mul_impl<Policy>(x, y); });
}

// A zero divisor lane takes the cold path before any lane is divided, under every
// policy (saturate throws there too, as in the scalar types). min / -1 saturates to max,
// and is the error of every other policy.
template <auto Policy, typename T, int N>
constexpr auto signed_div_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using storage_type = typename V::storage_type;

    const auto scalar_op {[](const T x, const T y) { return detail::impl::div_impl<Policy>(x, y); }};
    const auto overflow {min_by_minus_one(lhs, rhs)};

    if constexpr (policy_equals<Policy>(overflow_policy::saturate))
    {
        if (any_of(zero_divisor_lanes(rhs))) [[unlikely]]
        {
            return replay_binary(lhs, rhs, scalar_op);
        }

        const auto quotient {divide_lanes<typename T::basis_type, N>(access::data(lhs), safe_divisor(rhs, overflow))};
        return access::make<V>(select(overflow, storage_type{max_of<T>()}, quotient));
    }
    else
    {
        if (any_of(zero_divisor_lanes(rhs) || overflow)) [[unlikely]]
        {
            return replay_binary(lhs, rhs, scalar_op);
        }

        return access::make<V>(divide_lanes<typename T::basis_type, N>(access::data(lhs), access::data(rhs)));
    }
}

// min % -1 saturates to 0, the mathematical result, and is the error of every other policy
template <auto Policy, typename T, int N>
constexpr auto signed_mod_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;

    const auto scalar_op {[](const T x, const T y) { return detail::impl::mod_impl<Policy>(x, y); }};
    const auto overflow {min_by_minus_one(lhs, rhs)};

    if constexpr (policy_equals<Policy>(overflow_policy::saturate))
    {
        if (any_of(zero_divisor_lanes(rhs))) [[unlikely]]
        {
            return replay_binary(lhs, rhs, scalar_op);
        }

        return access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), safe_divisor(rhs, overflow)));
    }
    else
    {
        if (any_of(zero_divisor_lanes(rhs) || overflow)) [[unlikely]]
        {
            return replay_binary(lhs, rhs, scalar_op);
        }

        return access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), access::data(rhs)));
    }
}

// overflowing_div and overflowing_mod flag min / -1 and min % -1 with the wrapped values
// min and 0, and still throw on a zero divisor
template <typename T, int N>
constexpr auto signed_overflowing_div_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs)
    -> std::pair<simd::vec<T, N>, typename simd::vec<T, N>::mask_type>
{
    using V = simd::vec<T, N>;
    using mask_type = typename V::mask_type;

    if (any_of(zero_divisor_lanes(rhs))) [[unlikely]]
    {
        const auto res {replay_binary(lhs, rhs, [](const T x, const T y) { return detail::impl::div_impl<overflow_policy::overflow_tuple>(x, y).first; })};
        return std::pair<V, mask_type>{res, mask_type{false}}; // LCOV_EXCL_LINE : the replay always throws
    }

    const auto overflow {min_by_minus_one(lhs, rhs)};
    return std::pair<V, mask_type>{access::make<V>(divide_lanes<typename T::basis_type, N>(access::data(lhs), safe_divisor(rhs, overflow))), overflow};
}

template <typename T, int N>
constexpr auto signed_overflowing_mod_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs)
    -> std::pair<simd::vec<T, N>, typename simd::vec<T, N>::mask_type>
{
    using V = simd::vec<T, N>;
    using mask_type = typename V::mask_type;

    if (any_of(zero_divisor_lanes(rhs))) [[unlikely]]
    {
        const auto res {replay_binary(lhs, rhs, [](const T x, const T y) { return detail::impl::mod_impl<overflow_policy::overflow_tuple>(x, y).first; })};
        return std::pair<V, mask_type>{res, mask_type{false}}; // LCOV_EXCL_LINE : the replay always throws
    }

    const auto overflow {min_by_minus_one(lhs, rhs)};
    return std::pair<V, mask_type>{access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), safe_divisor(rhs, overflow))), overflow};
}

template <typename T, int N>
constexpr auto signed_checked_div_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) noexcept -> std::optional<simd::vec<T, N>>
{
    using V = simd::vec<T, N>;

    if (any_of(zero_divisor_lanes(rhs) || min_by_minus_one(lhs, rhs)))
    {
        return std::nullopt;
    }

    return std::optional<V>{access::make<V>(divide_lanes<typename T::basis_type, N>(access::data(lhs), access::data(rhs)))};
}

template <typename T, int N>
constexpr auto signed_checked_mod_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) noexcept -> std::optional<simd::vec<T, N>>
{
    using V = simd::vec<T, N>;

    if (any_of(zero_divisor_lanes(rhs) || min_by_minus_one(lhs, rhs)))
    {
        return std::nullopt;
    }

    return std::optional<V>{access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), access::data(rhs)))};
}

// ------------------------------
// Unary minus, increment, decrement, conversions
// ------------------------------

// -min is the only error. The scalar type throws std::domain_error there but hands a
// user handler error_kind::overflow, which the replay reproduces.
template <typename T, int N>
constexpr auto negate(const simd::vec<T, N>& v) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;
    using storage_type = typename V::storage_type;
    using unsigned_storage = unsigned_lanes_t<basis_type, N>;

    const auto& lanes {access::data(v)};
    const auto res {static_cast<storage_type>(unsigned_storage{static_cast<std::make_unsigned_t<basis_type>>(0U)} - static_cast<unsigned_storage>(lanes))};
    const auto error {lanes == storage_type{min_of<T>()}};

    if constexpr (policy_equals<T::error_policy>(overflow_policy::saturate))
    {
        return access::make<V>(select(error, storage_type{max_of<T>()}, res));
    }
    else
    {
        if (any_of(error)) [[unlikely]]
        {
            return replay_unary<V>(v, [](const T x) { return -x; });
        }

        return access::make<V>(res);
    }
}

// Replays through the scalar ++ and --, whose messages and handler arguments differ
// from those of + 1 and - 1. Saturation leaves max and min unchanged.
template <typename T, int N>
    requires is_signed_element_v<T>
constexpr auto increment(adl_tag, const simd::vec<T, N>& v) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;
    using storage_type = typename V::storage_type;
    using unsigned_storage = unsigned_lanes_t<basis_type, N>;

    const auto& lanes {access::data(v)};
    const auto res {static_cast<storage_type>(static_cast<unsigned_storage>(lanes) + unsigned_storage{static_cast<std::make_unsigned_t<basis_type>>(1U)})};
    const auto error {lanes == storage_type{max_of<T>()}};

    if constexpr (policy_equals<T::error_policy>(overflow_policy::saturate))
    {
        return access::make<V>(select(error, lanes, res));
    }
    else
    {
        if (any_of(error)) [[unlikely]]
        {
            return replay_unary<V>(v, [](const T x)
            {
                auto y {x};
                ++y;
                return y;
            });
        }

        return access::make<V>(res);
    }
}

template <typename T, int N>
    requires is_signed_element_v<T>
constexpr auto decrement(adl_tag, const simd::vec<T, N>& v) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;
    using storage_type = typename V::storage_type;
    using unsigned_storage = unsigned_lanes_t<basis_type, N>;

    const auto& lanes {access::data(v)};
    const auto res {static_cast<storage_type>(static_cast<unsigned_storage>(lanes) - unsigned_storage{static_cast<std::make_unsigned_t<basis_type>>(1U)})};
    const auto error {lanes == storage_type{min_of<T>()}};

    if constexpr (policy_equals<T::error_policy>(overflow_policy::saturate))
    {
        return access::make<V>(select(error, lanes, res));
    }
    else
    {
        if (any_of(error)) [[unlikely]]
        {
            return replay_unary<V>(v, [](const T x)
            {
                auto y {x};
                --y;
                return y;
            });
        }

        return access::make<V>(res);
    }
}

// Every lane converts as T{static_cast<basis_type>(lane)} does: narrowing out of range
// throws std::domain_error whatever the policy, widening is always exact
template <typename To, typename From, int N>
    requires (is_signed_element_v<To> && is_signed_element_v<From>)
constexpr auto convert_elements(adl_tag, std::type_identity<To>, const simd::vec<From, N>& v) -> simd::vec<To, N>
{
    using from_basis = typename From::basis_type;
    using to_basis = typename To::basis_type;
    using from_storage = storage_t<from_basis, N>;
    using result_type = simd::vec<To, N>;

    const auto& lanes {access::data(v)};

    if constexpr (sizeof(to_basis) < sizeof(from_basis))
    {
        const auto error {(lanes > from_storage{static_cast<from_basis>(std::numeric_limits<to_basis>::max())}) ||
                          (lanes < from_storage{static_cast<from_basis>(std::numeric_limits<to_basis>::min())})};

        if (any_of(error)) [[unlikely]]
        {
            return replay_unary<result_type>(v, [](const From x) { return To{static_cast<to_basis>(x)}; });
        }
    }

    return access::make<result_type>(static_cast<storage_t<to_basis, N>>(lanes));
}

// Unlike the scalar types, the vectors deliberately do not convert between signed and unsigned
template <typename To, typename From, int N>
    requires ((is_signed_element_v<To> && is_unsigned_element_v<From>) || (is_unsigned_element_v<To> && is_signed_element_v<From>))
constexpr auto convert_elements(adl_tag, std::type_identity<To>, const simd::vec<From, N>&) -> simd::vec<To, N>
{
    static_assert(dependent_false<To, From>,
                  "simd::vec deliberately does not convert between signed and unsigned elements: copy the "
                  "raw lanes out with operator std::array<basis_type, N>() and convert each value explicitly");

    return simd::vec<To, N>{}; // LCOV_EXCL_LINE : deliberately unreachable
}

} // namespace boost::safe_numbers::detail::simd_impl

namespace boost::safe_numbers::simd {

// ------------------------------
// Operators
// ------------------------------

#define BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR(OP_SYMBOL, OP_IMPL, NOTHROW)                                       \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
[[nodiscard]] constexpr auto OP_SYMBOL(const vec<T, N>& lhs, const vec<T, N>& rhs)                                \
    noexcept(detail::NOTHROW<T::error_policy, typename T::basis_type>()) -> vec<T, N>                             \
{                                                                                                                  \
    return detail::simd_impl::OP_IMPL<T::error_policy>(lhs, rhs);                                                  \
}

BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR(operator+, signed_add_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR(operator-, signed_sub_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR(operator*, signed_mul_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR(operator/, signed_div_op, policy_is_nothrow_div)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR(operator%, signed_mod_op, policy_is_nothrow_div)

#undef BOOST_SAFE_NUMBERS_SIMD_SIGNED_OPERATOR

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto operator-(const vec<T, N>& v)
    noexcept(detail::policy_is_nothrow_arith<T::error_policy, typename T::basis_type>()) -> vec<T, N>
{
    return detail::simd_impl::negate(v);
}

// Bitwise and shift operators are disabled for signed elements, as for the scalar types

#define BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED(OP_SYMBOL, MESSAGE)                                                 \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
constexpr auto OP_SYMBOL(const vec<T, N>& lhs, const vec<T, N>&) noexcept -> vec<T, N>                            \
{                                                                                                                  \
    static_assert(detail::dependent_false<T>, MESSAGE);                                                            \
    return lhs; /* LCOV_EXCL_LINE : deliberately unreachable */                                                    \
}

BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED(operator&, "Bitwise AND is deliberately disabled for signed safe integers (see Ada)")
BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED(operator|, "Bitwise OR is deliberately disabled for signed safe integers (see Ada)")
BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED(operator^, "Bitwise XOR is deliberately disabled for signed safe integers (see Ada)")
BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED(operator<<, "Left shift is deliberately disabled for signed safe integers (see Ada)")
BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED(operator>>, "Right shift is deliberately disabled for signed safe integers (see Ada)")

#undef BOOST_SAFE_NUMBERS_SIMD_SIGNED_DISABLED

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
constexpr auto operator~(const vec<T, N>& v) noexcept -> vec<T, N>
{
    static_assert(detail::dependent_false<T>, "Bitwise NOT is deliberately disabled for signed safe integers (see Ada)");
    return v; // LCOV_EXCL_LINE : deliberately unreachable
}

// ------------------------------
// Saturating, overflowing, checked, and strict families
// ------------------------------

#define BOOST_SAFE_NUMBERS_SIMD_SIGNED_FAMILY(OP, OP_IMPL, KERNEL)                                                 \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
[[nodiscard]] constexpr auto saturating_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>    \
{                                                                                                                  \
    return detail::simd_impl::OP_IMPL<overflow_policy::saturate>(lhs, rhs);                                        \
}                                                                                                                  \
                                                                                                                   \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
[[nodiscard]] constexpr auto overflowing_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept                \
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>                                                         \
{                                                                                                                  \
    using access = detail::simd_impl::access;                                                                      \
    const auto lanes {detail::simd_impl::KERNEL<typename T::basis_type, N>(access::data(lhs), access::data(rhs))}; \
    return detail::simd_impl::as_overflowing<vec<T, N>>(lanes);                                                    \
}                                                                                                                  \
                                                                                                                   \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
[[nodiscard]] constexpr auto checked_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept                    \
    -> std::optional<vec<T, N>>                                                                                    \
{                                                                                                                  \
    using access = detail::simd_impl::access;                                                                      \
    const auto lanes {detail::simd_impl::KERNEL<typename T::basis_type, N>(access::data(lhs), access::data(rhs))}; \
    return detail::simd_impl::as_checked<vec<T, N>>(lanes);                                                        \
}                                                                                                                  \
                                                                                                                   \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
[[nodiscard]] constexpr auto strict_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>        \
{                                                                                                                  \
    return detail::simd_impl::OP_IMPL<overflow_policy::strict>(lhs, rhs);                                          \
}

BOOST_SAFE_NUMBERS_SIMD_SIGNED_FAMILY(add, signed_add_op, signed_add_lanes)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_FAMILY(sub, signed_sub_op, signed_sub_lanes)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_FAMILY(mul, signed_mul_op, signed_mul_lanes)

#undef BOOST_SAFE_NUMBERS_SIMD_SIGNED_FAMILY

// Division and modulo throw std::domain_error on a zero divisor lane in every family
// except checked_* (std::nullopt) and strict_* (exit), as in the scalar types

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto saturating_div(const vec<T, N>& lhs, const vec<T, N>& rhs) -> vec<T, N>
{
    return detail::simd_impl::signed_div_op<overflow_policy::saturate>(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto saturating_mod(const vec<T, N>& lhs, const vec<T, N>& rhs) -> vec<T, N>
{
    return detail::simd_impl::signed_mod_op<overflow_policy::saturate>(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto overflowing_div(const vec<T, N>& lhs, const vec<T, N>& rhs)
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>
{
    return detail::simd_impl::signed_overflowing_div_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto overflowing_mod(const vec<T, N>& lhs, const vec<T, N>& rhs)
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>
{
    return detail::simd_impl::signed_overflowing_mod_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto checked_div(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> std::optional<vec<T, N>>
{
    return detail::simd_impl::signed_checked_div_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto checked_mod(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> std::optional<vec<T, N>>
{
    return detail::simd_impl::signed_checked_mod_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto strict_div(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    return detail::simd_impl::signed_div_op<overflow_policy::strict>(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto strict_mod(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    return detail::simd_impl::signed_mod_op<overflow_policy::strict>(lhs, rhs);
}

// ------------------------------
// Widening
// ------------------------------

// The exact sum or product in signed lanes of twice the width, with the same policy.
// 64-bit lanes have no wider lane type.

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto widening_add(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept
{
    using basis_type = typename T::basis_type;

    static_assert(sizeof(basis_type) < sizeof(std::int64_t),
                  "widening_add of i64 lanes is not supported: std::simd has no 128-bit lanes");

    if constexpr (sizeof(basis_type) < sizeof(std::int64_t))
    {
        using access = detail::simd_impl::access;
        using wide_basis = detail::signed_promoted_type<basis_type>;
        using wide_storage = detail::simd_impl::storage_t<wide_basis, N>;
        using result_type = vec<detail::signed_integer_basis<wide_basis, T::error_policy>, N>;

        return access::make<result_type>(static_cast<wide_storage>(access::data(lhs)) + static_cast<wide_storage>(access::data(rhs)));
    }
    else
    {
        return lhs; // LCOV_EXCL_LINE : rejected above
    }
}

template <typename T, int N>
    requires detail::simd_impl::is_signed_element_v<T>
[[nodiscard]] constexpr auto widening_mul(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept
{
    using basis_type = typename T::basis_type;

    static_assert(sizeof(basis_type) < sizeof(std::int64_t),
                  "widening_mul of i64 lanes is not supported: std::simd has no 128-bit lanes");

    if constexpr (sizeof(basis_type) < sizeof(std::int64_t))
    {
        using access = detail::simd_impl::access;
        using wide_basis = detail::signed_promoted_type<basis_type>;
        using wide_storage = detail::simd_impl::storage_t<wide_basis, N>;
        using result_type = vec<detail::signed_integer_basis<wide_basis, T::error_policy>, N>;

        return access::make<result_type>(static_cast<wide_storage>(access::data(lhs)) * static_cast<wide_storage>(access::data(rhs)));
    }
    else
    {
        return lhs; // LCOV_EXCL_LINE : rejected above
    }
}

// ------------------------------
// Generic policy-parameterized functions
// ------------------------------

#define BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC(OP, OP_IMPL, NOEXCEPT_SPEC, WIDEN_BRANCH)                           \
template <overflow_policy Policy, typename T, int N>                                                               \
    requires detail::simd_impl::is_signed_element_v<T>                                                             \
[[nodiscard]] constexpr auto OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept(NOEXCEPT_SPEC)               \
{                                                                                                                  \
    if constexpr (Policy == overflow_policy::throw_exception)                                                      \
    {                                                                                                              \
        return detail::simd_impl::OP_IMPL<overflow_policy::throw_exception>(lhs, rhs);                             \
    }                                                                                                              \
    else if constexpr (Policy == overflow_policy::saturate)                                                        \
    {                                                                                                              \
        return saturating_##OP(lhs, rhs);                                                                          \
    }                                                                                                              \
    else if constexpr (Policy == overflow_policy::overflow_tuple)                                                  \
    {                                                                                                              \
        return overflowing_##OP(lhs, rhs);                                                                         \
    }                                                                                                              \
    else if constexpr (Policy == overflow_policy::checked)                                                         \
    {                                                                                                              \
        return checked_##OP(lhs, rhs);                                                                             \
    }                                                                                                              \
    else if constexpr (Policy == overflow_policy::strict)                                                          \
    {                                                                                                              \
        return strict_##OP(lhs, rhs);                                                                              \
    }                                                                                                              \
    WIDEN_BRANCH                                                                                                   \
    else                                                                                                           \
    {                                                                                                              \
        static_assert(detail::dependent_false<T>, "Policy is not supported for this operation");                   \
        return lhs;                                                                                                \
    }                                                                                                              \
}

#define BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN
#define BOOST_SAFE_NUMBERS_SIMD_WIDEN(OP) else if constexpr (Policy == overflow_policy::widen) { return widening_##OP(lhs, rhs); }

BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC(add, signed_add_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_WIDEN(add))
BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC(sub, signed_sub_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC(mul, signed_mul_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_WIDEN(mul))
BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC(div, signed_div_op, Policy == overflow_policy::checked || Policy == overflow_policy::strict, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)
BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC(mod, signed_mod_op, Policy == overflow_policy::checked || Policy == overflow_policy::strict, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)

#undef BOOST_SAFE_NUMBERS_SIMD_WIDEN
#undef BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN
#undef BOOST_SAFE_NUMBERS_SIMD_SIGNED_GENERIC

} // namespace boost::safe_numbers::simd

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_SIGNED_OPS_HPP
