// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_VEC_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_VEC_HPP

#include <boost/safe_numbers/detail/simd/config.hpp>
#include <boost/safe_numbers/detail/simd/std_backend.hpp>
#include <boost/safe_numbers/detail/simd/array_backend.hpp>
#include <boost/safe_numbers/detail/type_traits.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <functional>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

namespace boost::safe_numbers::simd {

template <typename T, int N>
class vec;

} // namespace boost::safe_numbers::simd

namespace boost::safe_numbers::detail::simd_impl {

// u8, u16, u32, u64, i8, i16, i32, i64, f32, and f64 in any policy form
template <typename T>
inline constexpr bool is_unsigned_element_v {is_unsigned_library_type_v<T> && !is_bounded_type_v<T> &&
                                             !std::is_same_v<underlying_type_t<T>, int128::uint128>};

template <typename T>
inline constexpr bool is_signed_element_v {is_signed_library_type_v<T> && !is_bounded_type_v<T> &&
                                           !std::is_same_v<underlying_type_t<T>, int128::int128>};

template <typename T>
inline constexpr bool is_float_element_v {is_float_library_type_v<T> && !is_bounded_type_v<T>};

template <typename T>
inline constexpr bool is_supported_element_v {is_unsigned_element_v<T> || is_signed_element_v<T> || is_float_element_v<T>};

template <typename T>
inline constexpr bool is_128_bit_element_v {std::is_same_v<underlying_type_t<T>, int128::uint128> ||
                                            std::is_same_v<underlying_type_t<T>, int128::int128>};

// The basis type of a supported element, and a placeholder otherwise so that the
// class static_asserts are the only diagnostics for an unsupported element
template <typename T>
struct element_basis
{
    using type = std::uint8_t;
};

template <typename T>
    requires is_supported_element_v<T>
struct element_basis<T>
{
    using type = typename T::basis_type;
};

template <typename T>
using element_basis_t = typename element_basis<T>::type;

template <typename T>
consteval auto element_policy() noexcept
{
    if constexpr (is_supported_element_v<T>)
    {
        return T::error_policy;
    }
    else
    {
        return overflow_policy::throw_exception;
    }
}

template <typename T>
consteval auto native_size() noexcept -> int
{
    if constexpr (is_supported_element_v<T>)
    {
        return native_lanes<typename T::basis_type>;
    }
    else
    {
        return 1;
    }
}

template <typename T>
struct is_vec : std::false_type {};

template <typename T, int N>
struct is_vec<simd::vec<T, N>> : std::true_type {};

template <typename T>
inline constexpr bool is_vec_v {is_vec<std::remove_cv_t<T>>::value};

template <typename G, typename T, int I>
concept generator_lane = std::invocable<G&, std::integral_constant<int, I>> &&
                         std::is_same_v<std::remove_cv_t<std::invoke_result_t<G&, std::integral_constant<int, I>>>, T>;

template <typename G, typename T, typename Seq>
inline constexpr bool is_generator_for_v {false};

template <typename G, typename T, std::size_t... I>
inline constexpr bool is_generator_for_v<G, T, std::index_sequence<I...>> {(generator_lane<G, T, static_cast<int>(I)> && ...)};

// Compile-time length of a range when its type carries one
template <typename R>
struct static_extent : std::integral_constant<std::size_t, std::dynamic_extent> {};

template <typename E, std::size_t M>
struct static_extent<E[M]> : std::integral_constant<std::size_t, M> {};

template <typename E, std::size_t M>
struct static_extent<std::array<E, M>> : std::integral_constant<std::size_t, M> {};

template <typename E, std::size_t M>
struct static_extent<std::span<E, M>> : std::integral_constant<std::size_t, M> {};

template <typename R>
inline constexpr std::size_t static_extent_v {static_extent<std::remove_cvref_t<R>>::value};

struct storage_tag {};

// Gives the operation headers the lane storage of a vec without making it public
struct access
{
    template <typename V>
    [[nodiscard]] static constexpr auto data(const V& v) noexcept -> const typename V::storage_type&
    {
        return v.data_;
    }

