// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-25 (S2): the float operators read their operands through a by-value conversion,
// which on 32-bit x86 returns through the x87 register and quiets a signaling NaN in unoptimized
// builds. Finding L12-F2-01; reproducer review/verdicts/L12-F2-01/min.cpp.
// Contract C.FLOAT.SNAN.1: a signaling NaN operand is reported as an invalid operation
// (std::domain_error naming IEEE 754-2008 section 7.2). Passes on 64-bit targets; fails on i686
// with SSE2 math (-m32 -msse2 -mfpmath=sse) at -O0. Skipped under x87 math (FLT_EVAL_METHOD above
// 0, or 32-bit x86 without SSE2 math), where hardware loads quiet a signaling NaN whatever the
// library does.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <bit>
#include <cfloat>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

// True when floating-point math runs on the x87 stack, which quiets a signaling NaN on every load
#if (defined(FLT_EVAL_METHOD) && FLT_EVAL_METHOD > 0) || (defined(__i386__) && !defined(__SSE2_MATH__)) || \
    (defined(_M_IX86) && defined(_M_IX86_FP) && _M_IX86_FP < 2)
inline constexpr bool x87_math {true};
#else
inline constexpr bool x87_math {false};
#endif

// Returns the what() of the std::domain_error f throws, or an empty string
template <typename F>
auto domain_error_text(F f) -> std::string
{
    try
    {
        static_cast<void>(f());
    }
    catch (const std::domain_error& e)
    {
        return e.what();
    }

    return {};
}

int main()
{
    if (x87_math)
    {
        std::cerr << "skipped: floating-point math is x87, which quiets a signaling NaN on load" << std::endl;
        return boost::report_errors();
    }

    // Signaling NaNs: exponent all ones, quiet bit clear, payload 1; built at run time because
    // MSVC x86 quiets a constant float signaling NaN when it emits the constant
    volatile std::uint32_t bits32 {UINT32_C(0x7f800001)};
    volatile std::uint64_t bits64 {UINT64_C(0x7ff0000000000001)};
    const auto b32 {bits32};
    const auto b64 {bits64};
    float raw32 {};
    double raw64 {};
    std::memcpy(&raw32, &b32, sizeof(raw32));
    std::memcpy(&raw64, &b64, sizeof(raw64));
    const f32 snan32 {raw32};
    const f64 snan64 {raw64};

    BOOST_TEST_EQ(domain_error_text([&] { return snan32 + f32{1.0F}; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f32 addition"});
    BOOST_TEST_EQ(domain_error_text([&] { return f64{1.0} * snan64; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f64 multiplication"});

    // The other binary operators read their operands the same way
    BOOST_TEST_EQ(domain_error_text([&] { return f32{1.0F} + snan32; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f32 addition"});
    BOOST_TEST_EQ(domain_error_text([&] { return snan32 - f32{1.0F}; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f32 subtraction"});
    BOOST_TEST_EQ(domain_error_text([&] { return f64{1.0} - snan64; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f64 subtraction"});
    BOOST_TEST_EQ(domain_error_text([&] { return snan32 * f32{2.0F}; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f32 multiplication"});
    BOOST_TEST_EQ(domain_error_text([&] { return snan64 / f64{2.0}; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f64 division"});
    BOOST_TEST_EQ(domain_error_text([&] { return f32{2.0F} / snan32; }),
                  std::string{"Invalid operation (IEEE 754-2008 section 7.2) detected in f32 division"});

    return boost::report_errors();
}
