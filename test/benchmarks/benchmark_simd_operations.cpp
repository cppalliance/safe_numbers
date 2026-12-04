// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Streaming out[i] = a[i] op b[i] over arrays of each unsigned, signed, and floating point
// width, comparing:
//   builtin       the raw scalar loop on the basis type (no checks)
//   std::simd     the raw C++26 vector loop (no checks; std::simd backend only)
//   scalar safe   the scalar safe type loop (one error branch per element)
//   vec           simd::vec with the throwing policy (one error branch per vector)
//   vec sat       simd::vec with saturating lanes (no error branch; raw IEEE 754 for floats)
//   vec ovf       overflowing_* with the masks accumulated and tested once
// The inputs never overflow, so every throwing loop runs its hot path. Report timings
// only from native hardware.

// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif

#include <boost/safe_numbers/simd.hpp>
#include <benchmark/benchmark.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;

namespace {

constexpr std::size_t element_count {4096U};

struct add_op
{
    template <typename T>
    static constexpr auto apply(const T& lhs, const T& rhs) { return lhs + rhs; }

    template <typename T>
    static constexpr auto overflowing(const T& lhs, const T& rhs) { return simd::overflowing_add(lhs, rhs); }

    template <typename T>
    static constexpr auto saturating(const T& lhs, const T& rhs) { return simd::saturating_add(lhs, rhs); }
};

struct sub_op
{
    template <typename T>
    static constexpr auto apply(const T& lhs, const T& rhs) { return lhs - rhs; }

    template <typename T>
    static constexpr auto overflowing(const T& lhs, const T& rhs) { return simd::overflowing_sub(lhs, rhs); }

    template <typename T>
    static constexpr auto saturating(const T& lhs, const T& rhs) { return simd::saturating_sub(lhs, rhs); }
};

struct mul_op
{
    template <typename T>
    static constexpr auto apply(const T& lhs, const T& rhs) { return lhs * rhs; }

    template <typename T>
    static constexpr auto overflowing(const T& lhs, const T& rhs) { return simd::overflowing_mul(lhs, rhs); }

    template <typename T>
    static constexpr auto saturating(const T& lhs, const T& rhs) { return simd::saturating_mul(lhs, rhs); }
};

// Floating point only: the integer vectors have no division row
struct div_op
{
    template <typename T>
    static constexpr auto apply(const T& lhs, const T& rhs) { return lhs / rhs; }

    template <typename T>
    static constexpr auto overflowing(const T& lhs, const T& rhs) { return simd::overflowing_div(lhs, rhs); }
};

// Builtin wrapping arithmetic with promotion handled, for the unchecked baselines
template <typename Op, typename B>
constexpr auto raw_apply(const B lhs, const B rhs) -> B
{
    using wide = std::conditional_t<(sizeof(B) < sizeof(unsigned)), unsigned, B>;
    return static_cast<B>(Op::apply(static_cast<wide>(lhs), static_cast<wide>(rhs)));
}

// Operands that never overflow, for unsigned, signed, and floating point basis types alike:
// positive, lhs >= rhs for subtraction, both below sqrt(max) for multiplication and below
// max / 2 for addition, and never zero for division
template <typename B>
struct inputs
{
    std::vector<B> lhs;
    std::vector<B> rhs;

    inputs()
    {
        std::mt19937_64 gen {42U};
        constexpr auto half_digits {std::numeric_limits<B>::digits / 2};
        const auto limit {static_cast<std::uint64_t>((std::uint64_t{1} << half_digits) - 1U)};
        std::uniform_int_distribution<std::uint64_t> dist {1U, limit};

        for (std::size_t i {}; i < element_count; ++i)
        {
            const auto x {static_cast<B>(dist(gen))};
            const auto y {static_cast<B>(dist(gen))};
            lhs.push_back(x > y ? x : y);
            rhs.push_back(x > y ? y : x);
        }
    }

