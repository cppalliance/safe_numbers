// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE (fails today on Clang; GCC accepts it).
//
// Cluster K-52 (S3): Boost.Charconv's constexpr integer to_chars forms a pointer one before its
// buffer in base 2 when every bit is used, which Clang's constant evaluator rejects. Finding
// L01-F1-04 (upstream charconv); reproducer review/verdicts/L01-F1-04/min.cpp.
// Contract C.CHARCONV.TO.2 (charconv.adoc): integer to_chars is constexpr for every base.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <system_error>

using namespace boost::safe_numbers;

consteval auto all_ones_in_base_2() -> bool
{
    char buf[64] {};
    const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), u32{0xFFFFFFFFU}, 2)};
    return r.ec == std::errc{} && r.ptr - buf == 32 && buf[0] == '1' && buf[31] == '1';
}

static_assert(all_ones_in_base_2());
