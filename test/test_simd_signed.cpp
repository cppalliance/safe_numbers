// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Differential test of simd::vec of signed elements against the scalar library. For every
// policy, lane i of a vector operation must equal the scalar operation on lane i, and an
// error must be reported exactly as the scalar loop over i = 0 ... N - 1 reports it: the
// same exception type (overflow, underflow, or domain) and message, or the same sequence
// of user handler calls.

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
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;

// ------------------------------
// Handler that records every call
// ------------------------------

struct handler_call
{
    error_kind kind;
    std::int64_t value;
    std::string message;

    friend auto operator==(const handler_call&, const handler_call&) -> bool = default;
};

inline std::vector<handler_call>& handler_log()
{
    static std::vector<handler_call> log;
    return log;
}

// Logs the call and returns a value that differs from the fallback, so a lane patched
// by the handler can not be mistaken for the wrapped result
struct recording_handler
{
    template <typename T>
    auto on_error(const error_kind kind, const T value, const char* msg) const -> T
    {
        handler_log().push_back(handler_call{kind, static_cast<std::int64_t>(value), msg});
        return static_cast<T>(value ^ static_cast<T>(0x5A));
    }
};

// ------------------------------
// Outcome capture
// ------------------------------

struct outcome
{
    int exception {0};
    std::string message;
    std::vector<std::int64_t> lanes;
    std::vector<handler_call> calls;

    friend auto operator==(const outcome&, const outcome&) -> bool = default;
};

template <typename F>
auto capture(F f) -> outcome
{
    outcome res;
    handler_log().clear();

    try
    {
        res.lanes = f();
    }
    catch (const std::overflow_error& e)
    {
        res.exception = 1;
        res.message = e.what();
    }
    catch (const std::underflow_error& e)
    {
        res.exception = 2;
        res.message = e.what();
    }
    catch (const std::domain_error& e)
    {
        res.exception = 3;
        res.message = e.what();
    }

    res.calls = handler_log();
    return res;
}

template <typename T>
auto raw(const T x) -> std::int64_t
{
    return static_cast<std::int64_t>(static_cast<typename T::basis_type>(x));
}

template <typename T, int N>
auto lanes_of(const simd::vec<T, N>& v) -> std::vector<std::int64_t>
{
    std::vector<std::int64_t> res;
    for (int i {}; i < N; ++i)
    {
        res.push_back(raw(v[i]));
    }

    return res;
}

template <typename M>
auto flags_of(const M& m, const int n) -> std::vector<std::int64_t>
{
    std::vector<std::int64_t> res;
    for (int i {}; i < n; ++i)
    {
        res.push_back(m[i] ? 1 : 0);
    }

    return res;
}

// ------------------------------
// Inputs
// ------------------------------

// Values on both sides of every error boundary: the limits, the divisors 0 and -1,
// powers of two, and the operands whose square crosses the limits
template <typename B>
auto edge_values() -> std::vector<B>
{
    constexpr auto max {std::numeric_limits<B>::max()};
    constexpr auto min {std::numeric_limits<B>::min()};
    constexpr auto digits {std::numeric_limits<B>::digits};

    std::vector<std::int64_t> wide {0, 1, -1, 2, -2, 3, -3, 7, -7};

    wide.push_back(max);
    wide.push_back(max - 1);
    wide.push_back(max / 2);
    wide.push_back(max / 2 + 1);
    wide.push_back(min);
    wide.push_back(min + 1);
    wide.push_back(min + 2);
    wide.push_back(min / 2);
    wide.push_back(min / 2 - 1);

    for (int k {4}; k < digits; k += (digits > 32 ? 3 : 1))
    {
        const auto p {std::int64_t{1} << k};
        for (const auto x : {p - 1, p, p + 1})
        {
            wide.push_back(x);
            wide.push_back(-x);
        }
    }

    // floor(sqrt(2^digits)) and one more: the squares on either side of max and min
    constexpr std::array<std::int64_t, 4> roots {11, 181, 46340, INT64_C(3037000499)};
    const auto root {roots[sizeof(B) == 1U ? 0U : sizeof(B) == 2U ? 1U : sizeof(B) == 4U ? 2U : 3U]};
    for (const auto x : {root, root + 1})
    {
        wide.push_back(x);
        wide.push_back(-x);
    }

    if constexpr (digits == 63)
    {
        // The 32-bit split of the 64-bit multiplication
        for (const auto x : {INT64_C(0xFFFFFFFF), INT64_C(0x100000000), INT64_C(0x100000001), INT64_C(0x7FFFFFFF00000000)})
        {
            wide.push_back(x);
            wide.push_back(-x);
        }
    }

    std::vector<B> res;
    for (const auto x : wide)
    {
        res.push_back(static_cast<B>(x));
    }

    return res;
}

