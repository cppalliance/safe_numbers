// L03-F4-05 minimized: conversion of a safe integer to a _BitInt target of the same sizeof.
// No harness headers. Expected values are literals worked out by hand:
//   200 mod 2^7 = 72, 200000 mod 2^17 = 68928, 100 as a 7-bit two's-complement value = -28.
// Returns 1 and prints VIOLATION when a value above the target maximum comes back changed.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>

#ifndef __BITINT_MAXWIDTH__

// The compiler has no _BitInt in C++ (GCC 16): there is no such conversion target.
int main()
{
    std::puts("n/a: no _BitInt in C++ on this compiler");
    return 0;
}

#else

using namespace boost::safe_numbers;

namespace
{

// Runtime inputs: volatile reads keep the optimizer from folding the conversions.
volatile std::uint8_t in_u8 {200};
volatile std::uint32_t in_u32 {200000};
volatile std::int8_t in_i8 {100};
volatile std::uint16_t in_u16 {200};

// Runs one conversion; 0 = threw, 1 = returned the source value, 2 = returned another value.
template <typename Target, typename Source>
int outcome(const char* what, const Source src, const long long src_value)
{
    try
    {
        const auto got {static_cast<long long>(static_cast<Target>(src))};
        std::printf("%s returned %lld\n", what, got);
        return got == src_value ? 1 : 2;
    }
    catch (const std::exception& e)
    {
        std::printf("%s threw: %s\n", what, e.what());
        return 0;
    }
}

} // namespace

int main()
{
    // Controls: a target with a smaller sizeof is range checked, also when it is a _BitInt.
    if (outcome<std::uint8_t>("control uint8_t <- u16 {200}", u16 {in_u16}, 200) != 1)
    {
        return 2;
    }
    if (outcome<unsigned _BitInt(7)>("control unsigned _BitInt(7) <- u16 {200}", u16 {in_u16}, 200) != 0)
    {
        return 2;
    }

    auto bad {0};

    // Same sizeof as the basis, fewer value bits: each of these must throw (or not compile).
    if (outcome<unsigned _BitInt(7)>("unsigned _BitInt(7) <- u8 {200}", u8 {in_u8}, 200) == 2)
    {
        std::puts("VIOLATION: u8 {200} converted to unsigned _BitInt(7) (max 127) without an error");
        ++bad;
    }
    if (outcome<unsigned _BitInt(17)>("unsigned _BitInt(17) <- u32 {200000}", u32 {in_u32}, 200000) == 2)
    {
        std::puts("VIOLATION: u32 {200000} converted to unsigned _BitInt(17) (max 131071) without an error");
        ++bad;
    }
    if (outcome<_BitInt(7)>("_BitInt(7) <- i8 {100}", i8 {in_i8}, 100) == 2)
    {
        std::puts("VIOLATION: i8 {100} converted to _BitInt(7) (max 63) without an error");
        ++bad;
    }
    if (outcome<unsigned _BitInt(7)>("unsigned _BitInt(7) <- bounded_uint<0U, 255U> {200}",
                                     bounded_uint<0U, 255U> {static_cast<std::uint8_t>(in_u8)}, 200) == 2)
    {
        std::puts("VIOLATION: bounded_uint<0U, 255U> {200} converted to unsigned _BitInt(7) without an error");
        ++bad;
    }

    return bad == 0 ? 0 : 1;
}

#endif
