// The crossing check written with std::simd::vec directly (no safe_numbers header)
#include <simd>
#include <cstdio>
#if PART == 1
std::simd::vec<unsigned, 8> make8_part1(unsigned x)
{
    return std::simd::vec<unsigned, 8> {[x](const int i) { return x + static_cast<unsigned>(i); }};
}
#else
std::simd::vec<unsigned, 8> make8_part1(unsigned);
int main()
{
    volatile unsigned x {10U};
    const auto v {make8_part1(x)};
    unsigned sum {};
    for (int i {}; i < 8; ++i) { sum += v[i]; }
    std::printf("sum %u (expected 108)\n", sum);
    return sum == 108U ? 0 : 1;
}
#endif