// Exhaustive for i8 at one width, the edges crossed with themselves plus seeded random
// pairs everywhere else
template <typename B, bool Exhaustive = false>
auto make_pairs() -> std::vector<std::pair<B, B>>
{
    std::vector<std::pair<B, B>> res;

    if constexpr (Exhaustive && sizeof(B) == 1U)
    {
        for (int i {-128}; i < 128; ++i)
        {
            for (int j {-128}; j < 128; ++j)
            {
                res.emplace_back(static_cast<B>(i), static_cast<B>(j));
            }
        }
    }
    else
    {
        const auto edges {edge_values<B>()};
        for (const auto x : edges)
        {
            for (const auto y : edges)
            {
                res.emplace_back(x, y);
            }
        }

        std::mt19937_64 gen {42U};
        std::uniform_int_distribution<std::int64_t> dist {std::numeric_limits<B>::min(), std::numeric_limits<B>::max()};
        std::uniform_int_distribution<std::int64_t> small {-3, 3};
        for (int i {}; i < 500; ++i)
        {
            res.emplace_back(static_cast<B>(dist(gen)), static_cast<B>(dist(gen)));
            res.emplace_back(static_cast<B>(dist(gen)), static_cast<B>(small(gen)));
        }
    }

    return res;
}

// The full input set for the primary forms at N = 4, and every seventh pair elsewhere,
// which keeps the run time down while every form and width sees every kind of lane mix
template <typename B, int N, bool Full>
auto pairs_for_width() -> std::vector<std::pair<B, B>>
{
    constexpr auto full {Full && N == 4};
    auto pairs {make_pairs<B, full>()};

    if constexpr (full)
    {
        return pairs;
    }
    else
    {
        std::vector<std::pair<B, B>> res;
        for (std::size_t i {}; i < pairs.size(); i += 7U)
        {
            res.push_back(pairs[i]);
        }

        return res;
    }
}

// Chunks the pairs into vectors of N lanes, wrapping around for the last chunk
template <typename T, int N, typename B>
auto chunk(const std::vector<std::pair<B, B>>& pairs, const std::size_t first)
    -> std::pair<std::array<T, static_cast<std::size_t>(N)>, std::array<T, static_cast<std::size_t>(N)>>
{
    std::array<T, static_cast<std::size_t>(N)> lhs {};
    std::array<T, static_cast<std::size_t>(N)> rhs {};

    for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
    {
        const auto& p {pairs[(first + i) % pairs.size()]};
        lhs[i] = T{p.first};
        rhs[i] = T{p.second};
    }

    return {lhs, rhs};
}

// ------------------------------
// Checks
// ------------------------------

// Compares one pair of vectors with the scalar loop over the same lanes
template <typename V, typename Op, std::size_t N>
auto same_as_scalar(const Op op, const std::array<typename V::value_type, N>& lhs,
                    const std::array<typename V::value_type, N>& rhs) -> bool
{
    const auto scalar {capture([&]
    {
        std::vector<std::int64_t> res;
        for (std::size_t i {}; i < N; ++i)
        {
            res.push_back(raw(op(lhs[i], rhs[i])));
        }

        return res;
    })};

    const auto vector {capture([&]
    {
        return lanes_of(op(simd::unchecked_load<V>(lhs), simd::unchecked_load<V>(rhs)));
    })};

    return scalar == vector;
}

template <typename T, int N, bool Full = false, typename Op>
void check_op(const char* name, const Op op)
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const auto pairs {pairs_for_width<basis_type, N, Full>()};
    int failures {};

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        const auto chunked {chunk<T, N>(pairs, first)};

        if (!BOOST_TEST((same_as_scalar<V>(op, chunked.first, chunked.second))) && ++failures > 5)
        {
            // LCOV_EXCL_START
            BOOST_ERROR(name);
            return;
            // LCOV_EXCL_STOP
        }
    }
}

