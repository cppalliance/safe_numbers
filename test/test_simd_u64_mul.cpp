// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// The 64-bit lane multiplication has no 128-bit lane to widen into, so each target picks
// one of several forms: the 32-bit split, per-lane 128-bit products, or a vector multiply
// when every operand fits in 32 bits. This checks the overflow mask lane by lane against
// the scalar overflowing_mul on the cases that exercise each form, and runs every form
// directly, whichever one this target selects.

// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif

#include <boost/safe_numbers/simd.hpp>
#include <boost/core/lightweight_test.hpp>

#include <array>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;

template <int N>
void check_pairs(const std::vector<std::pair<std::uint64_t, std::uint64_t>>& pairs)
{
    using V = simd::vec<u64, N>;
    using S = simd::vec<sat_u64, N>;

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        std::array<u64, static_cast<std::size_t>(N)> lhs {};
        std::array<u64, static_cast<std::size_t>(N)> rhs {};
        bool any_overflow {false};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto& p {pairs[(first + i) % pairs.size()]};
            lhs[i] = u64{p.first};
            rhs[i] = u64{p.second};
        }

        const auto va {simd::unchecked_load<V>(lhs)};
        const auto vb {simd::unchecked_load<V>(rhs)};
        const auto [value, flags] {simd::overflowing_mul(va, vb)};
        const auto saturated {S{va} * S{vb}};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto lane {static_cast<int>(i)};
            const auto [expected, overflowed] {overflowing_mul(lhs[i], rhs[i])};
            any_overflow = any_overflow || overflowed;

            BOOST_TEST(flags[lane] == overflowed);
            BOOST_TEST(value[lane] == expected);
            BOOST_TEST(saturated[lane] == saturating_mul(sat_u64{static_cast<std::uint64_t>(lhs[i])}, sat_u64{static_cast<std::uint64_t>(rhs[i])}));
        }

        if (any_overflow)
        {
            BOOST_TEST_THROWS(static_cast<void>(va * vb), std::overflow_error);
            BOOST_TEST(!simd::checked_mul(va, vb).has_value());
        }
        else
        {
            BOOST_TEST(all_of((va * vb) == value));
            BOOST_TEST(simd::checked_mul(va, vb).has_value());
        }
    }
}

// One multiplication form directly against the scalar overflowing_mul
template <detail::simd_impl::mul64_form Form, int N>
void check_form(const std::vector<std::pair<std::uint64_t, std::uint64_t>>& pairs)
{
    using V = simd::vec<u64, N>;
    using access = detail::simd_impl::access;

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        std::array<u64, static_cast<std::size_t>(N)> lhs {};
        std::array<u64, static_cast<std::size_t>(N)> rhs {};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto& p {pairs[(first + i) % pairs.size()]};
            lhs[i] = u64{p.first};
            rhs[i] = u64{p.second};
        }

        const auto va {simd::unchecked_load<V>(lhs)};
        const auto vb {simd::unchecked_load<V>(rhs)};
        const auto lanes {detail::simd_impl::mul64_lanes<Form, std::uint64_t, N>(access::data(va), access::data(vb))};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto lane {static_cast<int>(i)};
            const auto [expected, overflowed] {overflowing_mul(lhs[i], rhs[i])};

            BOOST_TEST_EQ(lanes.error[lane], overflowed);
            BOOST_TEST_EQ(lanes.value[lane], static_cast<std::uint64_t>(expected));
        }
    }
}

template <int N>
void check_forms(const std::vector<std::pair<std::uint64_t, std::uint64_t>>& pairs)
{
    using detail::simd_impl::mul64_form;

    check_form<mul64_form::split, N>(pairs);
    check_form<mul64_form::small_or_split, N>(pairs);
    check_form<mul64_form::small_or_scalar, N>(pairs);
    check_form<mul64_form::scalar, N>(pairs);
}

auto make_pairs() -> std::vector<std::pair<std::uint64_t, std::uint64_t>>
{
    std::vector<std::pair<std::uint64_t, std::uint64_t>> res;

    // Every combination of interesting high and low halves
    constexpr std::array<std::uint64_t, 7> halves {0U, 1U, 2U, 0x7FFFFFFFU, 0x80000000U, 0xFFFFFFFEU, 0xFFFFFFFFU};
    std::vector<std::uint64_t> values;
    for (const auto hi : halves)
    {
        for (const auto lo : halves)
        {
            values.push_back((hi << 32U) | lo);
        }
    }

    for (const auto x : values)
    {
        for (const auto y : values)
        {
            res.emplace_back(x, y);
        }
    }

    // Exactly at the boundary: x * (max / x) fits and x * (max / x + 1) does not.
    // These reach the final carry term of the split.
    constexpr auto max {std::numeric_limits<std::uint64_t>::max()};
    std::mt19937_64 gen {1234U};
    for (int i {}; i < 4000; ++i)
    {
        const auto x {gen() >> (gen() % 64U)};
        if (x < 2U)
        {
            continue;
        }

        const auto y {max / x};
        res.emplace_back(x, y);
        res.emplace_back(y + 1U, x);
    }

    // Both high halves zero but the cross term overflows, and plain random pairs
    for (int i {}; i < 2000; ++i)
    {
        res.emplace_back(gen() & 0xFFFFFFFFU, gen());
        res.emplace_back(gen(), gen() >> 31U);
        res.emplace_back(gen(), gen());
    }

    return res;
}

int main()
{
    const auto pairs {make_pairs()};

    check_pairs<1>(pairs);
    check_pairs<2>(pairs);
    check_pairs<3>(pairs);
    check_pairs<4>(pairs);
    check_pairs<8>(pairs);

    check_forms<1>(pairs);
    check_forms<2>(pairs);
    check_forms<3>(pairs);
    check_forms<4>(pairs);
    check_forms<8>(pairs);

    return boost::report_errors();
}
