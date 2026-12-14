// L06-F3-02 minimized. Public library header and the standard library only.
//
// Converts the in-range value 5 out of a bounded_int whose basis type is i64.
//   MIN_TARGET   target type of the conversion (default float; the controls pass
//                -DMIN_TARGET=std::int32_t, a narrowing integer target, or -DMIN_TARGET=double)
//   MIN_CT       when defined, the conversion is a constant expression instead of a runtime one
//
// Runtime mode: exit 0 when the conversion returns 5, exit 1 on a wrong value or an exception.
// A sanitizer abort or a trap ends the process with another status.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <type_traits>

#ifndef MIN_TARGET
#define MIN_TARGET float
#endif

using boost::safe_numbers::bounded_int;

// The bounds do not fit int32_t, so the basis type is i64 and a 4-byte target is narrowing.
using b64 = bounded_int<-5000000000LL, 5000000000LL>;

static_assert(std::is_same_v<b64::basis_type, boost::safe_numbers::i64>);
static_assert(sizeof(float) < sizeof(b64::basis_type));
static_assert(sizeof(double) == sizeof(b64::basis_type));

#ifdef MIN_CT

constexpr auto converted {static_cast<MIN_TARGET>(b64 {std::int64_t {5}})};
static_assert(converted == 5);

int main()
{
    return 0;
}

#else

int main(int argc, char**)
{
    // argc is 1 when the program runs without arguments: the value is 5, unknown to the optimizer
    const auto v {static_cast<std::int64_t>(argc) + 4};
    std::fprintf(stderr, "input value: %lld\n", static_cast<long long>(v));

    try
    {
        const b64 b {v};
        std::fprintf(stderr, "constructed\n");

        const auto r {static_cast<MIN_TARGET>(b)};
        std::fprintf(stderr, "converted: %g\n", static_cast<double>(r));

        if (static_cast<double>(r) != 5.0)
        {
            std::printf("VIOLATION: conversion of 5 returned %g\n", static_cast<double>(r));
            return 1;
        }
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: conversion of the in-range value 5 threw: %s\n", e.what());
        return 1;
    }

    std::printf("ok: conversion of 5 returned 5\n");
    return 0;
}

#endif
