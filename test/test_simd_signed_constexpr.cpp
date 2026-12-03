// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec of signed elements is usable in constant expressions on both backends. The
// constant evaluator rejects undefined behavior, so the edge lanes (min, max, min / -1)
// also prove that no lane computation overflows a signed lane.

// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

// -2, -1, 0, ..., 13, then repeating, so every lane fits i8 at the native AVX-512 width
template <typename T, int N>
constexpr auto ramp() -> simd::vec<T, N>
{
    using basis_type = typename T::basis_type;
    return simd::vec<T, N>{[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) % 16 - 2)}; }};
}

// even, odd, even, odd, ...
template <typename T, int N>
constexpr auto alternating(const typename T::basis_type even, const typename T::basis_type odd) -> simd::vec<T, N>
{
    return simd::vec<T, N>{[even, odd](const auto i) { return T{static_cast<int>(i) % 2 == 0 ? even : odd}; }};
}

template <typename T, int N>
constexpr auto check() -> bool
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;
    using sat_type = detail::signed_integer_basis<basis_type, overflow_policy::saturate>;
    using S = simd::vec<sat_type, N>;

    constexpr auto max {std::numeric_limits<basis_type>::max()};
    constexpr auto min {std::numeric_limits<basis_type>::min()};
    constexpr auto zero {static_cast<basis_type>(0)};
    const auto a {ramp<T, N>()};
    const V three {T{static_cast<basis_type>(3)}};
    const V minus_one {T{static_cast<basis_type>(-1)}};

    const auto sum {a + three};
    const auto difference {sum - three};
    const auto product {a * three};
    const auto quotient {product / three};
    const auto remainder {(a + T{static_cast<basis_type>(10)}) % three};
    const auto negated {-(-a)};

    // Saturation is a defined value, so it stays a constant expression
    const auto edges {alternating<T, N>(min, max)};
    const auto sat_edges {alternating<sat_type, N>(min, max)};
    const S sat_minus_one {minus_one};
    const auto saturated_sum {sat_edges + sat_minus_one};
    const auto saturated_negation {-sat_edges};
    const auto saturated_quotient {sat_edges / sat_minus_one};
    const auto saturated_remainder {sat_edges % sat_minus_one};

    const auto [wrapped, flags] {simd::overflowing_add(V{T{max}}, V{T{static_cast<basis_type>(1)}})};
    const auto [wrapped_quotient, quotient_flags] {simd::overflowing_div(V{T{min}}, minus_one)};
    const auto [wrapped_product, product_flags] {simd::overflowing_mul(edges, edges)};

    auto incremented {a};
    ++incremented;

    auto decremented {S{V{T{min}}}};
    --decremented;

    // The strict_* functions and the generic forms agree with the operators when no lane fails
    const auto shifted {a + T{static_cast<basis_type>(10)}};
    const auto strict_ok {all_of(simd::strict_add(a, three) == sum) &&
                          all_of(simd::strict_sub(sum, three) == a) &&
                          all_of(simd::strict_mul(a, three) == product) &&
                          all_of(simd::strict_div(product, three) == quotient) &&
                          all_of(simd::strict_mod(shifted, three) == remainder) &&
                          all_of(simd::add<overflow_policy::strict>(a, three) == sum) &&
                          all_of(simd::sub<overflow_policy::strict>(sum, three) == a) &&
                          all_of(simd::mul<overflow_policy::strict>(a, three) == product) &&
                          all_of(simd::div<overflow_policy::strict>(product, three) == quotient) &&
                          all_of(simd::mod<overflow_policy::strict>(shifted, three) == remainder)};

    // Widening forms are exact in lanes of twice the width
    auto widened_ok {true};
    if constexpr (sizeof(basis_type) < sizeof(std::int64_t))
    {
        using wide_basis = detail::signed_promoted_type<basis_type>;
        using W = detail::signed_integer_basis<wide_basis>;

        const auto wide_sum {simd::add<overflow_policy::widen>(V{T{min}}, V{T{min}})};
        const auto wide_product {simd::mul<overflow_policy::widen>(V{T{min}}, V{T{min}})};
        widened_ok = wide_sum[0] == W{static_cast<wide_basis>(2 * static_cast<wide_basis>(min))} &&
                     wide_product[0] == W{static_cast<wide_basis>(static_cast<wide_basis>(min) * static_cast<wide_basis>(min))};
    }

    return strict_ok && widened_ok &&
           all_of(difference == a) &&
           all_of(quotient == a) &&
           all_of(negated == a) &&
           all_of(remainder >= V{}) &&
           all_of(saturated_sum == alternating<sat_type, N>(min, static_cast<basis_type>(max - 1))) &&
           all_of(saturated_negation == alternating<sat_type, N>(max, static_cast<basis_type>(-max))) &&
           all_of(saturated_quotient == alternating<sat_type, N>(max, static_cast<basis_type>(-max))) &&
           all_of(saturated_remainder == S{}) &&
           all_of(flags) &&
           all_of(wrapped == V{T{min}}) &&
           all_of(quotient_flags) &&
           all_of(wrapped_quotient == V{T{min}}) &&
           all_of(product_flags) &&
           all_of(wrapped_product == alternating<T, N>(zero, static_cast<basis_type>(1))) &&
           all_of(decremented == S{V{T{min}}}) &&
           !simd::checked_mul(V{T{max}}, three).has_value() &&
           !simd::checked_div(V{T{min}}, minus_one).has_value() &&
           all_of(incremented == a + T{static_cast<basis_type>(1)}) &&
           none_of(a > a) &&
           reduce_count(a < V{}) == N / 16 * 2 + (N % 16 < 2 ? N % 16 : 2) &&
           simd::reduce_min(a) == T{static_cast<basis_type>(-2)} &&
           (N > 16 || simd::reduce(a) == T{static_cast<basis_type>(N * (N - 1) / 2 - 2 * N)}) &&
           static_cast<std::array<basis_type, static_cast<std::size_t>(N)>>(a)[0] == static_cast<basis_type>(-2);
}

