// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-24 (S2): is_true_zero compares with 0.0, so with DAZ set a subnormal divisor is
// classified as a zero divisor. Finding L12-F1-01; reproducer review/verdicts/L12-F1-01/min.cpp.
// Contract C.FLOAT.DIV (verification.adoc:111, Q-03): with DAZ set, finite nonzero / subnormal is
// reported as overflow (+inf) or underflow (-inf), not as a division by zero. Skipped where no
// DAZ-only mode exists.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/config.hpp>
#include <bit>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

#if !defined(__aarch64__) && (defined(__x86_64__) || defined(__SSE2__) || defined(_M_X64))
#  include <xmmintrin.h>
#endif

using namespace boost::safe_numbers;

// The tests for a control bit are constant on a target that has none
#ifdef _MSC_VER
#  pragma warning(disable : 4127)
#endif

namespace {

// Denormals-are-zero for inputs only: aarch64 FPCR.FIZ (FEAT_AFP), x86 MXCSR.DAZ
#if defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
auto get_ctl() -> std::uint64_t
{
    std::uint64_t v {};
    __asm__ volatile("mrs %0, fpcr" : "=r"(v) : : "memory");
    return v;
}

void set_ctl(const std::uint64_t v)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(v) : "memory");
}

constexpr std::uint64_t daz_bit {std::uint64_t{1} << 0U};
constexpr std::uint64_t ftz_bit {std::uint64_t{1} << 24U};
#elif defined(__x86_64__) || defined(__SSE2__) || defined(_M_X64)
auto get_ctl() -> std::uint64_t
{
    return static_cast<std::uint64_t>(_mm_getcsr());
}

void set_ctl(const std::uint64_t v)
{
    _mm_setcsr(static_cast<unsigned>(v));
}

constexpr std::uint64_t daz_bit {std::uint64_t{1} << 6U};
constexpr std::uint64_t ftz_bit {std::uint64_t{1} << 15U};
#else
auto get_ctl() -> std::uint64_t
{
    return 0U;
}

void set_ctl(const std::uint64_t)
{
}

constexpr std::uint64_t daz_bit {0U};
constexpr std::uint64_t ftz_bit {0U};
#endif

// Multiplies out of line, so the operation stays between the control word writes
BOOST_NOINLINE auto mul(const volatile double* a, const volatile double* b) -> double
{
    return *a * *b;
}

// True when DAZ-only mode can be set: a subnormal input reads as zero, a subnormal result is kept
auto daz_only_available() -> bool
{
    if (daz_bit == 0U)
    {
        return false;
    }

    volatile double tiny {std::numeric_limits<double>::denorm_min()};
    volatile double dmin {std::numeric_limits<double>::min()};
    volatile double two {2.0};
    volatile double half {0.5};
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    const auto now {get_ctl()};
    const double flushed {mul(&tiny, &two)};
    const double kept {mul(&dmin, &half)};
    set_ctl(saved);

    return (now & daz_bit) != 0U && (now & ftz_bit) == 0U &&
           std::bit_cast<std::uint64_t>(flushed) == 0U &&
           std::bit_cast<std::uint64_t>(kept) == UINT64_C(0x0008000000000000);
}

// Runs f with DAZ set and restores the control word; returns 1 for overflow_error, 2 for
// underflow_error, 3 for domain_error, 4 for another exception and 0 when a value came back
template <typename F>
auto outcome_with_daz(F f) -> int
{
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    auto result {0};

    try
    {
        static_cast<void>(f());
    }
    catch (const std::overflow_error&)
    {
        result = 1;
    }
    catch (const std::underflow_error&)
    {
        result = 2;
    }
    catch (const std::domain_error&)
    {
        result = 3;
    }
    catch (...)
    {
        result = 4;
    }

    set_ctl(saved);
    return result;
}

// Runs f with DAZ set and returns its int result
template <typename F>
auto class_with_daz(F f) -> int
{
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    const auto result {f()};
    set_ctl(saved);
    return result;
}

} // namespace

int main()
{
    if (!daz_only_available())
    {
        std::cerr << "skipped: no DAZ-only floating-point mode on this target" << std::endl;
        return boost::report_errors();
    }

    std::cerr << "DAZ-only mode active: reads back set, subnormal input reads as zero" << std::endl;

    volatile double d_one {1.0};
    volatile double d_tiny {std::numeric_limits<double>::denorm_min()};
    volatile float f_one {1.0F};
    volatile float f_tiny {std::numeric_limits<float>::denorm_min()};

    BOOST_TEST_EQ(outcome_with_daz([&] { return f64{d_one} / f64{d_tiny}; }), 1);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f64{-d_one} / f64{d_tiny}; }), 2);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f32{f_one} / f32{f_tiny}; }), 1);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f32{-f_one} / f32{f_tiny}; }), 2);

    // The classification functions share the true-zero test: a DAZ subnormal is not zero
    BOOST_TEST_EQ(class_with_daz([&] { return fpclassify(f64{d_tiny}); }), FP_SUBNORMAL);
    BOOST_TEST_EQ(class_with_daz([&] { return fpclassify(f32{f_tiny}); }), FP_SUBNORMAL);
    BOOST_TEST_EQ(class_with_daz([&] { return fpclassify(f64{-d_tiny}); }), FP_SUBNORMAL);
    BOOST_TEST_EQ(class_with_daz([&] { return static_cast<int>(isnormal(f64{d_tiny})); }), 0);
    BOOST_TEST_EQ(class_with_daz([&] { return static_cast<int>(isnormal(f64{d_one})); }), 1);
    BOOST_TEST_EQ(class_with_daz([&] { return fpclassify(f64{0.0}); }), FP_ZERO);
    BOOST_TEST_EQ(class_with_daz([&] { return static_cast<int>(static_cast<std::int32_t>(ilogb(f64{d_tiny}))); }), -1074);
    BOOST_TEST_EQ(class_with_daz([&] { return static_cast<int>(static_cast<std::int32_t>(ilogb(f32{f_tiny}))); }), -149);

    volatile double d_large_sub {0x0.fffffffffffffp-1022};
    volatile float f_large_sub {-0x0.fffffep-126F};
    BOOST_TEST_EQ(class_with_daz([&] { return static_cast<int>(static_cast<std::int32_t>(ilogb(f64{d_large_sub}))); }), -1023);
    BOOST_TEST_EQ(class_with_daz([&] { return static_cast<int>(static_cast<std::int32_t>(ilogb(f32{f_large_sub}))); }), -127);

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    // A domain check next to a bound that is zero or subnormal sees the value of a subnormal
    using from_zero = bounded_float<0.0, 100.0>;
    using to_zero = bounded_float<-100.0F, 0.0F>;
    using from_tiny = bounded_float<std::numeric_limits<double>::denorm_min(), 1.0>;

    BOOST_TEST_EQ(outcome_with_daz([&] { return from_zero{f64{-d_tiny}}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return from_zero{f64{d_tiny}}; }), 0);
    BOOST_TEST_EQ(outcome_with_daz([&] { return from_zero{f64{-0.0}}; }), 0);
    BOOST_TEST_EQ(outcome_with_daz([&] { return to_zero{f32{f_tiny}}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return to_zero{f32{-f_tiny}}; }), 0);
    BOOST_TEST_EQ(outcome_with_daz([&] { return from_tiny{f64{0.0}}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return from_tiny{f64{d_tiny}}; }), 0);
#endif

    return boost::report_errors();
}
