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
    using vec4 = simd::vec<u32, 4>;

    // Lanes load from a contiguous range of exactly the element type
    const std::array<u32, 4> prices {u32{100U}, u32{250U}, u32{3'000'000'000U}, u32{7U}};
    const std::array<u32, 4> counts {u32{3U}, u32{2U}, u32{2U}, u32{10U}};

    const auto p {simd::unchecked_load<vec4>(prices)};
    const auto c {simd::unchecked_load<vec4>(counts)};

    // One check covers every lane: lane 2 overflows, so the whole multiplication
    // throws exactly what the scalar u32 operation throws
    try
    {
        const auto totals {p * c};
        static_cast<void>(totals);
    }
    catch (const std::overflow_error& e)
    {
        std::cout << "Error: " << e.what() << '\n';
    }

    // overflowing_mul returns the wrapped lanes and a mask of the lanes that overflowed
    const auto [wrapped, overflowed] {simd::overflowing_mul(p, c)};
    for (int i {}; i < vec4::size(); ++i)
    {
        std::cout << "lane " << i << ": " << wrapped[i] << (overflowed[i] ? " (overflowed)" : "") << '\n';
    }

    // The error policy comes from the element type: sat_u32 lanes clamp instead
    using sat_vec4 = simd::vec<sat_u32, 4>;
    const auto clamped {sat_vec4{p} * sat_vec4{c}};
    std::cout << "saturated lane 2: " << clamped[2] << '\n';

    // Deferred checking: accumulate the masks and test once at the end
    auto sum {vec4{}};
    auto errors {vec4::mask_type{false}};
    for (int step {}; step < 3; ++step)
    {
        const auto [next, carry] {simd::overflowing_add(sum, p)};
        sum = next;
        errors = errors || carry;
    }

    std::cout << "lanes that overflowed while summing: " << reduce_count(errors) << '\n';

    // Elementwise operations without errors store straight back to safe values
    std::array<u32, 4> out {};
    simd::unchecked_store(simd::min(p, c * u32{50U}), out);
    std::cout << "min(p, 50 * c) =";
    for (const auto x : out)
    {
        std::cout << ' ' << x;
    }
    std::cout << '\n';

    return 0;
}
