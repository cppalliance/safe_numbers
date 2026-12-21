// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-25 (S2): the float operators read their operands through a by-value conversion,
// which on 32-bit x86 returns through the x87 register and quiets a signaling NaN in unoptimized
// builds. Finding L12-F2-01; reproducer review/verdicts/L12-F2-01/min.cpp.
// Contract C.FLOAT.SNAN.1: a signaling NaN operand is reported as an invalid operation
// (std::domain_error naming IEEE 754-2008 section 7.2). Passes on 64-bit targets; fails on i686
// with SSE2 math (-m32 -msse2 -mfpmath=sse) at -O0.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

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
    // Signaling NaNs: exponent all ones, quiet bit clear, payload 1; built in constant evaluation
    constexpr f32 snan32 {std::bit_cast<float>(UINT32_C(0x7f800001))};
    constexpr f64 snan64 {std::bit_cast<double>(UINT64_C(0x7ff0000000000001))};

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
