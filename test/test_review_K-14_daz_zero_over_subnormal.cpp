// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-14 (S1): with DAZ set, the division classifier reached BOOST_SAFE_NUMBERS_UNREACHABLE
// for inputs that is_true_zero does not see as zero. Finding L12-F1-02; reproducer
// review/verdicts/L12-F1-02/min.cpp (run-icpx.sh).
// Contract (verification.adoc:111, C.FLOAT.DIV): with DAZ set, 0 / subnormal and
// subnormal / subnormal produce a NaN quotient, which is an invalid operation reported as
// std::domain_error; no input reaches undefined behavior. The same holds for the product of a
// subnormal and an infinity. Reproduced with icpx, and on every compiler once K-24 made
// is_true_zero a bit test.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/config.hpp>
#include <bit>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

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

// Runs f with DAZ set and returns the what() of the std::domain_error it throws, or an empty string
template <typename F>
auto domain_text_with_daz(F f) -> std::string
{
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    std::string result {};

    try
    {
        static_cast<void>(f());
    }
    catch (const std::domain_error& e)
    {
        result = e.what();
    }
    catch (...)
    {
    }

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
    volatile double d_zero {0.0};
    volatile double d_tiny {std::numeric_limits<double>::denorm_min()};
    volatile float f_zero {0.0F};
    volatile float f_tiny {std::numeric_limits<float>::denorm_min()};

    BOOST_TEST_EQ(outcome_with_daz([&] { return f64{d_zero} / f64{d_tiny}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f64{d_tiny} / f64{d_tiny}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f32{f_zero} / f32{f_tiny}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f32{f_tiny} / f32{f_tiny}; }), 3);

    // A subnormal dividend over zero is 0 / 0 to DAZ hardware (a NaN), not a division by zero
    volatile double d_neg_zero {-0.0};
    volatile float f_neg_zero {-0.0F};
    const std::string invalid64 {"Invalid operation (IEEE 754-2008 section 7.2) detected in f64 division"};
    const std::string invalid32 {"Invalid operation (IEEE 754-2008 section 7.2) detected in f32 division"};

    BOOST_TEST_EQ(domain_text_with_daz([&] { return f64{d_tiny} / f64{d_zero}; }), invalid64);
    BOOST_TEST_EQ(domain_text_with_daz([&] { return f64{-d_tiny} / f64{d_zero}; }), invalid64);
    BOOST_TEST_EQ(domain_text_with_daz([&] { return f64{d_tiny} / f64{d_neg_zero}; }), invalid64);
    BOOST_TEST_EQ(domain_text_with_daz([&] { return f32{f_tiny} / f32{f_zero}; }), invalid32);
    BOOST_TEST_EQ(domain_text_with_daz([&] { return f32{-f_tiny} / f32{f_zero}; }), invalid32);
    BOOST_TEST_EQ(domain_text_with_daz([&] { return f32{f_tiny} / f32{f_neg_zero}; }), invalid32);

    // A normal dividend over zero is still a division by zero
    BOOST_TEST_EQ(domain_text_with_daz([&] { return f64{d_one} / f64{d_zero}; }),
                  std::string{"Division by zero detected in f64 division"});

    // A subnormal times an infinity is 0 * inf for DAZ hardware, also an invalid operation
    volatile double d_inf {std::numeric_limits<double>::infinity()};
    volatile float f_inf {std::numeric_limits<float>::infinity()};

    BOOST_TEST_EQ(outcome_with_daz([&] { return f64{d_tiny} * f64{d_inf}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f64{d_inf} * f64{-d_tiny}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f32{f_tiny} * f32{f_inf}; }), 3);
    BOOST_TEST_EQ(outcome_with_daz([&] { return f32{f_inf} * f32{-f_tiny}; }), 3);

    return boost::report_errors();
}
