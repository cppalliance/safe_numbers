// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-21 (S2): div_ceil and next_multiple_of hold the quotient, remainder and increment as
// bounded T. Finding L06-F3-05 (first table); reproducer review/verdicts/L06-F3-05/min.cpp.
// Contract C.UTIL.DIVCEIL.1: for bounded_uint the exact result is returned when it lies in
// [Min, Max]. Today every call on a domain with Min >= 1 builds an out-of-domain intermediate,
// so none of these is a constant expression.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

using b10 = bounded_uint<10U, 100U>;
using b1 = bounded_uint<1U, 100U>;

static_assert(div_ceil(b10{std::uint8_t{100U}}, b10{std::uint8_t{10U}}) == b10{std::uint8_t{10U}});
static_assert(div_ceil(b10{std::uint8_t{95U}}, b10{std::uint8_t{10U}}) == b10{std::uint8_t{10U}});
static_assert(next_multiple_of(b10{std::uint8_t{50U}}, b10{std::uint8_t{10U}}) == b10{std::uint8_t{50U}});
static_assert(next_multiple_of(b10{std::uint8_t{55U}}, b10{std::uint8_t{10U}}) == b10{std::uint8_t{60U}});
static_assert(div_ceil(b1{std::uint8_t{7U}}, b1{std::uint8_t{2U}}) == b1{std::uint8_t{4U}});
static_assert(next_multiple_of(b1{std::uint8_t{7U}}, b1{std::uint8_t{2U}}) == b1{std::uint8_t{8U}});

// Sibling cases: a quotient that is the largest bounded value, and a domain that starts at zero
static_assert(div_ceil(b10{std::uint8_t{100U}}, b10{std::uint8_t{11U}}) == b10{std::uint8_t{10U}});
static_assert(next_multiple_of(b10{std::uint8_t{10U}}, b10{std::uint8_t{10U}}) == b10{std::uint8_t{10U}});
static_assert(next_multiple_of(b10{std::uint8_t{91U}}, b10{std::uint8_t{10U}}) == b10{std::uint8_t{100U}});

using b0 = bounded_uint<0U, 100U>;

static_assert(div_ceil(b0{std::uint8_t{7U}}, b0{std::uint8_t{2U}}) == b0{std::uint8_t{4U}});
static_assert(div_ceil(b0{std::uint8_t{0U}}, b0{std::uint8_t{2U}}) == b0{std::uint8_t{0U}});
static_assert(next_multiple_of(b0{std::uint8_t{7U}}, b0{std::uint8_t{2U}}) == b0{std::uint8_t{8U}});

// A bounded signed type with a positive domain has the same problem
using bi10 = bounded_int<10, 100>;

static_assert(div_ceil(bi10{95}, bi10{10}) == bi10{10});
static_assert(next_multiple_of(bi10{55}, bi10{10}) == bi10{60});