    template <typename V>
    [[nodiscard]] static constexpr auto make(const typename V::storage_type& s) noexcept -> V
    {
        return V{storage_tag{}, s};
    }
};

// Cold error paths. They recompute every lane in order through the scalar
// operation, so the first lane that fails throws or exits exactly as the scalar
// loop would, and a user handler sees each failing lane with the scalar arguments.
template <typename V, typename F>
BOOST_SAFE_NUMBERS_NOINLINE BOOST_SAFE_NUMBERS_COLD
constexpr auto replay_binary(const V& lhs, const V& rhs, F op) -> V
{
    using basis_type = typename V::basis_type;

    std::array<basis_type, V::size()> res {};
    for (std::size_t i {}; i < res.size(); ++i)
    {
        const auto lane {static_cast<int>(i)};
        res[i] = static_cast<basis_type>(op(lhs[lane], rhs[lane]));
    }

    return V{res};
}

template <typename R, typename V, typename F>
BOOST_SAFE_NUMBERS_NOINLINE BOOST_SAFE_NUMBERS_COLD
constexpr auto replay_unary(const V& v, F op) -> R
{
    using basis_type = typename R::basis_type;

    std::array<basis_type, R::size()> res {};
    for (std::size_t i {}; i < res.size(); ++i)
    {
        res[i] = static_cast<basis_type>(op(v[static_cast<int>(i)]));
    }

    return R{res};
}

// Argument for operations that each element kind's header overloads (conversions,
// increment, decrement): it makes unqualified calls find those overloads by ADL
struct adl_tag {};

} // namespace boost::safe_numbers::detail::simd_impl

namespace boost::safe_numbers::simd {

// A fixed-size vector of safe numbers. Lane i of every operation equals the scalar
// operation on lane i, and an error reports the lowest failing lane exactly as the
// scalar loop over i = 0 ... N - 1 would. The error policy is the element's.
template <typename T, int N = detail::simd_impl::native_size<T>()>
class vec
{
    static_assert(detail::is_library_type_v<T>,
                  "simd::vec requires a Boost.safe_numbers element type such as u32");

    static_assert(!detail::is_bounded_type_v<T>,
                  "simd::vec does not support bounded_uint, bounded_int, or bounded_float elements");

    static_assert(!detail::simd_impl::is_128_bit_element_v<T>,
                  "simd::vec does not support 128-bit elements (u128, i128): std::simd has no 128-bit lanes");

    static_assert(detail::simd_impl::is_supported_element_v<T>,
                  "simd::vec supports the unsigned types u8, u16, u32, and u64, the signed types "
                  "i8, i16, i32, and i64, and the floating point types f32 and f64 in any policy form");

    static_assert(N >= 1, "simd::vec requires at least one lane");

public:

    using value_type = T;
    using basis_type = detail::simd_impl::element_basis_t<T>;
    using storage_type = detail::simd_impl::storage_t<basis_type, N>;
    using mask_type = detail::simd_impl::mask_t<basis_type, N>;

    static constexpr auto error_policy {detail::simd_impl::element_policy<T>()};

    static constexpr std::integral_constant<int, N> size {};

    // Loads and stores copy lanes through the basis type, which relies on this layout
    static_assert(!detail::simd_impl::is_supported_element_v<T> ||
                  (std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T> && sizeof(T) == sizeof(basis_type)),
                  "simd::vec element types must be layout compatible with their basis type");

private:

    storage_type data_ {};

    friend struct detail::simd_impl::access;

    constexpr vec(detail::simd_impl::storage_tag, const storage_type& s) noexcept : data_ {s} {}

public:

    // Zero in every lane, like the scalar types
    constexpr vec() noexcept = default;

    // Broadcast. Only the exact element type is accepted, as in the scalar types.
    template <typename U>
        requires std::is_same_v<U, T>
    explicit constexpr vec(const U x) noexcept : data_ {static_cast<basis_type>(x)} {}

    // Lane i is gen(std::integral_constant<int, i>{}). The calls are unsequenced.
    template <typename G>
        requires (!std::is_same_v<std::remove_cvref_t<G>, vec> && std::invocable<G&, std::integral_constant<int, 0>>)
    explicit constexpr vec(G&& gen)
        : data_ {[&gen](const auto i) { return static_cast<basis_type>(gen(i)); }}
    {
        static_assert(detail::simd_impl::is_generator_for_v<G, T, std::make_index_sequence<static_cast<std::size_t>(N)>>,
                      "The simd::vec generator must return exactly the element type for every lane");
    }

