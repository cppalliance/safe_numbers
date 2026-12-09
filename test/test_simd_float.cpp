// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Differential test of simd::vec of floating point elements against the scalar library.
// For every policy, lane i of a vector operation must equal the scalar operation on lane i,
// and an error must be reported exactly as the scalar loop over i = 0 ... N - 1 reports it:
// the same exception type (overflow, underflow, or domain) and message, or the same
// sequence of user handler calls. Lanes are compared as bit patterns, so -0.0 and +0.0
// differ; every NaN compares alike, because IEEE 754 does not fix the payload of a result.

// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif

// Lanes divide by zero on purpose. MSVC takes the warning state at the end of each generated
// function, so this must precede every include (and the test is built without the pch on msvc).
#ifdef _MSC_VER
#  pragma warning (disable: 4723) // Potential divide by 0
#endif

#include <boost/safe_numbers/simd.hpp>
#include <boost/core/lightweight_test.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;

// x87 evaluates in 80-bit registers (FLT_EVAL_METHOD 2). Copying a value through them quiets a
// signaling NaN, and the scalar types may classify the unrounded 80-bit result, so a sum that
// rounds down to max can be reported as an overflow. Both depend on the scalar code generation
// rather than on the vectors, so those inputs are left out on such targets.
#if defined(FLT_EVAL_METHOD) && FLT_EVAL_METHOD != 0
constexpr bool excess_precision {true};
#else
constexpr bool excess_precision {false};
#endif

// The 32-bit x86 calling conventions return floating point values in x87 registers,
// so a signaling NaN returned by a call that is not inlined comes back quiet
#if defined(_M_IX86) || defined(__i386__)
constexpr bool x87_return {true};
#else
constexpr bool x87_return {false};
#endif

// ------------------------------
// Bit patterns
// ------------------------------

template <typename B>
using bits_t = std::conditional_t<std::is_same_v<B, float>, std::uint32_t, std::uint64_t>;

constexpr auto nan_bits {~std::uint64_t{0}};

// The bit pattern of x, with every NaN mapped to one value
template <typename B>
auto canonical(const B x) -> std::uint64_t
{
    if (std::isnan(x))
    {
        return nan_bits;
    }

    return static_cast<std::uint64_t>(std::bit_cast<bits_t<B>>(x));
}

template <typename T>
auto canonical_element(const T x) -> std::uint64_t
{
    return canonical(static_cast<typename T::basis_type>(x));
}

// ------------------------------
// Handler that records every call
// ------------------------------

struct handler_call
{
    error_kind kind;
    std::uint64_t value;
    std::string message;

    friend auto operator==(const handler_call&, const handler_call&) -> bool = default;
};

inline std::vector<handler_call>& handler_log()
{
    static std::vector<handler_call> log;
    return log;
}

// Logs the call and returns a finite value, so a lane patched by the handler can not be
// mistaken for the raw IEEE 754 result
struct recording_handler
{
    template <typename T>
    auto on_error(const error_kind kind, const T value, const char* msg) const -> T
    {
        handler_log().push_back(handler_call{kind, canonical(value), msg});
        return static_cast<T>(-7.25);
    }
};

// ------------------------------
// Outcome capture
// ------------------------------

