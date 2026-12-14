// Built twice: -DPART=1 with the array backend, -DPART=2 with the std::simd backend.
#include <boost/safe_numbers/simd.hpp>
#include <cstdio>

using namespace boost::safe_numbers;

#if PART == 1
#  define FN sum_part1
#else
#  define FN sum_part2
#endif

// Uses simd::vec only inside this TU: no vector crosses a TU boundary
unsigned FN(unsigned x)
{
    const simd::vec<u32, 4> a {u32 {x}};
    const simd::vec<u32, 4> b {[](const auto i) { return u32 {static_cast<std::uint32_t>(static_cast<int>(i))}; }};
    const auto c {a + b};
    return static_cast<std::uint32_t>(simd::reduce(c));
}

#if PART == 2
unsigned sum_part1(unsigned x);

int main()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::puts("part2 backend: std::simd");
#else
    std::puts("part2 backend: array");
#endif
    volatile unsigned x {10U};
    const unsigned want {4U * x + 6U};
    const unsigned r1 {sum_part1(x)};
    const unsigned r2 {sum_part2(x)};
    std::printf("want %u, part1 %u, part2 %u\n", want, r1, r2);
    return (r1 == want && r2 == want) ? 0 : 1;
}
#endif
