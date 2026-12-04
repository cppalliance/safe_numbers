// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// tag::exclude[]
// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif
// end::exclude[]

#include <boost/safe_numbers/simd.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <array>
#include <iostream>
#include <stdexcept>

int main()
{
    using namespace boost::safe_numbers;
    using vec4 = simd::vec<f32, 4>;

    // Sensor readings and the gains to apply to them
    const std::array<f32, 4> readings {f32{1.5f}, f32{-2.25f}, f32{3.0e38f}, f32{8.0f}};
    const std::array<f32, 4> gains {f32{2.0f}, f32{4.0f}, f32{10.0f}, f32{0.5f}};

    const auto r {simd::unchecked_load<vec4>(readings)};
    const auto g {simd::unchecked_load<vec4>(gains)};

    // Lane 2 overflows to infinity, so the vector throws exactly what the scalar f32 throws
    try
    {
        const auto scaled {r * g};
        static_cast<void>(scaled);
    }
    catch (const std::overflow_error& e)
    {
        std::cout << "Error: " << e.what() << '\n';
    }

    // overflowing_mul returns the raw IEEE 754 lanes and a mask of the lanes that are not finite
    const auto [raw, failed] {simd::overflowing_mul(r, g)};
    for (int i {}; i < vec4::size(); ++i)
    {
        std::cout << "lane " << i << ": " << raw[i] << (failed[i] ? " (not finite)" : "") << '\n';
    }

    // Division by a zero lane is reported as such, as for the scalar types
    const vec4 divisors {[](const auto i) { return f32{static_cast<float>(static_cast<int>(i))}; }};
    try
    {
        const auto quotients {r / divisors};
        static_cast<void>(quotients);
    }
    catch (const std::domain_error& e)
    {
        std::cout << "Error: " << e.what() << '\n';
    }

    // sat_f32 lanes are raw IEEE 754 arithmetic: no checks and no exceptions
    using sat_vec4 = simd::vec<sat_f32, 4>;
    const auto ieee {sat_vec4{r} / sat_vec4{divisors}};
    std::cout << "saturated:";
    for (int i {}; i < sat_vec4::size(); ++i)
    {
        std::cout << ' ' << ieee[i];
    }
    std::cout << '\n';

    // Lane algorithms follow std::min, std::max, and std::clamp lane by lane
    const auto limited {simd::clamp(r, vec4{f32{-1.0f}}, vec4{f32{1.0f}})};
    std::cout << "clamped:";
    for (int i {}; i < vec4::size(); ++i)
    {
        std::cout << ' ' << limited[i];
    }
    std::cout << "\nlargest reading: " << simd::reduce_max(r) << '\n';

    // As for the scalar f32, there is no operator%, compound assignment, or unary minus:
    // r % g;  // static_assert: There is no operator% for floating point safe types

    return 0;
}