    // Raw lane interop, available on every backend
    explicit constexpr vec(const std::array<basis_type, static_cast<std::size_t>(N)>& lanes) noexcept : data_ {detail::simd_impl::from_array<basis_type, N>(lanes)} {}

    [[nodiscard]] explicit constexpr operator std::array<basis_type, static_cast<std::size_t>(N)>() const noexcept
    {
        return detail::simd_impl::to_array<basis_type, N>(data_);
    }

    #ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD

    explicit constexpr vec(const std::simd::vec<basis_type, N>& lanes) noexcept : data_ {lanes} {}

    [[nodiscard]] explicit constexpr operator std::simd::vec<basis_type, N>() const noexcept
    {
        return data_;
    }

    #endif // BOOST_SAFE_NUMBERS_HAS_STD_SIMD

    // Converts every lane as the scalar conversion would; a lane out of the target
    // range throws std::domain_error whatever the error policy
    template <typename U>
        requires (!std::is_same_v<U, T>)
    explicit constexpr vec(const vec<U, N>& other) : vec {convert_elements(detail::simd_impl::adl_tag {}, std::type_identity<T> {}, other)} {}

    // Precondition: 0 <= i < N
    [[nodiscard]] constexpr auto operator[](const int i) const noexcept -> T
    {
        return T{static_cast<basis_type>(data_[i])};
    }

    // Compound assignment computes the result first, so the operand is unchanged on error.
    // The scalar f32 and f64 deliberately have no compound assignment or unary plus, so
    // neither do vectors of them.
    template <typename U>
    constexpr auto operator+=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() + rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this + rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator-=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() - rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this - rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator*=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() * rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this * rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator/=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() / rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this / rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator%=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() % rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this % rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator&=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() & rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this & rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator|=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() | rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this | rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator^=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() ^ rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this ^ rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator<<=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() << rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this << rhs;
        return *this;
    }

    template <typename U>
    constexpr auto operator>>=(const U& rhs) noexcept(noexcept(std::declval<const vec&>() >> rhs)) -> vec&
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Compound assignment is deliberately not provided for floating point safe types");
        *this = *this >> rhs;
        return *this;
    }

    // Each element kind's header provides increment and decrement (for floating point
    // elements, the static_assert that rejects them)
    constexpr auto operator++() noexcept(detail::policy_is_nothrow_arith<error_policy, basis_type>()) -> vec&
    {
        *this = increment(detail::simd_impl::adl_tag {}, *this);
        return *this;
    }

    constexpr auto operator++(int) noexcept(detail::policy_is_nothrow_arith<error_policy, basis_type>()) -> vec
    {
        const auto old {*this};
        *this = increment(detail::simd_impl::adl_tag {}, *this);
        return old;
    }

    constexpr auto operator--() noexcept(detail::policy_is_nothrow_arith<error_policy, basis_type>()) -> vec&
    {
        *this = decrement(detail::simd_impl::adl_tag {}, *this);
        return *this;
    }

    constexpr auto operator--(int) noexcept(detail::policy_is_nothrow_arith<error_policy, basis_type>()) -> vec
    {
        const auto old {*this};
        *this = decrement(detail::simd_impl::adl_tag {}, *this);
        return old;
    }

    constexpr auto operator+() const noexcept -> vec
    {
        static_assert(!detail::simd_impl::is_float_element_v<T>, "Unary plus is deliberately not provided for floating point safe types");
        return *this;
    }
};

// ------------------------------
// Mask reductions
// ------------------------------

// std::simd's own overloads on the std backend, overloads on the fallback mask otherwise
using detail::simd_impl::all_of;
using detail::simd_impl::any_of;
using detail::simd_impl::none_of;
using detail::simd_impl::reduce_count;
using detail::simd_impl::reduce_min_index;
using detail::simd_impl::reduce_max_index;

// ------------------------------
// Comparisons
// ------------------------------

