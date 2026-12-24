// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE with -std=c++23 or later.
//
// Cluster K-34 (S3): numeric_limits of the safe types drops has_denorm and has_denorm_loss from
// C++23 on. Finding L03-F4-04; reproducer review/verdicts/L03-F4-04/min.cpp.
// Contract C.LIMITS.MEMBERS.1 (limits.adoc:68-70, :116-117): every documented member is present in
// every supported language mode. The members are deprecated in C++23, so the warning is silenced.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <limits>

#if defined(__clang__)
#  pragma clang diagnostic ignored "-Wdeprecated-declarations"
#elif defined(__GNUC__)
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(disable : 4996)
#endif

using namespace boost::safe_numbers;

static_assert(std::numeric_limits<u32>::has_denorm == std::numeric_limits<unsigned>::has_denorm);
static_assert(std::numeric_limits<f64>::has_denorm == std::numeric_limits<double>::has_denorm);
static_assert(std::numeric_limits<f64>::has_denorm_loss == std::numeric_limits<double>::has_denorm_loss);
static_assert(std::numeric_limits<i64>::has_denorm == std::numeric_limits<long long>::has_denorm);
static_assert(std::numeric_limits<f32>::has_denorm_loss == std::numeric_limits<float>::has_denorm_loss);
static_assert(std::numeric_limits<bounded_uint<0U, 10U>>::has_denorm == std::numeric_limits<unsigned char>::has_denorm);
static_assert(std::numeric_limits<bounded_int<-5, 10>>::has_denorm_loss == std::numeric_limits<signed char>::has_denorm_loss);
