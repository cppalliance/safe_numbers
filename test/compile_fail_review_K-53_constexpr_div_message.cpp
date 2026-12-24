// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile, and the diagnostic must contain "Unsigned u32 division by zero"
// (the runtime message). b2 cannot check the text: compare the compiler output by hand.
//
// Cluster K-53 (S4): constant-evaluated unsigned division by zero throws "Unsigned division by
// zero", the runtime path throws "Unsigned uN division by zero". Finding L04-F2-01; reproducer
// review/verdicts/L04-F2-01/min.cpp.
// Contract C.UINT.DIV.MSG (DERIVED): one message per operation and width in both contexts.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/unsigned_integers.hpp>

using namespace boost::safe_numbers;

constexpr auto quotient {u32{1U} / u32{0U}};