template <typename T, int N>
[[nodiscard]] constexpr auto operator==(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> typename vec<T, N>::mask_type
{
    using access = detail::simd_impl::access;
    return access::data(lhs) == access::data(rhs);
}

template <typename T, int N>
[[nodiscard]] constexpr auto operator!=(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> typename vec<T, N>::mask_type
{
    using access = detail::simd_impl::access;
    return access::data(lhs) != access::data(rhs);
}

template <typename T, int N>
[[nodiscard]] constexpr auto operator<(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> typename vec<T, N>::mask_type
{
    using access = detail::simd_impl::access;
    return access::data(lhs) < access::data(rhs);
}

template <typename T, int N>
[[nodiscard]] constexpr auto operator<=(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> typename vec<T, N>::mask_type
{
    using access = detail::simd_impl::access;
    return access::data(lhs) <= access::data(rhs);
}

template <typename T, int N>
[[nodiscard]] constexpr auto operator>(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> typename vec<T, N>::mask_type
{
    using access = detail::simd_impl::access;
    return access::data(lhs) > access::data(rhs);
}

template <typename T, int N>
[[nodiscard]] constexpr auto operator>=(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> typename vec<T, N>::mask_type
{
    using access = detail::simd_impl::access;
    return access::data(lhs) >= access::data(rhs);
}

// ------------------------------
// Broadcasting and rejected mixing
// ------------------------------

// vec op T and T op vec broadcast the element. Every other mix is a compile error, as
// in the scalar types: different element types (width, signedness, policy), different
// lane counts, and built-in or other non-element operands.
#define BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP(OP_NAME, OP_SYMBOL)                                              \
template <typename LHS, int LN, typename RHS, int RN>                                                                \
    requires (!std::is_same_v<LHS, RHS> || LN != RN)                                                                 \
constexpr auto OP_SYMBOL(const vec<LHS, LN>&, const vec<RHS, RN>&)                                                   \
{                                                                                                                    \
    if constexpr (LN != RN)                                                                                          \
    {                                                                                                                \
        static_assert(detail::dependent_false<LHS, RHS>,                                                             \
                      "Can not perform " OP_NAME " between simd::vec objects with different numbers of lanes");      \
    }                                                                                                                \
    else                                                                                                             \
    {                                                                                                                \
        static_assert(detail::dependent_false<LHS, RHS>,                                                             \
                      "Can not perform " OP_NAME " between simd::vec objects with different element types "          \
                      "(width, signedness, or overflow policy): convert explicitly first, which is only "            \
                      "possible where the scalar types convert");                                                    \
    }                                                                                                                \
                                                                                                                     \
    return vec<LHS, LN>{};                                                                                           \
}

#define BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP(OP_NAME, OP_SYMBOL)                                              \
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP(OP_NAME, OP_SYMBOL)                                                      \
                                                                                                                     \
template <typename T, int N>                                                                                         \
[[nodiscard]] constexpr auto OP_SYMBOL(const vec<T, N>& lhs, const T& rhs)                                           \
    noexcept(noexcept(OP_SYMBOL(lhs, lhs)))                                                                          \
{                                                                                                                    \
    return OP_SYMBOL(lhs, vec<T, N>{rhs});                                                                           \
}                                                                                                                    \
                                                                                                                     \
template <typename T, int N>                                                                                         \
[[nodiscard]] constexpr auto OP_SYMBOL(const T& lhs, const vec<T, N>& rhs)                                           \
    noexcept(noexcept(OP_SYMBOL(rhs, rhs)))                                                                          \
{                                                                                                                    \
    return OP_SYMBOL(vec<T, N>{lhs}, rhs);                                                                           \
}                                                                                                                    \
                                                                                                                     \
template <typename T, int N, typename U>                                                                             \
    requires (!std::is_same_v<U, T> && !detail::simd_impl::is_vec_v<U>)                                              \
constexpr auto OP_SYMBOL(const vec<T, N>&, const U&)                                                                 \
{                                                                                                                    \
    static_assert(detail::dependent_false<T, U>,                                                                     \
                  "Can not perform " OP_NAME " between a simd::vec and a type other than its element type");         \
    return vec<T, N>{};                                                                                              \
}                                                                                                                    \
                                                                                                                     \
template <typename U, typename T, int N>                                                                             \
    requires (!std::is_same_v<U, T> && !detail::simd_impl::is_vec_v<U>)                                              \
constexpr auto OP_SYMBOL(const U&, const vec<T, N>&)                                                                 \
{                                                                                                                    \
    static_assert(detail::dependent_false<T, U>,                                                                     \
                  "Can not perform " OP_NAME " between a type other than the element type and a simd::vec");         \
    return vec<T, N>{};                                                                                              \
}

BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("equality", operator==)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("inequality", operator!=)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("comparison", operator<)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("comparison", operator<=)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("comparison", operator>)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("comparison", operator>=)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("addition", operator+)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("subtraction", operator-)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("multiplication", operator*)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("division", operator/)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("modulo", operator%)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("bitwise and", operator&)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("bitwise or", operator|)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("bitwise xor", operator^)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("left shift", operator<<)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP("right shift", operator>>)

BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating addition", saturating_add)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating subtraction", saturating_sub)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating multiplication", saturating_mul)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating division", saturating_div)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating modulo", saturating_mod)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating left shift", saturating_shl)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("saturating right shift", saturating_shr)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing addition", overflowing_add)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing subtraction", overflowing_sub)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing multiplication", overflowing_mul)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing division", overflowing_div)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing modulo", overflowing_mod)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing left shift", overflowing_shl)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("overflowing right shift", overflowing_shr)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked addition", checked_add)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked subtraction", checked_sub)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked multiplication", checked_mul)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked division", checked_div)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked modulo", checked_mod)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked left shift", checked_shl)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("checked right shift", checked_shr)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict addition", strict_add)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict subtraction", strict_sub)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict multiplication", strict_mul)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict division", strict_div)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict modulo", strict_mod)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict left shift", strict_shl)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("strict right shift", strict_shr)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("widening addition", widening_add)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("widening multiplication", widening_mul)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("min", min)
BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP("max", max)