struct outcome
{
    int exception {0};
    std::string message;
    std::vector<std::uint64_t> lanes;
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

template <typename T, int N>
auto lanes_of(const simd::vec<T, N>& v) -> std::vector<std::uint64_t>
{
    std::vector<std::uint64_t> res;
    for (int i {}; i < N; ++i)
    {
        res.push_back(canonical_element(v[i]));
    }

    return res;
}

template <typename M>
auto flags_of(const M& m, const int n) -> std::vector<std::uint64_t>
{
    std::vector<std::uint64_t> res;
    for (int i {}; i < n; ++i)
    {
        res.push_back(m[i] ? 1U : 0U);
    }

    return res;
}

// ------------------------------
// Inputs
// ------------------------------

template <typename B>
auto signaling_nan() -> B
{
    return std::bit_cast<B>(std::bit_cast<bits_t<B>>(std::numeric_limits<B>::signaling_NaN()));
}

// Values on both sides of every error boundary: the zeros, the subnormals, the largest
// finite values and their neighbors, the operands whose square or quotient crosses max,
// the infinities, and the NaNs
template <typename B>
auto edge_values() -> std::vector<B>
{
    constexpr auto max {std::numeric_limits<B>::max()};
    constexpr auto inf {std::numeric_limits<B>::infinity()};
    const auto root {std::sqrt(max)};

    std::vector<B> res {static_cast<B>(0), -static_cast<B>(0),
                        std::numeric_limits<B>::denorm_min(), -std::numeric_limits<B>::denorm_min(),
                        std::numeric_limits<B>::min(), -std::numeric_limits<B>::min(),
                        std::numeric_limits<B>::epsilon(),
                        static_cast<B>(0.5), static_cast<B>(-0.5), static_cast<B>(1), static_cast<B>(-1),
                        static_cast<B>(2), static_cast<B>(-2), static_cast<B>(3), static_cast<B>(-3),
                        max / 2, -max / 2, max, -max,
                        std::nextafter(max, static_cast<B>(0)), -std::nextafter(max, static_cast<B>(0)),
                        root, -root, std::nextafter(root, inf), -std::nextafter(root, inf),
                        inf, -inf,
                        std::numeric_limits<B>::quiet_NaN(), -std::numeric_limits<B>::quiet_NaN()};

    if constexpr (std::numeric_limits<B>::has_signaling_NaN && !excess_precision)
    {
        res.push_back(signaling_nan<B>());
    }

    return res;
}

// A random bit pattern, quieted when it is a signaling NaN on an excess precision target
template <typename B>
auto from_bits(const bits_t<B> bits) -> B
{
    if constexpr (excess_precision)
    {
        constexpr auto quiet_bit {static_cast<bits_t<B>>(bits_t<B>{1} << (std::numeric_limits<B>::digits - 2))};
        if (std::isnan(std::bit_cast<B>(bits)))
        {
            return std::bit_cast<B>(static_cast<bits_t<B>>(bits | quiet_bit));
        }
    }

    return std::bit_cast<B>(bits);
}

// True on an excess precision target when the 80-bit result of some operation is beyond max
// but rounds to a finite value
template <typename B>
auto in_rounding_band(const B x, const B y) -> bool
{
    if constexpr (excess_precision)
    {
        const auto lx {static_cast<long double>(x)};
        const auto ly {static_cast<long double>(y)};
        const auto max {static_cast<long double>(std::numeric_limits<B>::max())};

        for (const auto r : {lx + ly, lx - ly, lx * ly, lx / ly})
        {
            const volatile B stored {static_cast<B>(r)};
            if (std::isfinite(r) && std::fabs(r) > max && std::isfinite(static_cast<B>(stored)))
            {
                return true;
            }
        }
    }
    else
    {
        static_cast<void>(x);
        static_cast<void>(y);
    }

    return false;
}

// The edges crossed with themselves, random bit patterns (mostly huge or tiny magnitudes,
// so errors in random lanes), and moderate values that keep whole vectors error free
template <typename B>
auto make_pairs() -> std::vector<std::pair<B, B>>
{
    std::vector<std::pair<B, B>> res;
    const auto add {[&res](const B x, const B y)
    {
        if (!in_rounding_band(x, y))
        {
            res.emplace_back(x, y);
        }
    }};

    const auto edges {edge_values<B>()};
    for (const auto x : edges)
    {
        for (const auto y : edges)
        {
            add(x, y);
        }
    }

    std::mt19937_64 gen {42U};
    std::uniform_int_distribution<bits_t<B>> bits {};
    std::uniform_real_distribution<B> moderate {static_cast<B>(-1000), static_cast<B>(1000)};
    for (int i {}; i < 400; ++i)
    {
        const auto x {from_bits<B>(bits(gen))};
        const auto y {from_bits<B>(bits(gen))};
        add(x, y);

        const auto z {from_bits<B>(bits(gen))};
        add(z, moderate(gen));
    }

    for (int i {}; i < 800; ++i)
    {
        const auto x {moderate(gen)};
        add(x, moderate(gen));
    }

    return res;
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

template <typename T, int N, typename Op>
void check_op(const char* name, const Op op)
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const auto pairs {make_pairs<basis_type>()};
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
            std::vector<std::uint64_t> res;
            for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
            {
                res.push_back(canonical_element(op(lhs[i], rhs[i])));
            }

            return res;
        })};

        const auto vector {capture([&]
        {
            return lanes_of(op(simd::unchecked_load<V>(lhs), simd::unchecked_load<V>(rhs)));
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

template <typename T, int N, typename Op>
void check_overflowing(const char* name, const Op op)
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const auto pairs {make_pairs<basis_type>()};
    int failures {};

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        const auto chunked {chunk<T, N>(pairs, first)};
        const auto& lhs {chunked.first};
        const auto& rhs {chunked.second};

        std::vector<std::uint64_t> scalar;
        std::vector<std::uint64_t> scalar_flags;
        for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
        {
            const auto r {op(lhs[i], rhs[i])};
            scalar.push_back(canonical_element(r.first));
            scalar_flags.push_back(r.second ? 1U : 0U);
        }

        const auto r {op(simd::unchecked_load<V>(lhs), simd::unchecked_load<V>(rhs))};
        const auto ok {lanes_of(r.first) == scalar && flags_of(r.second, N) == scalar_flags};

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

template <typename T, int N>
void test_operators()
{
    check_op<T, N>("add", [](const auto& x, const auto& y) { return x + y; });
    check_op<T, N>("sub", [](const auto& x, const auto& y) { return x - y; });
    check_op<T, N>("mul", [](const auto& x, const auto& y) { return x * y; });
    check_op<T, N>("div", [](const auto& x, const auto& y) { return x / y; });
}

template <typename T, int N>
void test_overflowing()
{
    check_overflowing<T, N>("overflowing_add", [](const auto& x, const auto& y) { return overflowing_add(x, y); });
    check_overflowing<T, N>("overflowing_sub", [](const auto& x, const auto& y) { return overflowing_sub(x, y); });
    check_overflowing<T, N>("overflowing_mul", [](const auto& x, const auto& y) { return overflowing_mul(x, y); });
    check_overflowing<T, N>("overflowing_div", [](const auto& x, const auto& y) { return overflowing_div(x, y); });
}

// Comparison masks, min, max, and clamp lane by lane against the scalar comparisons,
// std::min, std::max, and std::clamp, with NaN and both zeros in every operand position
template <typename T, int N>
void test_ordering()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const auto edges {edge_values<basis_type>()};
    const auto pairs {make_pairs<basis_type>()};

    for (std::size_t first {}; first < pairs.size(); first += static_cast<std::size_t>(N))
    {
        const auto chunked {chunk<T, N>(pairs, first)};
        const auto& lhs {chunked.first};
        const auto& rhs {chunked.second};

        const auto a {simd::unchecked_load<V>(lhs)};
        const auto b {simd::unchecked_load<V>(rhs)};

        const auto eq {a == b};
        const auto ne {a != b};
        const auto lt {a < b};
        const auto le {a <= b};
        const auto gt {a > b};
        const auto ge {a >= b};
        const auto lo {simd::min(a, b)};
        const auto hi {simd::max(a, b)};

        for (int i {}; i < N; ++i)
        {
            const auto x {lhs[static_cast<std::size_t>(i)]};
            const auto y {rhs[static_cast<std::size_t>(i)]};

            BOOST_TEST_EQ(eq[i], x == y);
            BOOST_TEST_EQ(ne[i], x != y);
            BOOST_TEST_EQ(lt[i], x < y);
            BOOST_TEST_EQ(le[i], x <= y);
            BOOST_TEST_EQ(gt[i], x > y);
            BOOST_TEST_EQ(ge[i], x >= y);
            BOOST_TEST_EQ(canonical_element(lo[i]), canonical_element(std::min(x, y)));
            BOOST_TEST_EQ(canonical_element(hi[i]), canonical_element(std::max(x, y)));
        }

        // std::clamp requires ordered bounds: the edges in order, around every lane of a
        for (std::size_t j {}; j + 1U < edges.size(); j += 3U)
        {
            const auto e1 {T{edges[j]}};
            const auto e2 {T{edges[j + 1U]}};
            if (!(e1 <= e2) && !(e2 <= e1))
            {
                continue;
            }

            const auto low {e2 < e1 ? e2 : e1};
            const auto high {e2 < e1 ? e1 : e2};
            const auto clamped {simd::clamp(a, V{low}, V{high})};

            for (int i {}; i < N; ++i)
            {
                BOOST_TEST_EQ(canonical_element(clamped[i]), canonical_element(std::clamp(lhs[static_cast<std::size_t>(i)], low, high)));
            }
        }
    }

    // -0.0 and +0.0 compare equal, so min and max return the first operand. Constant
    // vectors of zeros also pin the libstdc++ 16 select defect, which turned -0.0 into +0.0.
    const V pos_zero {T{static_cast<basis_type>(0)}};
    const V neg_zero {T{-static_cast<basis_type>(0)}};
    const auto neg_zero_bits {canonical(-static_cast<basis_type>(0))};
    BOOST_TEST(all_of(pos_zero == neg_zero));
    BOOST_TEST_EQ(canonical_element(simd::min(neg_zero, pos_zero)[0]), neg_zero_bits);
    BOOST_TEST_EQ(canonical_element(simd::min(pos_zero, neg_zero)[0]), canonical(static_cast<basis_type>(0)));
    BOOST_TEST_EQ(canonical_element(simd::max(neg_zero, pos_zero)[0]), neg_zero_bits);
    BOOST_TEST_EQ(canonical_element(simd::select(pos_zero < neg_zero, pos_zero, neg_zero)[N - 1]), neg_zero_bits);
    BOOST_TEST_EQ(canonical_element(simd::clamp(neg_zero, neg_zero, pos_zero)[0]), neg_zero_bits);
    BOOST_TEST_EQ(canonical_element(simd::reduce_min(neg_zero)), neg_zero_bits);
    BOOST_TEST_EQ(canonical_element(simd::reduce_max(neg_zero)), neg_zero_bits);

    // A NaN lane of v stays NaN under clamp, as with std::clamp
    const V nan {T{std::numeric_limits<basis_type>::quiet_NaN()}};
    BOOST_TEST(all_of(simd::clamp(nan, pos_zero, V{T{static_cast<basis_type>(1)}}) != nan));
    BOOST_TEST_EQ(canonical_element(simd::clamp(nan, pos_zero, V{T{static_cast<basis_type>(1)}})[0]), nan_bits);
}

// reduce folds in lane order with the element's operator+, so it reports an error exactly
// where the scalar loop does. reduce_min and reduce_max require lanes without NaN.
template <typename T, int N>
void test_reductions()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    const V ramp {[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) % 2 == 0 ? static_cast<int>(i) + 1 : -static_cast<int>(i))}; }};

    auto expected {ramp[0]};
    auto lowest {ramp[0]};
    auto highest {ramp[0]};
    for (int i {1}; i < N; ++i)
    {
        expected = expected + ramp[i];
        lowest = std::min(lowest, ramp[i]);
        highest = std::max(highest, ramp[i]);
    }

    BOOST_TEST_EQ(canonical_element(simd::reduce(ramp)), canonical_element(expected));
    BOOST_TEST_EQ(canonical_element(simd::reduce_min(ramp)), canonical_element(lowest));
    BOOST_TEST_EQ(canonical_element(simd::reduce_max(ramp)), canonical_element(highest));
    BOOST_TEST_EQ(canonical_element(simd::reduce(ramp, [](const T x, const T y) { return x * y; })),
                  canonical_element([&]
                  {
                      auto p {ramp[0]};
                      for (int i {1}; i < N; ++i)
                      {
                          p = p * ramp[i];
                      }
                      return p;
                  }()));

    if constexpr (N > 1)
    {
        // The running sum overflows at lane 1 under throw_exception
        const V big {T{std::numeric_limits<basis_type>::max()}};
        if constexpr (std::is_same_v<T, detail::float_basis<basis_type>>)
        {
            BOOST_TEST_THROWS(static_cast<void>(simd::reduce(big)), std::overflow_error);
        }
    }
}

