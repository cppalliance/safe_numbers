// Built twice with different flags: -DPART=1 and -DPART=2 (PART 2 has main).
#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if PART == 1
#  define NAME(x) x##_part1
#else
#  define NAME(x) x##_part2
#endif

#ifndef LANES
#  define LANES 4
#endif

using v64 = simd::vec<u64, LANES>;
using s64 = simd::vec<i64, LANES>;

[[gnu::noinline]] static v64 NAME(iota)(unsigned long long x)
{
    return v64 {[x](const auto i) { return u64 {x + static_cast<unsigned>(static_cast<int>(i))}; }};
}

// Several call sites of the 64-bit multiplication, so the optimizer keeps one copy out of line
unsigned long long NAME(poly)(unsigned long long x)
{
    const v64 a {NAME(iota)(x)};
    const v64 b {NAME(iota)(x + 1U)};
    const v64 c {NAME(iota)(3U)};
    const auto r1 {a * b};
    const auto r2 {r1 * c};
    const auto r3 {(a * c) + (b * c)};
    const auto r4 {r2 + r3 * c};
    return static_cast<std::uint64_t>(simd::reduce(r4));
}

long long NAME(spoly)(long long x)
{
    const s64 a {[x](const auto i) { return i64 {x - static_cast<int>(i)}; }};
    const s64 b {[x](const auto i) { return i64 {-x + 2 * static_cast<int>(i)}; }};
    const auto r1 {a * b};
    const auto r2 {(a * a) - (b * b)};
    const auto r3 {r1 * a + r2};
    return static_cast<std::int64_t>(simd::reduce(r3));
}

#if PART == 2
unsigned long long poly_part1(unsigned long long);
long long spoly_part1(long long);

int main()
{
    volatile unsigned long long vx {10U};
    const unsigned long long x {vx};
    unsigned long long want {};
    for (unsigned i {}; i < LANES; ++i)
    {
        const unsigned long long a {x + i}, b {x + 1U + i}, c {3U + i};
        want += a * b * c + (a * c + b * c) * c;
    }
    long long swant {};
    for (int i {}; i < LANES; ++i)
    {
        const long long sx {static_cast<long long>(x)};
        const long long a {sx - i}, b {-sx + 2 * i};
        swant += a * b * a + (a * a - b * b);
    }
    int bad {};
    const auto p1 {poly_part1(x)};
    const auto p2 {poly_part2(x)};
    if (p1 != want || p2 != want) { ++bad; std::printf("VIOLATION: u64 lanes: expected %llu, part 1 %llu, part 2 %llu\n", want, p1, p2); }
    const auto q1 {spoly_part1(static_cast<long long>(x))};
    const auto q2 {spoly_part2(static_cast<long long>(x))};
    if (q1 != swant || q2 != swant) { ++bad; std::printf("VIOLATION: i64 lanes: expected %lld, part 1 %lld, part 2 %lld\n", swant, q1, q2); }
    if (bad == 0) { std::puts("ok"); }
    return bad != 0 ? 1 : 0;
}
#endif
