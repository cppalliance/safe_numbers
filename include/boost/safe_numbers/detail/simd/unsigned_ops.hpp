// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_UNSIGNED_OPS_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_UNSIGNED_OPS_HPP

#include <boost/safe_numbers/detail/simd/vec.hpp>
#include <boost/safe_numbers/detail/unsigned_integer_basis.hpp>

namespace boost::safe_numbers::detail::simd_impl {

// ------------------------------
// Lane kernels
// ------------------------------

// No kernel is undefined behavior in any lane, and every kernel is branch free except the
// 64-bit multiplication forms that test whether all operands fit in 32 bits. A kernel returns
// the lane results and the mask of lanes where the scalar operation reports an error.
// The operators, saturating_*, overflowing_*, and checked_* all use the same kernel.

template <typename S, typename M>
struct kernel_result
{
    S value;
    M error;
};

template <typename S, typename M>
kernel_result(S, M) -> kernel_result<S, M>;

template <typename B, int N>
constexpr auto add_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    const auto res {lhs + rhs};
    return kernel_result{res, res < lhs};
}

template <typename B, int N>
constexpr auto sub_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    return kernel_result{lhs - rhs, rhs > lhs};
}

// ------------------------------
// 64-bit multiplication
// ------------------------------

// No instruction set has a 64 x 64 -> 128-bit vector multiply, so 64-bit lanes use the
// form that measured fastest for the target and lane count on an i9-11900K (GCC 16.2
// std::simd, and the fallback with GCC 16 and Clang 23), over small, large, and mixed operands:
//   split            32-bit halves in vector lanes
//   scalar           each lane's exact 128-bit product from the scalar multiplier
//   small_or_<form>  one vector multiply when every operand fits in 32 bits, else <form>
enum class mul64_form
{
    split,
    small_or_split,
    small_or_scalar,
    scalar
};

template <typename B, int N>
consteval auto default_mul64_form() noexcept -> mul64_form
{
    #if defined(BOOST_SAFE_NUMBERS_HAS_STD_SIMD) && defined(__AVX512DQ__)
    if (N >= 8)
    {
        return mul64_form::split;
    }
    #endif

    #if defined(BOOST_SAFE_NUMBERS_HAS_STD_SIMD) && defined(__AVX2__)
    if (N >= 3)
    {
        return std::is_signed_v<B> ? mul64_form::small_or_scalar : mul64_form::small_or_split;
    }
    #endif

    #if !defined(BOOST_SAFE_NUMBERS_HAS_STD_SIMD) && defined(__GNUC__) && !defined(__clang__) && defined(__x86_64__)
    // Without the branch GCC moves the unsigned per-lane products through the stack
    if (!std::is_signed_v<B>)
    {
        return mul64_form::small_or_scalar;
    }
    #endif

    return mul64_form::scalar;
}

