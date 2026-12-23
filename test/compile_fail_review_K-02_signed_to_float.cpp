// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-02 (S1): the conversion operators accept every type std::is_signed and
// std::is_unsigned admit (bool, character, floating and _BitInt targets), and the range test of a
// float target is undefined behavior. Findings L03-F1-03, L06-F3-02, L03-F4-02, L10-F4-01,
// L03-F4-05; reproducer review/verdicts/L03-F1-03/min.cpp.
// Contract C.CONV.TARGETS.1 (Q-05): a conversion from a safe integer type to a floating-point type
// is not part of the API and must not compile. Today it compiles and its range test evaluates
// static_cast<std::int64_t>(FLT_MAX). The other rejected forms of the cluster (if (u8), bool,
// char8_t, char16_t, char32_t targets, bounded_int<0.5, 1.5>, a _BitInt target) need one TU each.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/signed_integers.hpp>

using namespace boost::safe_numbers;

float convert_to_float()
{
    return static_cast<float>(i64{5});
}