#undef BOOST_SAFE_NUMBERS_SIMD_DEFINE_BROADCAST_OP
#undef BOOST_SAFE_NUMBERS_SIMD_DEFINE_MIXED_VEC_OP

// ------------------------------
// Select, min, max, clamp
// ------------------------------

template <typename T, int N>
[[nodiscard]] constexpr auto select(const typename vec<T, N>::mask_type& m, const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;
    return access::make<vec<T, N>>(detail::simd_impl::select_lanes(m, access::data(lhs), access::data(rhs)));
}

// Lane i is std::min(lhs[i], rhs[i]). For floating point lanes that returns lhs when
// the lanes are unordered (NaN) or equal (-0.0 and +0.0), which std::simd::min does not.
template <typename T, int N>
[[nodiscard]] constexpr auto min(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;

    if constexpr (detail::simd_impl::is_float_element_v<T>)
    {
        const auto& a {access::data(lhs)};
        const auto& b {access::data(rhs)};
        return access::make<vec<T, N>>(detail::simd_impl::select_lanes(b < a, b, a));
    }
    else
    {
        return access::make<vec<T, N>>(detail::simd_impl::min(access::data(lhs), access::data(rhs)));
    }
}

// Lane i is std::max(lhs[i], rhs[i])
template <typename T, int N>
[[nodiscard]] constexpr auto max(const vec<T, N>& lhs, const vec<T, N>& rhs) noexcept -> vec<T, N>
{
    using access = detail::simd_impl::access;

    if constexpr (detail::simd_impl::is_float_element_v<T>)
    {
        const auto& a {access::data(lhs)};
        const auto& b {access::data(rhs)};
        return access::make<vec<T, N>>(detail::simd_impl::select_lanes(a < b, b, a));
    }
    else
    {
        return access::make<vec<T, N>>(detail::simd_impl::max(access::data(lhs), access::data(rhs)));
    }
}