// The exact 128-bit product of each pair of 64-bit lanes, as its low and high words
template <typename B, int N>
constexpr auto wide_product_words(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
    -> std::pair<storage_t<B, N>, storage_t<B, N>>
{
    #ifdef BOOST_INT128_HAS_INT128
    using wide_type = std::conditional_t<std::is_signed_v<B>, int128::detail::builtin_i128, int128::detail::builtin_u128>;
    #else
    using wide_type = std::conditional_t<std::is_signed_v<B>, int128::int128, int128::uint128>;
    #endif

    // Each lane's product is computed for both words; the optimizers keep one multiply
    const storage_t<B, N> low {[&lhs, &rhs](const auto i) { return static_cast<B>(static_cast<wide_type>(lhs[i]) * static_cast<wide_type>(rhs[i])); }};
    const storage_t<B, N> high {[&lhs, &rhs](const auto i) { return static_cast<B>((static_cast<wide_type>(lhs[i]) * static_cast<wide_type>(rhs[i])) >> 64); }};

    return std::pair<storage_t<B, N>, storage_t<B, N>>{low, high};
}

// True when every lane of both operands fits in 32 bits (signed or unsigned like B),
// so that every product is exact in a 64-bit lane
template <typename B, int N>
constexpr auto operands_fit_32_bits(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept -> bool
{
    using unsigned_basis = std::make_unsigned_t<B>;
    using unsigned_storage = storage_t<unsigned_basis, N>;

    const unsigned_storage half_width {static_cast<unsigned_basis>(32U)};
    const unsigned_storage zero {static_cast<unsigned_basis>(0U)};
    const auto ulhs {static_cast<unsigned_storage>(lhs)};
    const auto urhs {static_cast<unsigned_storage>(rhs)};

    if constexpr (std::is_signed_v<B>)
    {
        // x is in [-2^31, 2^31) exactly when x + 2^31 is in [0, 2^32)
        const unsigned_storage bias {static_cast<unsigned_basis>(0x80000000U)};
        return all_of((((ulhs + bias) | (urhs + bias)) >> half_width) == zero);
    }
    else
    {
        return all_of(((ulhs | urhs) >> half_width) == zero);
    }
}

template <mul64_form Form, typename B, int N>
constexpr auto mul64_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
    -> kernel_result<storage_t<B, N>, mask_t<B, N>>
{
    using storage_type = storage_t<B, N>;
    using mask_type = mask_t<B, N>;

    const storage_type zero {static_cast<B>(0U)};

    if constexpr (Form == mul64_form::small_or_split || Form == mul64_form::small_or_scalar)
    {
        if (operands_fit_32_bits<B, N>(lhs, rhs))
        {
            return {lhs * rhs, mask_type{false}};
        }
    }

    if constexpr (Form == mul64_form::split || Form == mul64_form::small_or_split)
    {
        // a * b = ah * bh * 2^64 + (ah * bl + al * bh) * 2^32 + al * bl. It overflows when
        // both high halves are set, when the cross term reaches 2^32, or when adding the
        // shifted cross term to al * bl carries out. The wrapped sum is the wrapped product.
        const storage_type low_half {static_cast<B>(0xFFFFFFFFU)};
        const storage_type half_width {static_cast<B>(32U)};

        const auto lhs_lo {lhs & low_half};
        const auto lhs_hi {lhs >> half_width};
        const auto rhs_lo {rhs & low_half};
        const auto rhs_hi {rhs >> half_width};

        const auto low {lhs_lo * rhs_lo};
        const auto cross {lhs_hi * rhs_lo + lhs_lo * rhs_hi};
        const auto res {(cross << half_width) + low};

        return {res, ((lhs_hi != zero) && (rhs_hi != zero)) || ((cross >> half_width) != zero) || (res < low)};
    }
    else
    {
        const auto words {wide_product_words<B, N>(lhs, rhs)};
        return {words.first, words.second != zero};
    }
}

template <typename B, int N>
constexpr auto mul_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    using storage_type = storage_t<B, N>;
    using mask_type = mask_t<B, N>;

    if constexpr (sizeof(B) < sizeof(std::uint64_t))
    {
        // The exact product fits the doubled lane width. Lanes narrower than int are
        // never multiplied at their own width: u16 * u16 promotes to a signed int,
        // where 65535 * 65535 would overflow.
        using wide_basis = promoted_type<B>;
        using wide_storage = storage_t<wide_basis, N>;

        const auto wide {static_cast<wide_storage>(lhs) * static_cast<wide_storage>(rhs)};
        const auto error {static_cast<mask_type>(wide > wide_storage{static_cast<wide_basis>(std::numeric_limits<B>::max())})};
        return kernel_result{static_cast<storage_type>(wide), error};
    }
    else
    {
        return mul64_lanes<default_mul64_form<B, N>(), B, N>(lhs, rhs);
    }
}

// Mirrors shl_helper: an error when bit_width(lhs) + rhs >= digits. For rhs < digits
// that is lhs >= 2^(digits - 1 - rhs), and every rhs >= digits is an error. The value
// is what overflowing_shl returns: zero for rhs >= digits, else the wrapped shift.
template <typename B, int N>
constexpr auto shl_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    using storage_type = storage_t<B, N>;

    constexpr auto digits {static_cast<B>(std::numeric_limits<B>::digits)};
    const storage_type zero {static_cast<B>(0U)};

    const auto too_far {rhs >= storage_type{digits}};
    const auto count {select(too_far, zero, rhs)};
    const auto shifted {select(too_far, zero, lhs << count)};
    const auto top {lhs >> (storage_type{static_cast<B>(digits - 1U)} - count)};

    return kernel_result{shifted, too_far || (top != zero)};
}

