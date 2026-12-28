// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-33 (S3): there is no conversion between two safe integer types, so the
// static_cast examples of signed_integers.adoc are rejected. Finding L03-F4-01; reproducer
// review/verdicts/L03-F4-01/min.cpp.
// Contract C.CONV.SAFE2SAFE.1 (Q-17): a direct static_cast between two safe integer types
// compiles in every direction (the value checks of C.CONV.UINT.1 and C.CONV.SINT.1 apply).
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>

using namespace boost::safe_numbers;

u32 widen(const u16 x)
{
    return static_cast<u32>(x);
}

u8 narrow(const u32 x)
{
    return static_cast<u8>(x);
}

i32 to_signed(const u32 x)
{
    return static_cast<i32>(x);
}

u64 to_unsigned(const i64 x)
{
    return static_cast<u64>(x);
}
