// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// The 64-bit signed lane multiplication has no 128-bit lane to widen into, so each target
// picks one of several forms: the magnitudes through the unsigned 32-bit split (checked
// against 2^63 - 1 or 2^63 by the sign of the product), per-lane 128-bit products, or a
// vector multiply when every operand fits in 32 bits. This checks the overflow mask, the
// wrapped value, the saturated value, and the overflow or underflow classification lane
// by lane against the scalar i64 on the cases that exercise each boundary, and runs every
// form directly, whichever one this target selects.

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

namespace {

constexpr auto i64_max {std::numeric_limits<std::int64_t>::max()};
constexpr auto i64_min {std::numeric_limits<std::int64_t>::min()};

// 0 when the scalar loop does not throw, 1 for std::overflow_error, 2 for std::underflow_error
template <typename F>
auto thrown(F f) -> int
{
    try
    {
        f();
    }
    catch (const std::overflow_error&)
    {
        return 1;
    }
    catch (const std::underflow_error&)
    {
        return 2;
    }

    return 0;
}

// Converts through the unsigned type, so every bit pattern is a valid input
constexpr auto from_bits(const std::uint64_t x) noexcept -> std::int64_t
{
    return static_cast<std::int64_t>(x);
}

template <int N>
void check_pairs(const std::vector<std::pair<std::int64_t, std::int64_t>>& pairs)
{
    using V = simd::vec<i64, N>;
    using S = simd::vec<sat_i64, N>;

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        std::array<i64, static_cast<std::size_t>(N)> lhs {};
        std::array<i64, static_cast<std::size_t>(N)> rhs {};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto& p {pairs[(first + i) % pairs.size()]};
            lhs[i] = i64{p.first};
            rhs[i] = i64{p.second};
        }

        const auto va {simd::unchecked_load<V>(lhs)};
        const auto vb {simd::unchecked_load<V>(rhs)};
        const auto [value, flags] {simd::overflowing_mul(va, vb)};
        const auto saturated {S{va} * S{vb}};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto lane {static_cast<int>(i)};
            const auto [expected, overflowed] {overflowing_mul(lhs[i], rhs[i])};

            BOOST_TEST(flags[lane] == overflowed);
            BOOST_TEST(value[lane] == expected);
            BOOST_TEST(saturated[lane] == saturating_mul(sat_i64{static_cast<std::int64_t>(lhs[i])}, sat_i64{static_cast<std::int64_t>(rhs[i])}));
        }

        // The vector throws what the scalar loop throws first, or nothing
        const auto scalar {thrown([&]
        {
            for (std::size_t i {}; i < lhs.size(); ++i)
            {
                static_cast<void>(lhs[i] * rhs[i]);
            }
        })};

        BOOST_TEST_EQ(thrown([&] { static_cast<void>(va * vb); }), scalar);
        BOOST_TEST_EQ(simd::checked_mul(va, vb).has_value(), scalar == 0);
    }
}

// One multiplication form directly against the scalar overflowing_mul and saturating_mul
template <detail::simd_impl::mul64_form Form, int N>
void check_form(const std::vector<std::pair<std::int64_t, std::int64_t>>& pairs)
{
    using V = simd::vec<i64, N>;
    using access = detail::simd_impl::access;

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        std::array<i64, static_cast<std::size_t>(N)> lhs {};
        std::array<i64, static_cast<std::size_t>(N)> rhs {};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto& p {pairs[(first + i) % pairs.size()]};
            lhs[i] = i64{p.first};
            rhs[i] = i64{p.second};
        }

        const auto va {simd::unchecked_load<V>(lhs)};
        const auto vb {simd::unchecked_load<V>(rhs)};
        const auto lanes {detail::simd_impl::signed_mul64_lanes<Form, std::int64_t, N>(access::data(va), access::data(vb))};

        for (std::size_t i {}; i < lhs.size(); ++i)
        {
            const auto lane {static_cast<int>(i)};
            const auto [expected, overflowed] {overflowing_mul(lhs[i], rhs[i])};

            BOOST_TEST_EQ(lanes.error[lane], overflowed);
            BOOST_TEST_EQ(lanes.value[lane], static_cast<std::int64_t>(expected));

            if (overflowed)
            {
                const auto saturated {saturating_mul(sat_i64{static_cast<std::int64_t>(lhs[i])}, sat_i64{static_cast<std::int64_t>(rhs[i])})};
                BOOST_TEST_EQ(lanes.toward_min[lane], saturated == sat_i64{i64_min});
            }
        }
    }
}

template <int N>
void check_forms(const std::vector<std::pair<std::int64_t, std::int64_t>>& pairs)
{
    using detail::simd_impl::mul64_form;

    check_form<mul64_form::split, N>(pairs);
    check_form<mul64_form::small_or_split, N>(pairs);
    check_form<mul64_form::small_or_scalar, N>(pairs);
    check_form<mul64_form::scalar, N>(pairs);
}

auto make_pairs() -> std::vector<std::pair<std::int64_t, std::int64_t>>
{
    std::vector<std::pair<std::int64_t, std::int64_t>> res;

    // Every combination of interesting high and low halves, with both signs
    constexpr std::array<std::uint64_t, 7> halves {0U, 1U, 2U, 0x7FFFFFFFU, 0x80000000U, 0xFFFFFFFEU, 0xFFFFFFFFU};
    std::vector<std::int64_t> values {i64_min, i64_min + 1, i64_max};
    for (const auto hi : halves)
    {
        for (const auto lo : halves)
        {
            const auto x {(hi << 32U) | lo};
            values.push_back(from_bits(x));
            values.push_back(from_bits(0U - x));
        }
    }

    for (const auto x : values)
    {
        for (const auto y : values)
        {
            res.emplace_back(x, y);
        }
    }

    // Products of exactly min, which fit, against their negations, which do not
    for (int k {}; k < 64; ++k)
    {
        const auto p {from_bits(std::uint64_t{1} << k)};
        const auto q {from_bits(std::uint64_t{1} << (63 - k))};
        const auto neg_q {from_bits(0U - (std::uint64_t{1} << (63 - k)))};

        res.emplace_back(p, neg_q);
        res.emplace_back(neg_q, p);
        res.emplace_back(from_bits(0U - static_cast<std::uint64_t>(p)), q);
        res.emplace_back(p, q);
        res.emplace_back(from_bits(0U - static_cast<std::uint64_t>(p)), neg_q);
    }

    // Exactly at each boundary: x * (max / x) fits and one more step away from zero does not,
    // for both signs of the product; likewise x * (min / x)
    std::mt19937_64 gen {1234U};
    for (int i {}; i < 4000; ++i)
    {
        auto x {from_bits(gen() >> (gen() % 64U))};
        if (x < 2)
        {
            continue;
        }

        if (gen() % 2U == 0U)
        {
            x = -x;
        }

        const auto to_max {i64_max / x};
        const auto to_min {i64_min / x};
        const auto step {x > 0 ? std::int64_t{1} : std::int64_t{-1}};

        res.emplace_back(x, to_max);
        res.emplace_back(x, to_max + step);
        res.emplace_back(to_min, x);
        res.emplace_back(to_min - step, x);
    }

    // Plain random pairs, and small by large
    for (int i {}; i < 2000; ++i)
    {
        res.emplace_back(from_bits(gen()), from_bits(gen()));
        res.emplace_back(from_bits(gen() >> 31U), from_bits(gen() >> 31U) - (INT64_C(1) << 32));
        res.emplace_back(from_bits(gen()) >> 40, from_bits(gen()));
    }

    return res;
}

} // namespace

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