// select, broadcasting, default construction, raw lanes, and conversions between policies
template <typename T, int N>
void test_construction()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;
    using S = simd::vec<detail::float_basis<basis_type, overflow_policy::saturate>, N>;

    const V zero {};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST_EQ(canonical_element(zero[i]), canonical(static_cast<basis_type>(0)));
    }

    const V v {[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i)) + static_cast<basis_type>(0.25)}; }};
    const V w {T{static_cast<basis_type>(-1)}};
    const auto picked {simd::select(v > V{T{static_cast<basis_type>(1)}}, v, w)};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST_EQ(canonical_element(picked[i]), canonical(i > 0 ? static_cast<basis_type>(i) + static_cast<basis_type>(0.25) : static_cast<basis_type>(-1)));
    }

    // select copies the lane bits unchanged, including a signaling NaN (which x87 quiets
    // whenever it copies a value through its registers, as 32-bit x86 does to return one).
    // The NaN is a run time value, since GCC may quiet a constant one while folding.
    if constexpr (std::numeric_limits<basis_type>::has_signaling_NaN && !excess_precision && !x87_return)
    {
        const volatile auto snan_bits {std::bit_cast<bits_t<basis_type>>(signaling_nan<basis_type>())};
        const auto expected {static_cast<bits_t<basis_type>>(snan_bits)};

        std::array<basis_type, static_cast<std::size_t>(N)> raw {};
        raw.fill(std::bit_cast<basis_type>(expected));
        const V snan {raw};
        const auto kept {static_cast<std::array<basis_type, static_cast<std::size_t>(N)>>(simd::select(zero == zero, snan, v))};
        for (const auto lane : kept)
        {
            BOOST_TEST_EQ(std::bit_cast<bits_t<basis_type>>(lane), expected);
        }
    }

    // Broadcasting a T on either side
    BOOST_TEST(all_of((v + T{static_cast<basis_type>(1)}) == (T{static_cast<basis_type>(1)} + v)));
    BOOST_TEST(all_of((v * T{static_cast<basis_type>(2)}) == (v + v)));
    BOOST_TEST(all_of((T{static_cast<basis_type>(0)} - v) < (v - v) || v == zero));
    BOOST_TEST(all_of((v / T{static_cast<basis_type>(2)}) * T{static_cast<basis_type>(2)} == v));

    // Policy conversions copy every lane, even inf and NaN, whatever the policy
    std::array<basis_type, static_cast<std::size_t>(N)> specials {};
    for (std::size_t i {}; i < specials.size(); ++i)
    {
        const std::array<basis_type, 4> values {std::numeric_limits<basis_type>::infinity(), std::numeric_limits<basis_type>::quiet_NaN(),
                                                -std::numeric_limits<basis_type>::max(), static_cast<basis_type>(1.5)};
        specials[i] = values[i % values.size()];
    }

    const V from {specials};
    const S to {from};
    const V back {to};
    BOOST_TEST(lanes_of(to) == lanes_of(from));
    BOOST_TEST(lanes_of(back) == lanes_of(from));

    // Raw lane round trip
    const auto lanes {static_cast<std::array<basis_type, static_cast<std::size_t>(N)>>(from)};
    for (std::size_t i {}; i < lanes.size(); ++i)
    {
        BOOST_TEST_EQ(canonical(lanes[i]), canonical(specials[i]));
    }
}

