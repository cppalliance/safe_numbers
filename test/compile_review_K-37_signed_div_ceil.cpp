// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-37 (S3): div_ceil applies ^ to signed safe types, so div_ceil and next_multiple_of do
// not compile for any signed type. Finding L09-F1-01; reproducer review/verdicts/L09-F1-01/min.cpp.
// Contract C.UTIL.DIVCEIL.1 (d): the signed forms round the quotient toward positive infinity.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

static_assert(div_ceil(i32{7}, i32{2}) == i32{4});
static_assert(div_ceil(i32{-7}, i32{2}) == i32{-3});
static_assert(next_multiple_of(i32{7}, i32{2}) == i32{8});
static_assert(div_ceil(i32{-7}, i32{-2}) == i32{4});
static_assert(div_ceil(i32{7}, i32{-2}) == i32{-3});
static_assert(div_ceil(i32{8}, i32{2}) == i32{4});
static_assert(div_ceil(i32{-8}, i32{2}) == i32{-4});
static_assert(div_ceil(i32{0}, i32{-5}) == i32{0});
static_assert(next_multiple_of(i32{-7}, i32{2}) == i32{-6});
static_assert(next_multiple_of(i32{7}, i32{-2}) == i32{6});
static_assert(next_multiple_of(i32{-8}, i32{2}) == i32{-8});

// Every signed width, the saturating form and a handler form
static_assert(div_ceil(i8{std::int8_t{-7}}, i8{std::int8_t{2}}) == i8{std::int8_t{-3}});
static_assert(div_ceil(i16{std::int16_t{7}}, i16{std::int16_t{2}}) == i16{std::int16_t{4}});
static_assert(div_ceil(i64{std::int64_t{-7}}, i64{std::int64_t{-2}}) == i64{std::int64_t{4}});
static_assert(div_ceil(i128{boost::int128::int128{-7}}, i128{boost::int128::int128{2}}) == i128{boost::int128::int128{-3}});
static_assert(div_ceil(i128{boost::int128::int128{7}}, i128{boost::int128::int128{2}}) == i128{boost::int128::int128{4}});
static_assert(next_multiple_of(i128{boost::int128::int128{7}}, i128{boost::int128::int128{2}}) == i128{boost::int128::int128{8}});
static_assert(div_ceil(sat_i32{-7}, sat_i32{2}) == sat_i32{-3});
static_assert(div_ceil(sat_i8{std::int8_t{7}}, sat_i8{std::int8_t{-2}}) == sat_i8{std::int8_t{-3}});
static_assert(next_multiple_of(strict_i32{7}, strict_i32{2}) == strict_i32{8});

struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

static_assert(div_ceil(basic_i32<wrapping_handler>{-7}, basic_i32<wrapping_handler>{2}) == basic_i32<wrapping_handler>{-3});
static_assert(next_multiple_of(basic_i32<wrapping_handler>{-7}, basic_i32<wrapping_handler>{2}) == basic_i32<wrapping_handler>{-6});

// bounded_int, with a negative and a positive only domain
static_assert(div_ceil(bounded_int<-50, 50>{-7}, bounded_int<-50, 50>{2}) == bounded_int<-50, 50>{-3});
static_assert(div_ceil(bounded_int<-50, 50>{7}, bounded_int<-50, 50>{-2}) == bounded_int<-50, 50>{-3});
static_assert(next_multiple_of(bounded_int<-50, 50>{-7}, bounded_int<-50, 50>{2}) == bounded_int<-50, 50>{-6});
// The quotient 10 is outside [-100, -10], the product -100 is inside
static_assert(next_multiple_of(bounded_int<-100, -10>{-95}, bounded_int<-100, -10>{-10}) == bounded_int<-100, -10>{-100});

// Every value is a multiple of -1: next_multiple_of(MIN, -1) is MIN, although div_ceil(MIN, -1) does not fit
static_assert(next_multiple_of(i32{std::numeric_limits<std::int32_t>::min()}, i32{-1}) == i32{std::numeric_limits<std::int32_t>::min()});
static_assert(next_multiple_of(i8{std::int8_t{-128}}, i8{std::int8_t{-1}}) == i8{std::int8_t{-128}});
static_assert(next_multiple_of(i32{5}, i32{-1}) == i32{5});
static_assert(next_multiple_of(sat_i32{std::numeric_limits<std::int32_t>::min()}, sat_i32{-1}) == sat_i32{std::numeric_limits<std::int32_t>::min()});
static_assert(next_multiple_of(strict_i32{std::numeric_limits<std::int32_t>::min()}, strict_i32{-1}) == strict_i32{std::numeric_limits<std::int32_t>::min()});
static_assert(next_multiple_of(bounded_int<-128, 127>{-128}, bounded_int<-128, 127>{-1}) == bounded_int<-128, 127>{-128});
static_assert(next_multiple_of(bounded_int<-50, 50>{-7}, bounded_int<-50, 50>{-1}) == bounded_int<-50, 50>{-7});