template <typename T, int N, bool Full = false, typename Op>
void check_overflowing(const char* name, const Op op)
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const auto pairs {pairs_for_width<basis_type, N, Full>()};
    int failures {};

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        // Named references rather than structured bindings, which lambdas can capture
        // only from Clang 16
        const auto chunked {chunk<T, N>(pairs, first)};
        const auto& lhs {chunked.first};
        const auto& rhs {chunked.second};

        const auto scalar {capture([&]
        {
            std::vector<std::int64_t> values;
            std::vector<std::int64_t> flags;
            for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
            {
                const auto r {op(lhs[i], rhs[i])};
                values.push_back(raw(r.first));
                flags.push_back(r.second ? 1 : 0);
            }

            values.insert(values.end(), flags.begin(), flags.end());
            return values;
        })};

        const auto vector {capture([&]
        {
            const auto r {op(simd::unchecked_load<V>(lhs), simd::unchecked_load<V>(rhs))};
            auto values {lanes_of(r.first)};
            const auto flags {flags_of(r.second, N)};
            values.insert(values.end(), flags.begin(), flags.end());
            return values;
        })};

        if (!BOOST_TEST(scalar == vector) && ++failures > 5)
        {
            // LCOV_EXCL_START
            BOOST_ERROR(name);
            return;
            // LCOV_EXCL_STOP
        }
    }
}

template <typename T, int N, bool Full = false, typename Op>
void check_checked(const char* name, const Op op)
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const auto pairs {pairs_for_width<basis_type, N, Full>()};
    int failures {};

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        const auto chunked {chunk<T, N>(pairs, first)};
        const auto& lhs {chunked.first};
        const auto& rhs {chunked.second};

        // nullopt when any lane is nullopt, otherwise every lane
        std::vector<std::int64_t> scalar;
        bool scalar_empty {false};
        for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
        {
            const auto r {op(lhs[i], rhs[i])};
            if (!r.has_value())
            {
                scalar_empty = true;
                break;
            }

            scalar.push_back(raw(*r));
        }

        const auto r {op(simd::unchecked_load<V>(lhs), simd::unchecked_load<V>(rhs))};
        const auto ok {scalar_empty ? !r.has_value() : (r.has_value() && lanes_of(*r) == scalar)};

        if (!BOOST_TEST(ok) && ++failures > 5)
        {
            // LCOV_EXCL_START
            BOOST_ERROR(name);
            return;
            // LCOV_EXCL_STOP
        }
    }
}

// ------------------------------
// Drivers
// ------------------------------

template <typename T, int N, bool Full>
void test_operators()
{
    check_op<T, N, Full>("add", [](const auto& x, const auto& y) { return x + y; });
    check_op<T, N, Full>("sub", [](const auto& x, const auto& y) { return x - y; });
    check_op<T, N, Full>("mul", [](const auto& x, const auto& y) { return x * y; });
    check_op<T, N, Full>("div", [](const auto& x, const auto& y) { return x / y; });
    check_op<T, N, Full>("mod", [](const auto& x, const auto& y) { return x % y; });
}

template <typename T, int N>
void test_free_functions()
{
    check_op<T, N>("saturating_add", [](const auto& x, const auto& y) { return saturating_add(x, y); });
    check_op<T, N>("saturating_sub", [](const auto& x, const auto& y) { return saturating_sub(x, y); });
    check_op<T, N>("saturating_mul", [](const auto& x, const auto& y) { return saturating_mul(x, y); });
    check_op<T, N>("saturating_div", [](const auto& x, const auto& y) { return saturating_div(x, y); });
    check_op<T, N>("saturating_mod", [](const auto& x, const auto& y) { return saturating_mod(x, y); });

    check_overflowing<T, N, true>("overflowing_add", [](const auto& x, const auto& y) { return overflowing_add(x, y); });
    check_overflowing<T, N, true>("overflowing_sub", [](const auto& x, const auto& y) { return overflowing_sub(x, y); });
    check_overflowing<T, N, true>("overflowing_mul", [](const auto& x, const auto& y) { return overflowing_mul(x, y); });
    check_overflowing<T, N, true>("overflowing_div", [](const auto& x, const auto& y) { return overflowing_div(x, y); });
    check_overflowing<T, N, true>("overflowing_mod", [](const auto& x, const auto& y) { return overflowing_mod(x, y); });

    check_checked<T, N>("checked_add", [](const auto& x, const auto& y) { return checked_add(x, y); });
    check_checked<T, N>("checked_sub", [](const auto& x, const auto& y) { return checked_sub(x, y); });
    check_checked<T, N>("checked_mul", [](const auto& x, const auto& y) { return checked_mul(x, y); });
    check_checked<T, N>("checked_div", [](const auto& x, const auto& y) { return checked_div(x, y); });
    check_checked<T, N>("checked_mod", [](const auto& x, const auto& y) { return checked_mod(x, y); });

    // The generic forms route to the same families
    check_op<T, N>("add<throw>", [](const auto& x, const auto& y) { return add<overflow_policy::throw_exception>(x, y); });
    check_op<T, N>("mul<saturate>", [](const auto& x, const auto& y) { return mul<overflow_policy::saturate>(x, y); });
    check_overflowing<T, N>("sub<overflow_tuple>", [](const auto& x, const auto& y) { return sub<overflow_policy::overflow_tuple>(x, y); });
    check_checked<T, N>("div<checked>", [](const auto& x, const auto& y) { return div<overflow_policy::checked>(x, y); });
    check_op<T, N>("mod<saturate>", [](const auto& x, const auto& y) { return mod<overflow_policy::saturate>(x, y); });

    if constexpr (sizeof(typename T::basis_type) < sizeof(std::int64_t))
    {
        check_op<T, N>("widening_add", [](const auto& x, const auto& y) { return widening_add(x, y); });
        check_op<T, N>("widening_mul", [](const auto& x, const auto& y) { return widening_mul(x, y); });
        check_op<T, N>("mul<widen>", [](const auto& x, const auto& y) { return mul<overflow_policy::widen>(x, y); });
    }
}

