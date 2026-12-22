// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build,
// at -O1 as well as at -O3.
//
// Cluster K-47 follow-up: the checks reach the operands by forced inlining, which must not reject a
// caller. GCC keeps dead branches in a function compiled without optimization, and refuses to build a
// call through the address of an always_inline function.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <algorithm>
#include <functional>
#include <vector>

using namespace boost::safe_numbers;

#if defined(__GNUC__) && !defined(__clang__)
#  define BOOST_SAFE_NUMBERS_TEST_O0 __attribute__((optimize("O0")))
#elif defined(__clang__)
#  define BOOST_SAFE_NUMBERS_TEST_O0 __attribute__((optnone))
#else
#  define BOOST_SAFE_NUMBERS_TEST_O0
#endif

// Run-time operands in functions compiled without optimization
BOOST_SAFE_NUMBERS_TEST_O0 u32 add_u32(const u32 a, const u32 b) { return a + b; }
BOOST_SAFE_NUMBERS_TEST_O0 u32 sub_u32(const u32 a, const u32 b) { return a - b; }
BOOST_SAFE_NUMBERS_TEST_O0 u32 mul_u32(const u32 a, const u32 b) { return a * b; }
BOOST_SAFE_NUMBERS_TEST_O0 u32 div_u32(const u32 a, const u32 b) { return a / b; }
BOOST_SAFE_NUMBERS_TEST_O0 u32 shl_u32(const u32 a, const u32 b) { return a << b; }
BOOST_SAFE_NUMBERS_TEST_O0 i32 add_i32(const i32 a, const i32 b) { return a + b; }
BOOST_SAFE_NUMBERS_TEST_O0 i64 mul_i64(const i64 a, const i64 b) { return a * b; }
BOOST_SAFE_NUMBERS_TEST_O0 i64 mod_i64(const i64 a, const i64 b) { return a % b; }
BOOST_SAFE_NUMBERS_TEST_O0 u128 mul_u128(const u128 a, const u128 b) { return a * b; }
BOOST_SAFE_NUMBERS_TEST_O0 u32 compound_u32(u32 a, const u32 b) { a += b; ++a; a--; return a; }
BOOST_SAFE_NUMBERS_TEST_O0 u32 strict_u32_sum(const u32 a, const u32 b) { return strict_add(a, b); }
BOOST_SAFE_NUMBERS_TEST_O0 u32 ceil_u32(const u32 a, const u32 b) { return div_ceil(a, b); }

// The public functions through their addresses
using binary_function = u32 (*)(u32, u32);
constexpr binary_function table[] {&div_ceil<u32>, &next_multiple_of<u32>, &abs_diff<u32>};

u32 from_table(const u32 a, const u32 b)
{
    return table[0](a, b) + table[1](a, b) + table[2](a, b);
}

u32 invoked(const u32 a, const u32 b)
{
    return std::invoke(&div_ceil<u32>, a, b);
}

void transformed(std::vector<u32>& a, const std::vector<u32>& b)
{
    std::transform(a.begin(), a.end(), b.begin(), a.begin(), &div_ceil<u32>);
    std::transform(a.begin(), a.end(), b.begin(), a.begin(), &next_multiple_of<u32>);
    std::transform(a.begin(), a.end(), b.begin(), a.begin(), std::plus<>{});
}