// Loads and stores of exactly the element type
template <typename T, int N>
void test_load_store()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    std::vector<T> data;
    for (int i {}; i < N + 3; ++i)
    {
        data.push_back(T{static_cast<basis_type>(i) * static_cast<basis_type>(-1.5)});
    }

    const auto v {simd::unchecked_load<V>(data)};
    const auto p {simd::partial_load<V>(data.data(), 2)};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST_EQ(canonical_element(v[i]), canonical_element(data[static_cast<std::size_t>(i)]));
        BOOST_TEST_EQ(canonical_element(p[i]), i < 2 ? canonical_element(data[static_cast<std::size_t>(i)]) : canonical(static_cast<basis_type>(0)));
    }

    std::vector<T> out(data.size(), T{static_cast<basis_type>(9)});
    simd::unchecked_store(v + v, out);
    simd::partial_store(v, out.data() + N, 1);
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST_EQ(canonical_element(out[static_cast<std::size_t>(i)]), canonical_element(data[static_cast<std::size_t>(i)] + data[static_cast<std::size_t>(i)]));
    }

    BOOST_TEST_EQ(canonical_element(out[static_cast<std::size_t>(N)]), canonical_element(data[0]));
    BOOST_TEST_EQ(canonical_element(out[static_cast<std::size_t>(N) + 1U]), canonical(static_cast<basis_type>(9)));
}