// min / -1 and min % -1 next to ordinary lanes and zero divisors, in every lane position.
// The cross product rarely puts them in a vector without a zero divisor.
template <typename T, int N>
void test_min_by_minus_one()
{
    using B = typename T::basis_type;
    using V = simd::vec<T, N>;

    constexpr auto min {std::numeric_limits<B>::min()};
    const std::array<std::pair<B, B>, 4> fillers {{{static_cast<B>(7), static_cast<B>(2)},
                                                   {static_cast<B>(-9), static_cast<B>(4)},
                                                   {min, static_cast<B>(1)},
                                                   {static_cast<B>(5), static_cast<B>(0)}}};

    const auto div_op {[](const auto& x, const auto& y) { return x / y; }};
    const auto mod_op {[](const auto& x, const auto& y) { return x % y; }};
    const auto sat_div {[](const auto& x, const auto& y) { return saturating_div(x, y); }};
    const auto sat_mod {[](const auto& x, const auto& y) { return saturating_mod(x, y); }};

    // Lane `special` divides min by -1. Lane `zero` (when it is not `special`) divides by
    // zero, so the error order between the two kinds is pinned in both directions.
    for (int special {}; special < N; ++special)
    {
        for (int zero {-1}; zero < N; ++zero)
        {
            if (zero == special)
            {
                continue;
            }

            std::array<T, static_cast<std::size_t>(N)> lhs {};
            std::array<T, static_cast<std::size_t>(N)> rhs {};
            for (int i {}; i < N; ++i)
            {
                const auto& f {fillers[static_cast<std::size_t>(i) % 3U]};
                auto p {i == special ? std::pair<B, B>{min, static_cast<B>(-1)} : f};
                if (i == zero)
                {
                    p = fillers[3];
                }

                lhs[static_cast<std::size_t>(i)] = T{p.first};
                rhs[static_cast<std::size_t>(i)] = T{p.second};
            }

            BOOST_TEST((same_as_scalar<V>(div_op, lhs, rhs)));
            BOOST_TEST((same_as_scalar<V>(mod_op, lhs, rhs)));
            BOOST_TEST((same_as_scalar<V>(sat_div, lhs, rhs)));
            BOOST_TEST((same_as_scalar<V>(sat_mod, lhs, rhs)));

            const auto a {simd::unchecked_load<V>(lhs)};
            const auto b {simd::unchecked_load<V>(rhs)};

            if (zero < 0)
            {
                // The branch free forms: the wrapped values min and 0, flagged in one lane
                const auto [quotient, div_flags] {simd::overflowing_div(a, b)};
                const auto [remainder, mod_flags] {simd::overflowing_mod(a, b)};
                BOOST_TEST_EQ(reduce_count(div_flags), 1);
                BOOST_TEST_EQ(reduce_min_index(div_flags), special);
                BOOST_TEST_EQ(reduce_count(mod_flags), 1);
                BOOST_TEST(quotient[special] == T{min});
                BOOST_TEST(remainder[special] == T{static_cast<B>(0)});

                for (int i {}; i < N; ++i)
                {
                    if (i != special)
                    {
                        BOOST_TEST(quotient[i] == saturating_div(lhs[static_cast<std::size_t>(i)], rhs[static_cast<std::size_t>(i)]));
                        BOOST_TEST(remainder[i] == saturating_mod(lhs[static_cast<std::size_t>(i)], rhs[static_cast<std::size_t>(i)]));
                    }
                }

                BOOST_TEST(!simd::checked_div(a, b).has_value());
                BOOST_TEST(!simd::checked_mod(a, b).has_value());
            }
            else
            {
                BOOST_TEST_THROWS(static_cast<void>(simd::overflowing_div(a, b)), std::domain_error);
                BOOST_TEST_THROWS(static_cast<void>(simd::overflowing_mod(a, b)), std::domain_error);
            }
        }
    }
}

