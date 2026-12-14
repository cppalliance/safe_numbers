// Crossing checks written with std::simd::vec directly (STD) or with simd::vec (default)
#ifdef STD
#  include <simd>
using v8 = std::simd::vec<unsigned, 8>;
#  define LANE(v, i) (v[i])
#  define MAKE(x) v8 {[x](const int i) { return x + static_cast<unsigned>(i); }}
#else
#  include <boost/safe_numbers/simd.hpp>
using v8 = boost::safe_numbers::simd::vec<boost::safe_numbers::u32, 8>;
#  define LANE(v, i) static_cast<unsigned>(v[i])
#  define MAKE(x) v8 {[x](const auto i) { return boost::safe_numbers::u32 {x + static_cast<unsigned>(static_cast<int>(i))}; }}
#endif
#include <cstdio>

#if PART == 1
// Takes a vector by value
unsigned sum8_part1(const v8 v)
{
    unsigned sum {};
    for (int i {}; i < 8; ++i) { sum += LANE(v, i); }
    return sum;
}
// Returns a vector by value
v8 make8_part1(const unsigned x)
{
    return MAKE(x);
}
#else
unsigned sum8_part1(v8);
v8 make8_part1(unsigned);
int main()
{
    volatile unsigned vx {10U};
    const unsigned x {vx};
    const v8 v {MAKE(x)};
    const unsigned by_param {sum8_part1(v)};
    std::printf("parameter: sum %u (expected 108)\n", by_param);
    std::fflush(stdout);
#ifdef RETURN
    const v8 r {make8_part1(x)};
    unsigned sum {};
    for (int i {}; i < 8; ++i) { sum += LANE(r, i); }
    std::printf("return: sum %u (expected 108)\n", sum);
#endif
    return by_param == 108U ? 0 : 1;
}
#endif