// Mirrors shr_helper: an error when rhs >= digits, where the value is zero
template <typename B, int N>
constexpr auto shr_lanes(const storage_t<B, N>& lhs, const storage_t<B, N>& rhs) noexcept
{
    using storage_type = storage_t<B, N>;

    constexpr auto digits {static_cast<B>(std::numeric_limits<B>::digits)};
    const storage_type zero {static_cast<B>(0U)};

    const auto too_far {rhs >= storage_type{digits}};
    const auto count {select(too_far, zero, rhs)};

    return kernel_result{select(too_far, zero, lhs >> count), too_far};
}

// ------------------------------
// Policy application
// ------------------------------

// Saturate selects the clamp value in the failing lanes. Every other policy adds a single
// any_of to the kernel's hot path, and replays the scalar operation lane by lane only
// when some lane failed.
template <auto Policy, typename V, typename Kernel, typename Scalar>
constexpr auto apply_policy(const V& lhs, const V& rhs, const Kernel& lanes,
                            const typename V::storage_type& saturated, Scalar scalar_op) -> V
{
    if constexpr (policy_equals<Policy>(overflow_policy::saturate))
    {
        static_cast<void>(lhs);
        static_cast<void>(rhs);
        static_cast<void>(scalar_op);
        return access::make<V>(select(lanes.error, saturated, lanes.value));
    }
    else
    {
        static_cast<void>(saturated);

        if (any_of(lanes.error)) [[unlikely]]
        {
            return replay_binary(lhs, rhs, scalar_op);
        }

        return access::make<V>(lanes.value);
    }
}

template <typename V, typename Kernel>
constexpr auto as_overflowing(const Kernel& lanes) noexcept -> std::pair<V, typename V::mask_type>
{
    return std::pair<V, typename V::mask_type>{access::make<V>(lanes.value), lanes.error};
}

template <typename V, typename Kernel>
constexpr auto as_checked(const Kernel& lanes) noexcept -> std::optional<V>
{
    if (any_of(lanes.error))
    {
        return std::nullopt;
    }

    return std::optional<V>{access::make<V>(lanes.value)};
}

template <typename T>
constexpr auto max_of() noexcept
{
    return std::numeric_limits<typename T::basis_type>::max();
}

template <typename T>
constexpr auto zero_of() noexcept
{
    return static_cast<typename T::basis_type>(0U);
}

// ------------------------------
// Operations under an explicit policy
// ------------------------------

// Policy is one of throw_exception, saturate, strict, or a user handler. The cold
// path replays through the scalar *_impl<Policy>, so exceptions, messages, and handler
// arguments are exactly the scalar ones.

template <auto Policy, typename T, int N>
constexpr auto add_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto lanes {add_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, typename V::storage_type{max_of<T>()},
                                [](const T x, const T y) { return add_impl<Policy>(x, y); });
}

template <auto Policy, typename T, int N>
constexpr auto sub_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto lanes {sub_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, typename V::storage_type{zero_of<T>()},
                                [](const T x, const T y) { return sub_impl<Policy>(x, y); });
}

template <auto Policy, typename T, int N>
constexpr auto mul_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto lanes {mul_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, typename V::storage_type{max_of<T>()},
                                [](const T x, const T y) { return mul_impl<Policy>(x, y); });
}

template <auto Policy, typename T, int N>
constexpr auto shl_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto lanes {shl_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, typename V::storage_type{max_of<T>()},
                                [](const T x, const T y) { return shl_impl<Policy>(x, y); });
}

template <auto Policy, typename T, int N>
constexpr auto shr_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using basis_type = typename T::basis_type;

    const auto lanes {shr_lanes<basis_type, N>(access::data(lhs), access::data(rhs))};
    return apply_policy<Policy>(lhs, rhs, lanes, typename V::storage_type{zero_of<T>()},
                                [](const T x, const T y) { return shr_impl<Policy>(x, y); });
}

// A zero divisor lane takes the cold path before any lane is divided, so the vector
// division never sees a zero. Saturate throws there too, as in the scalar types.
template <auto Policy, typename T, int N>
constexpr auto div_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;

    const auto& divisor {access::data(rhs)};
    if (any_of(divisor == typename V::storage_type{zero_of<T>()})) [[unlikely]]
    {
        return replay_binary(lhs, rhs, [](const T x, const T y) { return div_impl<Policy>(x, y); });
    }

    return access::make<V>(divide_lanes<typename T::basis_type, N>(access::data(lhs), divisor));
}

