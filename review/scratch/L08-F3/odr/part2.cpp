// Built twice with different flags: -DPART=1 and -DPART=2 (PART 2 has main).
// Each part uses simd::vec only inside its own functions: no vector crosses a TU boundary.
#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef LANES
#  define LANES 8
#endif

#if PART == 1
#  define SUM sum_part1
#  define THROWS throws_part1
#  define MUL mul_part1
#  define BACKEND backend_part1
#else
#  define SUM sum_part2
#  define THROWS throws_part2
#  define MUL mul_part2
#  define BACKEND backend_part2
#endif

const char* BACKEND()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    return "std::simd";
#else
    return "array";
#endif
}

// Sum of the lanes of (x + i): no lane fails
unsigned SUM(unsigned x)
{
    const simd::vec<u32, LANES> a {u32 {x}};
    const simd::vec<u32, LANES> b {[](const auto i) { return u32 {static_cast<std::uint32_t>(static_cast<int>(i))}; }};
    const auto c {a + b};
    return static_cast<std::uint32_t>(simd::reduce(c));
}

// The last lane is max + 1: must throw std::overflow_error
bool THROWS(unsigned x)
{
    simd::vec<u32, LANES> a {[x](const auto i) { return u32 {static_cast<int>(i) == LANES - 1 ? 0xFFFFFFFFU : x}; }};
    const simd::vec<u32, LANES> b {u32 {1U}};
    try
    {
        a += b;
    }
    catch (const std::overflow_error&)
    {
        return true;
    }
    return false;
}

// 64-bit product lanes (the kernel GCC may keep out of line)
unsigned long long MUL(unsigned long long x)
{
    const simd::vec<u64, LANES> a {u64 {x}};
    const simd::vec<u64, LANES> b {[](const auto i) { return u64 {static_cast<std::uint64_t>(static_cast<int>(i)) + 1U}; }};
    const auto c {a * b};
    return static_cast<std::uint64_t>(simd::reduce(c));
}

#if PART == 2
const char* backend_part1();
unsigned sum_part1(unsigned x);
bool throws_part1(unsigned x);
unsigned long long mul_part1(unsigned long long x);

int main()
{
    volatile unsigned x {10U};
    const unsigned n {LANES};
    const unsigned want_sum {n * x + n * (n - 1U) / 2U};
    const unsigned long long want_mul {static_cast<unsigned long long>(x) * (n * (n + 1U) / 2U)};
    int bad {};

    std::printf("part1 backend: %s, part2 backend: %s, lanes %u\n", backend_part1(), backend_part2(), n);

    const unsigned s1 {sum_part1(x)};
    const unsigned s2 {sum_part2(x)};
    if (s1 != want_sum || s2 != want_sum) { ++bad; std::printf("VIOLATION: sum of lanes: want %u, part1 %u, part2 %u\n", want_sum, s1, s2); }

    const unsigned long long m1 {mul_part1(x)};
    const unsigned long long m2 {mul_part2(x)};
    if (m1 != want_mul || m2 != want_mul) { ++bad; std::printf("VIOLATION: sum of u64 products: want %llu, part1 %llu, part2 %llu\n", want_mul, m1, m2); }

    const bool t1 {throws_part1(x)};
    const bool t2 {throws_part2(x)};
    if (!t1 || !t2) { ++bad; std::printf("VIOLATION: max + 1 in the last lane: part1 %s, part2 %s\n", t1 ? "threw" : "did not throw", t2 ? "threw" : "did not throw"); }

    if (bad == 0) { std::puts("ok"); }
    return bad != 0 ? 1 : 0;
}
#endif