// Unary minus, increment, and decrement around the limits, compared with the scalar types
template <typename T, int N>
void test_unary()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    constexpr auto max {std::numeric_limits<basis_type>::max()};
    constexpr auto min {std::numeric_limits<basis_type>::min()};
    const std::array<basis_type, 8> values {static_cast<basis_type>(0), static_cast<basis_type>(1), static_cast<basis_type>(-1),
                                            static_cast<basis_type>(max - 1), max, min,
                                            static_cast<basis_type>(min + 1), static_cast<basis_type>(max / 2)};

    for (std::size_t start {}; start < values.size(); ++start)
    {
        std::array<T, static_cast<std::size_t>(N)> lanes {};
        for (std::size_t i {}; i < lanes.size(); ++i)
        {
            lanes[i] = T{values[(start + i) % values.size()]};
        }

        const auto negate {[](const auto& x) { return -x; }};
        const auto pre_inc {[](auto x) { ++x; return x; }};
        const auto post_inc {[](auto x) { static_cast<void>(x++); return x; }};
        const auto pre_dec {[](auto x) { --x; return x; }};
        const auto post_dec {[](auto x) { static_cast<void>(x--); return x; }};
        const auto unary_plus {[](const auto& x) { return +x; }};

        const auto check {[&](const auto op)
        {
            const auto scalar {capture([&]
            {
                std::vector<std::int64_t> res;
                for (const auto lane : lanes)
                {
                    res.push_back(raw(op(lane)));
                }

                return res;
            })};

            const auto vector {capture([&] { return lanes_of(op(simd::unchecked_load<V>(lanes))); })};
            BOOST_TEST(scalar == vector);
        }};

        check(negate);
        check(pre_inc);
        check(post_inc);
        check(pre_dec);
        check(post_dec);
        check(unary_plus);
    }

    // Post increment and decrement return the old vector
    const V start {T{static_cast<basis_type>(-5)}};
    auto v {start};
    BOOST_TEST(all_of(v++ == start));
    BOOST_TEST(all_of(v == V{T{static_cast<basis_type>(-4)}}));
    BOOST_TEST(all_of(v-- == V{T{static_cast<basis_type>(-4)}}));
    BOOST_TEST(all_of(v == start));
}

// Compound assignment and the unary operators leave the operand unchanged when they throw
template <typename T, int N>
void test_strong_guarantee()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const V top {T{std::numeric_limits<basis_type>::max()}};
    auto v {top};

    BOOST_TEST_THROWS(v += V{T{static_cast<basis_type>(1)}}, std::overflow_error);
    BOOST_TEST(all_of(v == top));

    BOOST_TEST_THROWS(++v, std::overflow_error);
    BOOST_TEST(all_of(v == top));

    BOOST_TEST_THROWS(v /= V{}, std::domain_error);
    BOOST_TEST(all_of(v == top));

    const V bottom {T{std::numeric_limits<basis_type>::min()}};
    auto w {bottom};

    BOOST_TEST_THROWS(w -= T{static_cast<basis_type>(1)}, std::underflow_error);
    BOOST_TEST(all_of(w == bottom));

    BOOST_TEST_THROWS(--w, std::underflow_error);
    BOOST_TEST(all_of(w == bottom));

    BOOST_TEST_THROWS(w *= T{static_cast<basis_type>(2)}, std::underflow_error);
    BOOST_TEST(all_of(w == bottom));

    BOOST_TEST_THROWS(w /= T{static_cast<basis_type>(-1)}, std::overflow_error);
    BOOST_TEST(all_of(w == bottom));

    BOOST_TEST_THROWS(w %= T{static_cast<basis_type>(-1)}, std::overflow_error);
    BOOST_TEST(all_of(w == bottom));

    BOOST_TEST_THROWS(static_cast<void>(-w), std::domain_error);

    // Successful compound assignment, including the broadcast forms
    auto x {V{T{static_cast<basis_type>(6)}}};
    x -= T{static_cast<basis_type>(10)};
    x *= V{T{static_cast<basis_type>(3)}};
    x %= T{static_cast<basis_type>(5)};
    x += T{static_cast<basis_type>(-1)};
    x /= T{static_cast<basis_type>(-3)};
    BOOST_TEST(all_of(x == V{T{static_cast<basis_type>(1)}}));
    BOOST_TEST(all_of(-x == T{static_cast<basis_type>(-1)}));
}