// Throwing, deferred, and saturating handling of the same overflow
template <typename B, int N>
void test_policies()
{
    using T = detail::float_basis<B>;
    using S = detail::float_basis<B, overflow_policy::saturate>;
    using V = simd::vec<T, N>;
    using SV = simd::vec<S, N>;

    // Only the last lane overflows
    const V a {[](const auto i) { return T{static_cast<int>(i) == N - 1 ? std::numeric_limits<B>::max() : static_cast<B>(1)}; }};

    BOOST_TEST_THROWS(static_cast<void>(a * T{static_cast<B>(4)}), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>((V{} - a) * T{static_cast<B>(4)}), std::underflow_error);
    BOOST_TEST_THROWS(static_cast<void>(a / V{}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>((a - a) / (a - a)), std::domain_error);

    const auto [product, overflowed] {simd::overflowing_mul(a, V{T{static_cast<B>(4)}})};
    BOOST_TEST_EQ(reduce_count(overflowed), 1);
    BOOST_TEST_EQ(reduce_min_index(overflowed), N - 1);
    BOOST_TEST_EQ(canonical_element(product[N - 1]), canonical(std::numeric_limits<B>::infinity()));

    // The deferred idiom: accumulate the masks and test once
    auto errors {typename V::mask_type{false}};
    auto sum {a};
    for (int step {}; step < 3; ++step)
    {
        const auto next {simd::overflowing_add(sum, a)};
        sum = next.first;
        errors = errors || next.second;
    }

    BOOST_TEST_EQ(reduce_count(errors), 1);

    // sat_f32 and sat_f64 lanes are raw IEEE 754 and never throw
    const SV s {static_cast<std::array<B, static_cast<std::size_t>(N)>>(a)};
    const auto saturated {s * S{static_cast<B>(4)}};
    BOOST_TEST_EQ(canonical_element(saturated[N - 1]), canonical(std::numeric_limits<B>::infinity()));
    BOOST_TEST_EQ(canonical_element((s / SV{})[0]), canonical(std::numeric_limits<B>::infinity()));

    static_assert(noexcept(s + s) && noexcept(s - s) && noexcept(s * s) && noexcept(s / s));
    static_assert(!noexcept(a + a) && !noexcept(a - a) && !noexcept(a * a) && !noexcept(a / a));
    static_assert(noexcept(simd::overflowing_div(a, a)));
}

template <typename B, int N>
void test_width()
{
    using T = detail::float_basis<B>;
    using S = detail::float_basis<B, overflow_policy::saturate>;
    using H = detail::float_basis<B, recording_handler{}>;

    test_operators<T, N>();
    test_operators<S, N>();
    test_operators<H, N>();

    test_overflowing<T, N>();
    test_overflowing<H, N>();

    test_ordering<T, N>();
    test_reductions<T, N>();
    test_reductions<S, N>();
    test_construction<T, N>();
    test_load_store<T, N>();
    test_policies<B, N>();
}

template <typename B>
void test_type()
{
    test_width<B, 1>();
    test_width<B, 3>();
    test_width<B, 4>();
    test_width<B, simd::vec<detail::float_basis<B>>::size()>();
    test_width<B, 8>();
}

int main()
{
    test_type<float>();
    test_type<double>();

    return boost::report_errors();
}