template <typename T>
constexpr auto check_widths() -> bool
{
    return check<T, 1>() && check<T, 3>() && check<T, 4>() && check<T, 8>() && check<T, simd::vec<T>::size()>();
}

static_assert(check_widths<i8>());
static_assert(check_widths<i16>());
static_assert(check_widths<i32>());
static_assert(check_widths<i64>());

// The 64-bit magnitude split in a constant expression: min * 1 and -1 * -max fit,
// min * -1, min * min, and 2^32 * 2^31 do not
constexpr auto i64_min {std::numeric_limits<std::int64_t>::min()};
constexpr auto i64_max {std::numeric_limits<std::int64_t>::max()};

static_assert(none_of(simd::overflowing_mul(simd::vec<i64, 2>{i64{i64_min}}, simd::vec<i64, 2>{i64{1}}).second));
static_assert(none_of(simd::overflowing_mul(simd::vec<i64, 2>{i64{-1}}, simd::vec<i64, 2>{i64{-i64_max}}).second));
static_assert(none_of(simd::overflowing_mul(simd::vec<i64, 2>{i64{INT64_C(-0x100000000)}}, simd::vec<i64, 2>{i64{INT64_C(0x80000000)}}).second));
static_assert(all_of(simd::overflowing_mul(simd::vec<i64, 2>{i64{i64_min}}, simd::vec<i64, 2>{i64{-1}}).second));
static_assert(all_of(simd::overflowing_mul(simd::vec<i64, 2>{i64{i64_min}}, simd::vec<i64, 2>{i64{i64_min}}).second));
static_assert(all_of(simd::overflowing_mul(simd::vec<i64, 2>{i64{INT64_C(0x100000000)}}, simd::vec<i64, 2>{i64{INT64_C(0x80000000)}}).second));
static_assert(simd::overflowing_mul(simd::vec<i64, 2>{i64{i64_min}}, simd::vec<i64, 2>{i64{0}}).first[1] == i64{0});

int main()
{
    return 0;
}
