// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST FAIL to compile.
//
// Cluster K-32 (S3): the bounded_uint and bounded_int constructors from underlying_type accept
// bool. Finding L03-F1-05; reproducer review/verdicts/L03-F1-05/min.cpp.
// Contract C.API.BOOL.1 (design.adoc:244): constructing a safe integer from bool is a compile
// error, as test/compile_fail_unsigned_construction_from_bool.cpp checks for u8 to u64.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/bounded_integers.hpp>

using namespace boost::safe_numbers;

int from_bool()
{
    const bounded_uint<0U, 10U> value {true};
    return static_cast<int>(static_cast<unsigned char>(value));
}