template <auto Policy, typename T, int N>
constexpr auto mod_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;

    const auto& divisor {access::data(rhs)};
    if (any_of(divisor == typename V::storage_type{zero_of<T>()})) [[unlikely]]
    {
        return replay_binary(lhs, rhs, [](const T x, const T y) { return mod_impl<Policy>(x, y); });
    }

    return access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), divisor));
}

// overflowing_div and overflowing_mod never overflow, but still throw on a zero divisor
template <typename T, int N>
constexpr auto overflowing_div_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs)
    -> std::pair<simd::vec<T, N>, typename simd::vec<T, N>::mask_type>
{
    using V = simd::vec<T, N>;
    using mask_type = typename V::mask_type;

    const auto& divisor {access::data(rhs)};
    if (any_of(divisor == typename V::storage_type{zero_of<T>()})) [[unlikely]]
    {
        const auto res {replay_binary(lhs, rhs, [](const T x, const T y) { return div_impl<overflow_policy::overflow_tuple>(x, y).first; })};
        return std::pair<V, mask_type>{res, mask_type{false}}; // LCOV_EXCL_LINE : the replay always throws
    }

    return std::pair<V, mask_type>{access::make<V>(divide_lanes<typename T::basis_type, N>(access::data(lhs), divisor)), mask_type{false}};
}

template <typename T, int N>
constexpr auto overflowing_mod_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs)
    -> std::pair<simd::vec<T, N>, typename simd::vec<T, N>::mask_type>
{
    using V = simd::vec<T, N>;
    using mask_type = typename V::mask_type;

    const auto& divisor {access::data(rhs)};
    if (any_of(divisor == typename V::storage_type{zero_of<T>()})) [[unlikely]]
    {
        const auto res {replay_binary(lhs, rhs, [](const T x, const T y) { return mod_impl<overflow_policy::overflow_tuple>(x, y).first; })};
        return std::pair<V, mask_type>{res, mask_type{false}}; // LCOV_EXCL_LINE : the replay always throws
    }

    return std::pair<V, mask_type>{access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), divisor)), mask_type{false}};
}

template <typename T, int N>
constexpr auto checked_div_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) noexcept -> std::optional<simd::vec<T, N>>
{
    using V = simd::vec<T, N>;

    const auto& divisor {access::data(rhs)};
    if (any_of(divisor == typename V::storage_type{zero_of<T>()}))
    {
        return std::nullopt;
    }

    return std::optional<V>{access::make<V>(divide_lanes<typename T::basis_type, N>(access::data(lhs), divisor))};
}

template <typename T, int N>
constexpr auto checked_mod_op(const simd::vec<T, N>& lhs, const simd::vec<T, N>& rhs) noexcept -> std::optional<simd::vec<T, N>>
{
    using V = simd::vec<T, N>;

    const auto& divisor {access::data(rhs)};
    if (any_of(divisor == typename V::storage_type{zero_of<T>()}))
    {
        return std::nullopt;
    }

    return std::optional<V>{access::make<V>(modulo_lanes<typename T::basis_type, N>(access::data(lhs), divisor))};
}

// ------------------------------
// Increment, decrement, conversions
// ------------------------------

// Replays through the scalar ++ and --, whose messages and handler arguments
// differ from those of + 1 and - 1
template <typename T, int N>
    requires is_unsigned_element_v<T>
constexpr auto increment(adl_tag, const simd::vec<T, N>& v) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using storage_type = typename V::storage_type;

    const auto& lanes {access::data(v)};
    const auto res {lanes + storage_type{static_cast<typename T::basis_type>(1U)}};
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
    requires is_unsigned_element_v<T>
constexpr auto decrement(adl_tag, const simd::vec<T, N>& v) -> simd::vec<T, N>
{
    using V = simd::vec<T, N>;
    using storage_type = typename V::storage_type;

    const auto& lanes {access::data(v)};
    const auto res {lanes - storage_type{static_cast<typename T::basis_type>(1U)}};
    const auto error {lanes == storage_type{zero_of<T>()}};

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
    requires (is_unsigned_element_v<To> && is_unsigned_element_v<From>)
constexpr auto convert_elements(adl_tag, std::type_identity<To>, const simd::vec<From, N>& v) -> simd::vec<To, N>
{
    using from_basis = typename From::basis_type;
    using to_basis = typename To::basis_type;
    using result_type = simd::vec<To, N>;

    const auto& lanes {access::data(v)};

    if constexpr (sizeof(to_basis) < sizeof(from_basis))
    {
        const auto error {lanes > storage_t<from_basis, N>{static_cast<from_basis>(std::numeric_limits<to_basis>::max())}};
        if (any_of(error)) [[unlikely]]
        {
            return replay_unary<result_type>(v, [](const From x) { return To{static_cast<to_basis>(x)}; });
        }
    }

    return access::make<result_type>(static_cast<storage_t<to_basis, N>>(lanes));
}

} // namespace boost::safe_numbers::detail::simd_impl