// Lane i is std::clamp(v[i], lo[i], hi[i]), so a NaN lane of v stays NaN.
// Precondition: no lane of lo is greater than the same lane of hi.
template <typename T, int N>
[[nodiscard]] constexpr auto clamp(const vec<T, N>& v, const vec<T, N>& lo, const vec<T, N>& hi) noexcept -> vec<T, N>
{
    if constexpr (detail::simd_impl::is_float_element_v<T>)
    {
        using access = detail::simd_impl::access;

        const auto& x {access::data(v)};
        const auto& a {access::data(lo)};
        const auto& b {access::data(hi)};
        return access::make<vec<T, N>>(detail::simd_impl::select_lanes(x < a, a, detail::simd_impl::select_lanes(b < x, b, x)));
    }
    else
    {
        return max(lo, min(hi, v));
    }
}

// ------------------------------
// Reductions
// ------------------------------

// A left fold in lane order with the element's own operation, so overflow is
// reported (or saturated) exactly as by the scalar loop
template <typename T, int N, typename BinaryOperation = std::plus<>>
[[nodiscard]] constexpr auto reduce(const vec<T, N>& v, BinaryOperation op = {})
    noexcept(noexcept(op(std::declval<T>(), std::declval<T>()))) -> T
{
    auto res {v[0]};
    for (int i {1}; i < N; ++i)
    {
        res = op(res, v[i]);
    }

    return res;
}

// Precondition for floating point lanes: no lane is NaN. When -0.0 and +0.0 are both
// the extreme value, which of them is returned is unspecified.
template <typename T, int N>
[[nodiscard]] constexpr auto reduce_min(const vec<T, N>& v) noexcept -> T
{
    return T{static_cast<typename vec<T, N>::basis_type>(detail::simd_impl::reduce_min_lanes(detail::simd_impl::access::data(v)))};
}

template <typename T, int N>
[[nodiscard]] constexpr auto reduce_max(const vec<T, N>& v) noexcept -> T
{
    return T{static_cast<typename vec<T, N>::basis_type>(detail::simd_impl::reduce_max_lanes(detail::simd_impl::access::data(v)))};
}

// ------------------------------
// Loads and stores
// ------------------------------

// Each lane is read through the element's conversion to its basis type, which is
// well defined and compiles to a single vector load.

namespace impl {

template <typename V, typename P>
constexpr auto load_lanes(const P* const p, const int n) noexcept -> V
{
    using basis_type = typename V::basis_type;
    using storage_type = typename V::storage_type;

    return detail::simd_impl::access::make<V>(storage_type{[p, n](const auto i)
    {
        return static_cast<int>(i) < n ? static_cast<basis_type>(p[static_cast<int>(i)]) : basis_type{0};
    }});
}

template <typename V, typename P>
constexpr auto load_all_lanes(const P* const p) noexcept -> V
{
    using basis_type = typename V::basis_type;
    using storage_type = typename V::storage_type;

    return detail::simd_impl::access::make<V>(storage_type{[p](const auto i)
    {
        return static_cast<basis_type>(p[static_cast<int>(i)]);
    }});
}

template <typename V, typename P>
constexpr auto store_lanes(const V& v, P* const p, const int n) noexcept -> void
{
    using value_type = typename V::value_type;

    const auto& lanes {detail::simd_impl::access::data(v)};
    for (int i {}; i < n; ++i)
    {
        p[i] = value_type{lanes[i]};
    }
}

// A contiguous sized range: std::array, std::vector, std::span, or a built-in array.
// Detected through std::data and std::size rather than <ranges>, which some of the
// supported compilers can not parse.
template <typename R>
concept contiguous_sized_range = requires (R& r)
{
    { std::data(r) } -> std::convertible_to<const volatile void*>;
    std::size(r);
};

template <typename R>
using range_element_t = std::remove_cv_t<std::remove_pointer_t<decltype(std::data(std::declval<R&>()))>>;

template <typename V, typename R>
inline constexpr bool is_loadable_range_v {contiguous_sized_range<std::remove_reference_t<R>>};

template <typename V, typename R>
consteval auto check_range_value() noexcept -> bool
{
    static_assert(std::is_same_v<range_element_t<std::remove_reference_t<R>>, typename V::value_type>,
                  "simd loads and stores require a range of exactly the vector's element type; "
                  "move built-in values through std::array<basis_type, static_cast<std::size_t>(N)> instead");
    return true;
}

template <typename V, typename It>
consteval auto check_iterator_value() noexcept -> bool
{
    static_assert(std::is_same_v<std::iter_value_t<It>, typename V::value_type>,
                  "simd loads and stores require iterators to exactly the vector's element type; "
                  "move built-in values through std::array<basis_type, static_cast<std::size_t>(N)> instead");
    return true;
}

template <typename V, typename R>
consteval auto check_static_extent() noexcept -> bool
{
    constexpr auto extent {detail::simd_impl::static_extent_v<R>};
    static_assert(extent == std::dynamic_extent || extent >= static_cast<std::size_t>(V::size()),
                  "The range is shorter than the vector: use partial_load or partial_store");
    return true;
}

template <typename R>
constexpr auto clamp_count(const R n, const int lanes) noexcept -> int
{
    if constexpr (std::is_signed_v<R>)
    {
        if (n < 0)
        {
            return 0;
        }
    }

    return n < static_cast<R>(lanes) ? static_cast<int>(n) : lanes;
}

} // namespace impl

