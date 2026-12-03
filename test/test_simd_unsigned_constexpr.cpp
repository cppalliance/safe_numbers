// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// simd::vec arithmetic and comparisons are usable in constant expressions on both backends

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

template <typename T, int N>
constexpr auto ramp() -> simd::vec<T, N>
{
    using basis_type = typename T::basis_type;
    // 1, 2, ..., 16, then repeating, so every lane fits u8 at the native AVX-512 width
    return simd::vec<T, N>{[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) % 16 + 1)}; }};
}

template <typename T, int N>
constexpr auto check() -> bool
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;
    using S = simd::vec<detail::unsigned_integer_basis<basis_type, overflow_policy::saturate>, N>;

    constexpr auto max {std::numeric_limits<basis_type>::max()};
    const auto a {ramp<T, N>()};
    const V two {T{static_cast<basis_type>(2U)}};

    const auto sum {a + two};
    const auto difference {sum - two};
    const auto product {a * two};
    const auto quotient {product / two};
    const auto remainder {a % two};
    const auto shifted {(a << T{static_cast<basis_type>(1U)}) >> T{static_cast<basis_type>(1U)}};

    // Saturation is a defined value, so it stays a constant expression
    const auto saturated {S{V{T{max}}} + S{two}};

    const auto [wrapped, flags] {simd::overflowing_add(V{T{max}}, two)};

    auto incremented {a};
    ++incremented;

    return all_of(difference == a) &&
           all_of(quotient == a) &&
           all_of(shifted == a) &&
           all_of(remainder < two) &&
           all_of(saturated == S{V{T{max}}}) &&
           all_of(flags) &&
           all_of(wrapped == V{T{static_cast<basis_type>(1U)}}) &&
           !simd::checked_mul(V{T{max}}, two).has_value() &&
           all_of(incremented == a + T{static_cast<basis_type>(1U)}) &&
           none_of(a > a) &&
           reduce_count(a == T{static_cast<basis_type>(1U)}) == (N + 15) / 16 &&
           (N > 16 || simd::reduce(a) == T{static_cast<basis_type>(N * (N + 1) / 2)}) &&
           simd::reduce_max(a) == T{static_cast<basis_type>(N < 16 ? N : 16)} &&
           static_cast<std::array<basis_type, static_cast<std::size_t>(N)>>(a)[0] == 1U;
}

template <typename T>
constexpr auto check_widths() -> bool
{
    return check<T, 1>() && check<T, 3>() && check<T, 4>() && check<T, 8>() && check<T, simd::vec<T>::size()>();
}

static_assert(check_widths<u8>());
static_assert(check_widths<u16>());
static_assert(check_widths<u32>());
static_assert(check_widths<u64>());

// The 64-bit split multiplication in a constant expression
static_assert(none_of(simd::overflowing_mul(simd::vec<u64, 2>{u64{UINT64_C(0xFFFFFFFF)}}, simd::vec<u64, 2>{u64{UINT64_C(0x100000001)}}).second));
static_assert(all_of(simd::overflowing_mul(simd::vec<u64, 2>{u64{UINT64_C(0x100000000)}}, simd::vec<u64, 2>{u64{UINT64_C(0x100000000)}}).second));

int main()
{
    return 0;
}
