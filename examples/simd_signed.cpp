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
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

int main()
{
    using namespace boost::safe_numbers;
    using vec4 = simd::vec<i32, 4>;

    // Balances and the changes to apply to them
    const std::array<i32, 4> balances {i32{1'000}, i32{-2'147'483'000}, i32{2'000'000'000}, i32{-50}};
    const std::array<i32, 4> changes {i32{-250}, i32{-1'000}, i32{500'000'000}, i32{75}};

    const auto b {simd::unchecked_load<vec4>(balances)};
    const auto c {simd::unchecked_load<vec4>(changes)};

    // Lane 1 underflows and lane 2 overflows. The lowest failing lane decides what is
    // thrown, exactly as a scalar loop over the lanes would.
    try
    {
        const auto totals {b + c};
        static_cast<void>(totals);
    }
    catch (const std::underflow_error& e)
    {
        std::cout << "Error: " << e.what() << '\n';
    }

    // overflowing_add returns the wrapped lanes and a mask of the lanes that failed
    const auto [wrapped, failed] {simd::overflowing_add(b, c)};
    for (int i {}; i < vec4::size(); ++i)
    {
        std::cout << "lane " << i << ": " << wrapped[i] << (failed[i] ? " (out of range)" : "") << '\n';
    }

    // sat_i32 lanes clamp toward the side the result left the range on
    using sat_vec4 = simd::vec<sat_i32, 4>;
    const auto clamped {sat_vec4{b} + sat_vec4{c}};
    std::cout << "saturated:";
    for (int i {}; i < sat_vec4::size(); ++i)
    {
        std::cout << ' ' << clamped[i];
    }
    std::cout << '\n';

    // Negation and division are checked too: -min and min / -1 do not fit
    const vec4 lowest {i32{std::numeric_limits<std::int32_t>::min()}};
    try
    {
        const auto negated {-lowest};
        static_cast<void>(negated);
    }
    catch (const std::domain_error& e)
    {
        std::cout << "Error: " << e.what() << '\n';
    }

    const auto [quotients, overflowed] {simd::overflowing_div(lowest, vec4{i32{-1}})};
    std::cout << "lanes where min / -1 overflowed: " << reduce_count(overflowed)
              << " (wrapped quotient " << quotients[0] << ")\n";

    // As for the scalar signed types, bitwise and shift operators do not compile:
    // b & c;  // static_assert: Bitwise AND is deliberately disabled for signed safe integers

    return 0;
}