namespace boost::safe_numbers::simd {

// ------------------------------
// Operators
// ------------------------------

#define BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(OP_SYMBOL, OP_IMPL, NOTHROW)                                     \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_unsigned_element_v<T>                                                           \
[[nodiscard]] constexpr auto OP_SYMBOL(const vec<T, N>& lhs, const vec<T, N>& rhs)                                \
    noexcept(detail::NOTHROW<T::error_policy, typename T::basis_type>()) -> vec<T, N>                             \
{                                                                                                                  \
    return detail::simd_impl::OP_IMPL<T::error_policy>(lhs, rhs);                                                  \
}

BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator+, add_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator-, sub_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator*, mul_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator/, div_op, policy_is_nothrow_div)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator%, mod_op, policy_is_nothrow_div)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator<<, shl_op, policy_is_nothrow_arith)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR(operator>>, shr_op, policy_is_nothrow_arith)

#undef BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_OPERATOR

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto operator&(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;
    return access::make<vec<T, N>>(access::data(lhs) & access::data(rhs));
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto operator|(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;
    return access::make<vec<T, N>>(access::data(lhs) | access::data(rhs));
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto operator^(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;
    return access::make<vec<T, N>>(access::data(lhs) ^ access::data(rhs));
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto operator~(const vec<T, N>& v) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;
    return access::make<vec<T, N>>(~access::data(v));
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
constexpr auto operator-(const vec<T, N>& v) noexcept -> vec<T, N>
{
    static_assert(detail::dependent_false<T>, "Unary minus is deliberately disabled for unsigned safe integers");
    return v; // LCOV_EXCL_LINE : deliberately unreachable
}

// ------------------------------
// Saturating, overflowing, checked, and strict families
// ------------------------------

#define BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY(OP, OP_IMPL, KERNEL, SATURATING_NOEXCEPT)                          \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_unsigned_element_v<T>                                                           \
[[nodiscard]] constexpr auto saturating_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs)                          \
    noexcept(SATURATING_NOEXCEPT) -> vec<T, N>                                                                     \
{                                                                                                                  \
    return detail::simd_impl::OP_IMPL<overflow_policy::saturate>(lhs, rhs);                                        \
}                                                                                                                  \
                                                                                                                   \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_unsigned_element_v<T>                                                           \
[[nodiscard]] constexpr auto overflowing_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept                \
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>                                                         \
{                                                                                                                  \
    using access = detail::simd_impl::access;                                                                      \
    const auto lanes {detail::simd_impl::KERNEL<typename T::basis_type, N>(access::data(lhs), access::data(rhs))}; \
    return detail::simd_impl::as_overflowing<vec<T, N>>(lanes);                                                    \
}                                                                                                                  \
                                                                                                                   \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_unsigned_element_v<T>                                                           \
[[nodiscard]] constexpr auto checked_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept                    \
    -> std::optional<vec<T, N>>                                                                                    \
{                                                                                                                  \
    using access = detail::simd_impl::access;                                                                      \
    const auto lanes {detail::simd_impl::KERNEL<typename T::basis_type, N>(access::data(lhs), access::data(rhs))}; \
    return detail::simd_impl::as_checked<vec<T, N>>(lanes);                                                        \
}                                                                                                                  \
                                                                                                                   \
template <typename T, int N>                                                                                       \
    requires detail::simd_impl::is_unsigned_element_v<T>                                                           \
[[nodiscard]] constexpr auto strict_##OP(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>        \
{                                                                                                                  \
    return detail::simd_impl::OP_IMPL<overflow_policy::strict>(lhs, rhs);                                          \
}

BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY(add, add_op, add_lanes, true)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY(sub, sub_op, sub_lanes, true)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY(mul, mul_op, mul_lanes, true)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY(shl, shl_op, shl_lanes, true)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY(shr, shr_op, shr_lanes, true)

#undef BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_FAMILY

// Division and modulo throw std::domain_error on a zero divisor lane in every family
// except checked_* (std::nullopt) and strict_* (exit), as in the scalar types

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto saturating_div(const vec<T, N>& lhs, const vec<T, N>& rhs) -> vec<T, N>
{
    return detail::simd_impl::div_op<overflow_policy::saturate>(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto saturating_mod(const vec<T, N>& lhs, const vec<T, N>& rhs) -> vec<T, N>
{
    return detail::simd_impl::mod_op<overflow_policy::saturate>(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto overflowing_div(const vec<T, N>& lhs, const vec<T, N>& rhs)
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>
{
    return detail::simd_impl::overflowing_div_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto overflowing_mod(const vec<T, N>& lhs, const vec<T, N>& rhs)
    -> std::pair<vec<T, N>, typename vec<T, N>::mask_type>
{
    return detail::simd_impl::overflowing_mod_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto checked_div(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> std::optional<vec<T, N>>
{
    return detail::simd_impl::checked_div_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto checked_mod(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> std::optional<vec<T, N>>
{
    return detail::simd_impl::checked_mod_op(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto strict_div(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    return detail::simd_impl::div_op<overflow_policy::strict>(lhs, rhs);
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto strict_mod(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    return detail::simd_impl::mod_op<overflow_policy::strict>(lhs, rhs);
}

// ------------------------------
// Widening
// ------------------------------

// The exact sum or product in lanes of twice the width, with the same policy.
// 64-bit lanes have no wider lane type.

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto widening_add(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept
{
    using basis_type = typename T::basis_type;

    static_assert(sizeof(basis_type) < sizeof(std::uint64_t),
                  "widening_add of u64 lanes is not supported: std::simd has no 128-bit lanes");

    if constexpr (sizeof(basis_type) < sizeof(std::uint64_t))
    {
        using access = detail::simd_impl::access;
        using wide_basis = detail::promoted_type<basis_type>;
        using wide_storage = detail::simd_impl::storage_t<wide_basis, N>;
        using result_type = vec<detail::unsigned_integer_basis<wide_basis, T::error_policy>, N>;

        return access::make<result_type>(static_cast<wide_storage>(access::data(lhs)) + static_cast<wide_storage>(access::data(rhs)));
    }
    else
    {
        return lhs; // LCOV_EXCL_LINE : rejected above
    }
}

template <typename T, int N>
    requires detail::simd_impl::is_unsigned_element_v<T>
[[nodiscard]] constexpr auto widening_mul(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept
{
    using basis_type = typename T::basis_type;

    static_assert(sizeof(basis_type) < sizeof(std::uint64_t),
                  "widening_mul of u64 lanes is not supported: std::simd has no 128-bit lanes");

    if constexpr (sizeof(basis_type) < sizeof(std::uint64_t))
    {
        using access = detail::simd_impl::access;
        using wide_basis = detail::promoted_type<basis_type>;
        using wide_storage = detail::simd_impl::storage_t<wide_basis, N>;
        using result_type = vec<detail::unsigned_integer_basis<wide_basis, T::error_policy>, N>;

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

#define BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(OP, OP_IMPL, NOEXCEPT_SPEC, WIDEN_BRANCH)                         \
template <overflow_policy Policy, typename T, int N>                                                               \
    requires detail::simd_impl::is_unsigned_element_v<T>                                                           \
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

BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(add, add_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_WIDEN(add))
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(sub, sub_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(mul, mul_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_WIDEN(mul))
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(div, div_op, Policy == overflow_policy::checked || Policy == overflow_policy::strict, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(mod, mod_op, Policy == overflow_policy::checked || Policy == overflow_policy::strict, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(shl, shl_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)
BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC(shr, shr_op, Policy != overflow_policy::throw_exception, BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN)

#undef BOOST_SAFE_NUMBERS_SIMD_WIDEN
#undef BOOST_SAFE_NUMBERS_SIMD_NO_WIDEN
#undef BOOST_SAFE_NUMBERS_SIMD_UNSIGNED_GENERIC

} // namespace boost::safe_numbers::simd

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_UNSIGNED_OPS_HPP
