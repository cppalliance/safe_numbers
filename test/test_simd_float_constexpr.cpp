// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec of floating point elements is usable in constant expressions on both backends.
// The constant evaluators reject a result that overflows to infinity, so only finite lanes
// appear here; the lane counts 3, 5, and 7 cover the padded registers of AVX-512.

// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace boost::safe_numbers;

template <typename B>
using bits_t = std::conditional_t<std::is_same_v<B, float>, std::uint32_t, std::uint64_t>;

template <typename T>
constexpr auto bits_of(const T x) -> bits_t<typename T::basis_type>
{
    return std::bit_cast<bits_t<typename T::basis_type>>(static_cast<typename T::basis_type>(x));
}

// 0.5, 1.5, ..., 7.5, then repeating: every sum, product, and quotient below is exact
template <typename T, int N>
constexpr auto ramp() -> simd::vec<T, N>
{
    using basis_type = typename T::basis_type;
    return simd::vec<T, N>{[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) % 8) + static_cast<basis_type>(0.5)}; }};
}

template <typename T, int N>
constexpr auto check() -> bool
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;
    using sat_type = detail::float_basis<basis_type, overflow_policy::saturate>;
    using S = simd::vec<sat_type, N>;

    const auto a {ramp<T, N>()};
    const V two {T{static_cast<basis_type>(2)}};
    const V half {T{static_cast<basis_type>(0.5)}};

    const auto sum {a + two};
    const auto difference {sum - two};
    const auto product {a * two};
    const auto quotient {product / two};

    const auto [checked_sum, sum_flags] {simd::overflowing_add(a, half)};
    const auto [checked_difference, difference_flags] {simd::overflowing_sub(a, half)};
    const auto [checked_product, product_flags] {simd::overflowing_mul(a, half)};
    const auto [checked_quotient, quotient_flags] {simd::overflowing_div(a, half)};

    const S sat_a {a};
    const auto saturated {(sat_a * S{sat_type{static_cast<basis_type>(4)}}) / S{sat_type{static_cast<basis_type>(4)}}};
    const V back {saturated};

    // Signed zeros select by bit pattern, so -0.0 survives min, max, and the reductions
    const V pos_zero {T{static_cast<basis_type>(0)}};
    const V neg_zero {T{-static_cast<basis_type>(0)}};
    const auto neg_zero_bits {std::bit_cast<bits_t<basis_type>>(-static_cast<basis_type>(0))};

    // Lane i of a is i % 8 + 0.5, so the extremes are 0.5 and min(N, 8) - 0.5
    const auto top {T{static_cast<basis_type>(N < 8 ? N : 8) - static_cast<basis_type>(0.5)}};

    return all_of(difference == a) &&
           all_of(quotient == a) &&
           all_of(product == a + a) &&
           all_of(checked_sum == a + half) && none_of(sum_flags) &&
           all_of(checked_difference == a - half) && none_of(difference_flags) &&
           all_of(checked_product * two == a) && none_of(product_flags) &&
           all_of(checked_quotient == product) && none_of(quotient_flags) &&
           all_of(back == a) &&
           none_of(a < a) && all_of(a <= a) && all_of(a >= half) && none_of(a != a) &&
           all_of(simd::min(a, two) <= two) &&
           all_of(simd::max(a, two) >= two) &&
           all_of(simd::clamp(a, half, two) <= two) &&
           all_of(simd::select(a < two, a, two) == simd::min(a, two)) &&
           simd::reduce_min(a) == T{static_cast<basis_type>(0.5)} &&
           simd::reduce_max(a) == top &&
           (N > 8 || simd::reduce(a) == T{static_cast<basis_type>(N * N) / static_cast<basis_type>(2)}) &&
           bits_of(simd::min(neg_zero, pos_zero)[0]) == neg_zero_bits &&
           bits_of(simd::max(neg_zero, pos_zero)[0]) == neg_zero_bits &&
           bits_of(simd::reduce_min(neg_zero)) == neg_zero_bits &&
           bits_of(simd::reduce_max(neg_zero)) == neg_zero_bits &&
           std::bit_cast<bits_t<basis_type>>(static_cast<std::array<basis_type, static_cast<std::size_t>(N)>>(a)[0]) ==
               std::bit_cast<bits_t<basis_type>>(static_cast<basis_type>(0.5));
}

template <typename T>
constexpr auto check_widths() -> bool
{
    return check<T, 1>() && check<T, 3>() && check<T, 4>() && check<T, 5>() && check<T, 7>() &&
           check<T, 8>() && check<T, simd::vec<T>::size()>();
}

static_assert(check_widths<f32>());
static_assert(check_widths<f64>());
static_assert(check_widths<sat_f32>());
static_assert(check_widths<sat_f64>());

int main()
{
    return 0;
}