// Narrowing conversions throw std::domain_error for an out of range lane, whatever the policy
template <typename From, typename To, int N>
void test_conversion()
{
    using from_basis = typename From::basis_type;
    using to_basis = typename To::basis_type;

    const auto pairs {make_pairs<from_basis>()};
    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        const auto lanes {chunk<From, N>(pairs, first).first};

        const auto scalar {capture([&]
        {
            std::vector<std::int64_t> res;
            for (const auto lane : lanes)
            {
                res.push_back(raw(To{static_cast<to_basis>(lane)}));
            }

            return res;
        })};

        const auto vector {capture([&] { return lanes_of(simd::vec<To, N>{simd::unchecked_load<simd::vec<From, N>>(lanes)}); })};
        BOOST_TEST(scalar == vector);
    }
}

// Selection, ordering, and reductions follow the signed order
template <typename T, int N>
void test_ordering()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    constexpr auto min {std::numeric_limits<basis_type>::min()};
    const V v {[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) % 2 == 0 ? -static_cast<int>(i) - 1 : static_cast<int>(i))}; }};
    const V lowest {T{min}};

    BOOST_TEST(all_of(lowest <= v));
    BOOST_TEST(none_of(v < lowest));
    BOOST_TEST(reduce_min(v) == T{static_cast<basis_type>(-((N - 1) / 2 * 2) - 1)});
    BOOST_TEST(reduce_max(v) == (N > 1 ? T{static_cast<basis_type>(N % 2 == 0 ? N - 1 : N - 2)} : T{static_cast<basis_type>(-1)}));
    BOOST_TEST(all_of(simd::min(v, V{}) <= V{}));
    BOOST_TEST(all_of(simd::max(v, V{}) >= V{}));
    BOOST_TEST(all_of(simd::clamp(v, V{T{static_cast<basis_type>(-1)}}, V{T{static_cast<basis_type>(1)}}) >= T{static_cast<basis_type>(-1)}));
    BOOST_TEST(all_of(simd::select(v < V{}, -v, v) >= V{}));
    BOOST_TEST(simd::reduce(V{T{static_cast<basis_type>(-1)}}) == T{static_cast<basis_type>(-N)});
}

template <typename B, int N>
void test_width()
{
    using T = detail::signed_integer_basis<B>;
    using S = detail::signed_integer_basis<B, overflow_policy::saturate>;
    using H = detail::signed_integer_basis<B, recording_handler{}>;

    // The exhaustive i8 set runs on the forms that do not throw, where it is cheap; they
    // share the error masks with the throwing forms
    test_operators<T, N, false>();
    test_operators<S, N, true>();
    test_operators<H, N, false>();

    test_free_functions<T, N>();

    test_min_by_minus_one<T, N>();
    test_min_by_minus_one<S, N>();
    test_min_by_minus_one<H, N>();

    test_unary<T, N>();
    test_unary<S, N>();
    test_unary<H, N>();

    test_strong_guarantee<T, N>();
    test_ordering<T, N>();
}

template <typename B>
void test_type()
{
    test_width<B, 1>();
    test_width<B, 3>();
    test_width<B, 4>();
    test_width<B, simd::vec<detail::signed_integer_basis<B>>::size()>();
    test_width<B, 8>();
}

int main()
{
    test_type<std::int8_t>();
    test_type<std::int16_t>();
    test_type<std::int32_t>();
    test_type<std::int64_t>();

    test_conversion<i16, i8, 4>();
    test_conversion<i32, i8, 3>();
    test_conversion<i32, i16, 8>();
    test_conversion<i64, i8, 4>();
    test_conversion<i64, i16, 4>();
    test_conversion<i64, i32, 3>();
    test_conversion<i8, i64, 4>();
    test_conversion<i16, i32, 4>();
    test_conversion<i32, sat_i32, 4>();
    test_conversion<sat_i64, i16, 4>();

    return boost::report_errors();
}