    static auto get() -> const inputs&
    {
        static const inputs data;
        return data;
    }
};

template <typename T>
auto to_safe(const std::vector<typename T::basis_type>& raw) -> std::vector<T>
{
    std::vector<T> res;
    res.reserve(raw.size());
    for (const auto x : raw)
    {
        res.push_back(T{x});
    }

    return res;
}

template <typename B, typename Op>
void builtin_loop(benchmark::State& state)
{
    const auto& data {inputs<B>::get()};
    std::vector<B> out(element_count);

    for (auto _ : state)
    {
        for (std::size_t i {}; i < element_count; ++i)
        {
            out[i] = raw_apply<Op>(data.lhs[i], data.rhs[i]);
        }

        benchmark::DoNotOptimize(out.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations() * element_count));
}

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD

template <typename B, typename Op>
void std_simd_loop(benchmark::State& state)
{
    using V = std::simd::vec<B>;
    constexpr auto lanes {static_cast<std::size_t>(V::size())};

    const auto& data {inputs<B>::get()};
    std::vector<B> out(element_count);

    for (auto _ : state)
    {
        for (std::size_t i {}; i < element_count; i += lanes)
        {
            const auto a {std::simd::unchecked_load<V>(data.lhs.data() + i, static_cast<std::ptrdiff_t>(lanes))};
            const auto b {std::simd::unchecked_load<V>(data.rhs.data() + i, static_cast<std::ptrdiff_t>(lanes))};
            std::simd::unchecked_store(Op::apply(a, b), out.data() + i, static_cast<std::ptrdiff_t>(lanes));
        }

        benchmark::DoNotOptimize(out.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations() * element_count));
}

#endif

template <typename T, typename Op>
void scalar_safe_loop(benchmark::State& state)
{
    const auto& data {inputs<typename T::basis_type>::get()};
    const auto lhs {to_safe<T>(data.lhs)};
    const auto rhs {to_safe<T>(data.rhs)};
    std::vector<T> out(element_count);

    for (auto _ : state)
    {
        for (std::size_t i {}; i < element_count; ++i)
        {
            out[i] = Op::apply(lhs[i], rhs[i]);
        }

        benchmark::DoNotOptimize(out.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations() * element_count));
}

enum class form
{
    throwing,
    saturating,
    overflowing
};

template <typename T, typename Op, form Form>
void vec_loop(benchmark::State& state)
{
    using V = simd::vec<T>;
    constexpr auto lanes {static_cast<std::size_t>(V::size())};

    const auto& data {inputs<typename T::basis_type>::get()};
    const auto lhs {to_safe<T>(data.lhs)};
    const auto rhs {to_safe<T>(data.rhs)};
    std::vector<T> out(element_count);

    for (auto _ : state)
    {
        auto errors {typename V::mask_type{false}};

        for (std::size_t i {}; i < element_count; i += lanes)
        {
            const auto a {simd::unchecked_load<V>(lhs.begin() + static_cast<std::ptrdiff_t>(i), static_cast<std::ptrdiff_t>(lanes))};
            const auto b {simd::unchecked_load<V>(rhs.begin() + static_cast<std::ptrdiff_t>(i), static_cast<std::ptrdiff_t>(lanes))};
            const auto dest {out.begin() + static_cast<std::ptrdiff_t>(i)};

            if constexpr (Form == form::throwing)
            {
                simd::unchecked_store(Op::apply(a, b), dest, static_cast<std::ptrdiff_t>(lanes));
            }
            else if constexpr (Form == form::saturating)
            {
                simd::unchecked_store(Op::saturating(a, b), dest, static_cast<std::ptrdiff_t>(lanes));
            }
            else
            {
                const auto [value, overflowed] {Op::overflowing(a, b)};
                errors = errors || overflowed;
                simd::unchecked_store(value, dest, static_cast<std::ptrdiff_t>(lanes));
            }
        }

        if (any_of(errors))
        {
            throw std::overflow_error("unexpected overflow in the benchmark inputs"); // LCOV_EXCL_LINE
        }

        benchmark::DoNotOptimize(out.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations() * element_count));
}

} // namespace

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
#  define BOOST_SAFE_NUMBERS_SIMD_BENCH_STD(B, OP) BENCHMARK(std_simd_loop<B, OP>)->Name(#B " " #OP " std::simd");
#else
#  define BOOST_SAFE_NUMBERS_SIMD_BENCH_STD(B, OP)
#endif

#define BOOST_SAFE_NUMBERS_SIMD_BENCH(T, B, OP)                                                          \
BENCHMARK(builtin_loop<B, OP>)->Name(#T " " #OP " builtin");                                              \
BOOST_SAFE_NUMBERS_SIMD_BENCH_STD(B, OP)                                                                  \
BENCHMARK(scalar_safe_loop<T, OP>)->Name(#T " " #OP " scalar safe");                                      \
BENCHMARK(vec_loop<T, OP, form::throwing>)->Name(#T " " #OP " vec");                                      \
BENCHMARK(vec_loop<T, OP, form::saturating>)->Name(#T " " #OP " vec sat");                                \
BENCHMARK(vec_loop<T, OP, form::overflowing>)->Name(#T " " #OP " vec ovf");

BOOST_SAFE_NUMBERS_SIMD_BENCH(u8, std::uint8_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u8, std::uint8_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u8, std::uint8_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u16, std::uint16_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u16, std::uint16_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u16, std::uint16_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u32, std::uint32_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u32, std::uint32_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u32, std::uint32_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u64, std::uint64_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u64, std::uint64_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(u64, std::uint64_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i8, std::int8_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i8, std::int8_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i8, std::int8_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i16, std::int16_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i16, std::int16_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i16, std::int16_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i32, std::int32_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i32, std::int32_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i32, std::int32_t, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i64, std::int64_t, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i64, std::int64_t, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH(i64, std::int64_t, mul_op)

// Floating point elements have no saturating_* functions: their saturating row is the
// sat_f32 or sat_f64 element type, whose lanes are raw IEEE 754 arithmetic
#define BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(T, S, B, OP)                                                  \
BENCHMARK(builtin_loop<B, OP>)->Name(#T " " #OP " builtin");                                              \
BOOST_SAFE_NUMBERS_SIMD_BENCH_STD(B, OP)                                                                  \
BENCHMARK(scalar_safe_loop<T, OP>)->Name(#T " " #OP " scalar safe");                                      \
BENCHMARK(vec_loop<T, OP, form::throwing>)->Name(#T " " #OP " vec");                                      \
BENCHMARK(vec_loop<S, OP, form::throwing>)->Name(#T " " #OP " vec sat");                                  \
BENCHMARK(vec_loop<T, OP, form::overflowing>)->Name(#T " " #OP " vec ovf");

BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f32, sat_f32, float, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f32, sat_f32, float, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f32, sat_f32, float, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f32, sat_f32, float, div_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f64, sat_f64, double, add_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f64, sat_f64, double, sub_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f64, sat_f64, double, mul_op)
BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT(f64, sat_f64, double, div_op)

#undef BOOST_SAFE_NUMBERS_SIMD_BENCH_FLOAT

BENCHMARK_MAIN();