// Precondition: the range holds at least V::size() elements
template <typename V, typename R>
    requires (detail::simd_impl::is_vec_v<V> && impl::is_loadable_range_v<V, R>)
[[nodiscard]] constexpr auto unchecked_load(R&& r) noexcept -> V
{
    static_assert(impl::check_range_value<V, R>() && impl::check_static_extent<V, R>());
    return impl::load_all_lanes<V>(std::data(r));
}

// Precondition: [first, first + n) is valid and n >= V::size()
template <typename V, std::contiguous_iterator It>
    requires detail::simd_impl::is_vec_v<V>
[[nodiscard]] constexpr auto unchecked_load(const It first, const std::iter_difference_t<It> n) noexcept -> V
{
    static_assert(impl::check_iterator_value<V, It>());
    static_cast<void>(n);
    return impl::load_all_lanes<V>(std::to_address(first));
}

// Loads min(size, V::size()) elements and zero fills the remaining lanes
template <typename V, typename R>
    requires (detail::simd_impl::is_vec_v<V> && impl::is_loadable_range_v<V, R>)
[[nodiscard]] constexpr auto partial_load(R&& r) noexcept -> V
{
    static_assert(impl::check_range_value<V, R>());
    return impl::load_lanes<V>(std::data(r), impl::clamp_count(std::size(r), V::size()));
}

template <typename V, std::contiguous_iterator It>
    requires detail::simd_impl::is_vec_v<V>
[[nodiscard]] constexpr auto partial_load(const It first, const std::iter_difference_t<It> n) noexcept -> V
{
    static_assert(impl::check_iterator_value<V, It>());
    return impl::load_lanes<V>(std::to_address(first), impl::clamp_count(n, V::size()));
}

// Precondition: the range holds at least N elements
template <typename T, int N, typename R>
    requires impl::is_loadable_range_v<vec<T, N>, R>
constexpr auto unchecked_store(const vec<T, N>& v, R&& r) noexcept -> void
{
    static_assert(impl::check_range_value<vec<T, N>, R>() && impl::check_static_extent<vec<T, N>, R>());
    impl::store_lanes(v, std::data(r), N);
}

// Precondition: [first, first + n) is valid and n >= N
template <typename T, int N, std::contiguous_iterator It>
constexpr auto unchecked_store(const vec<T, N>& v, const It first, const std::iter_difference_t<It> n) noexcept -> void
{
    static_assert(impl::check_iterator_value<vec<T, N>, It>());
    static_cast<void>(n);
    impl::store_lanes(v, std::to_address(first), N);
}

// Stores min(size, N) lanes
template <typename T, int N, typename R>
    requires impl::is_loadable_range_v<vec<T, N>, R>
constexpr auto partial_store(const vec<T, N>& v, R&& r) noexcept -> void
{
    static_assert(impl::check_range_value<vec<T, N>, R>());
    impl::store_lanes(v, std::data(r), impl::clamp_count(std::size(r), N));
}

template <typename T, int N, std::contiguous_iterator It>
constexpr auto partial_store(const vec<T, N>& v, const It first, const std::iter_difference_t<It> n) noexcept -> void
{
    static_assert(impl::check_iterator_value<vec<T, N>, It>());
    impl::store_lanes(v, std::to_address(first), impl::clamp_count(n, N));
}

} // namespace boost::safe_numbers::simd

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_VEC_HPP
