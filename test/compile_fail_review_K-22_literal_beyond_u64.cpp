// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile. Before the fix GCC accepted the token and Clang rejected it at
// lexing; now both accept the token and reject it through the overflow throw in constant evaluation.
//
// Cluster K-22 (S2): the cooked literal operators take unsigned long long, so GCC passes a
// token of 2^64 or more modulo 2^64. Finding L03-F1-02; reproducer review/verdicts/L03-F1-02/min.cpp.
// Contract C.CONV.LIT.1 (literals.adoc:17-20, :128): a literal outside the range of the type
// throws std::overflow_error, which in a constant expression is a compile error. Before the fix GCC
// passes 2^64 + 1 as 1 and the initializer is a valid constant. GCC's default -Woverflow warning
// on the token is silenced below so that only a library diagnostic can make this test pass.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers::literals;

#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Woverflow"
#endif

constexpr auto value {18446744073709551617_u8};
