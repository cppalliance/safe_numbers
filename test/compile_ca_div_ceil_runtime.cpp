// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// This test MUST COMPILE with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build.
//
// Cluster K-20, K-37 follow-up: div_ceil and next_multiple_of on runtime operands (function
// parameters) must not trip a compile-time assert. A branch that is reachable for a runtime
// divisor can still look like a division by a known zero after the optimizer folds an early
// return, so every form is instantiated here with operands the compiler cannot see.

#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

// Not in an anonymous namespace, so the functions below keep external linkage and are never unused
struct pass_through_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using b10 = bounded_uint<10U, 100U>;
using bi = bounded_int<-128, 127>;

#define BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(name, type) \
    auto div_ceil_##name(const type a, const type b) -> type { return div_ceil(a, b); } \
    auto next_multiple_of_##name(const type a, const type b) -> type { return next_multiple_of(a, b); } \
    auto abs_diff_##name(const type a, const type b) -> type { return abs_diff(a, b); }

BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(u8, u8)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(u32, u32)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(u64, u64)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(u128, u128)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(sat_u32, sat_u32)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(strict_u32, strict_u32)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(handler_u32, basic_u32<pass_through_handler>)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(i8, i8)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(i16, i16)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(i32, i32)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(i64, i64)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(i128, i128)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(sat_i32, sat_i32)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(sat_i64, sat_i64)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(strict_i32, strict_i32)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(handler_i32, basic_i32<pass_through_handler>)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(b10, b10)
BOOST_SAFE_NUMBERS_TEST_RUNTIME_FORM(bi, bi)
