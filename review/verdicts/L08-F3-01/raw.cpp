// L08-F3-01, validator probe: the same crossing call with std::simd::vec and no wrapper.
// Built twice (-DPART=1, -DPART=2 with -mavx2). Expected: the link fails.
#include <simd>

#include <cstdio>

#if PART == 1

unsigned sum_lanes_p1(const std::simd::vec<unsigned, 8> v)
{
    unsigned sum {};
    for (int i {}; i < 8; ++i)
    {
        sum += v[i];
    }

    return sum;
}

#else

unsigned sum_lanes_p1(std::simd::vec<unsigned, 8>);

int main()
{
    volatile unsigned vx {10U};
    const unsigned x {vx};
    const std::simd::vec<unsigned, 8> v {[x](const auto i) { return x + static_cast<unsigned>(static_cast<int>(i)); }};
    std::printf("%u\n", sum_lanes_p1(v));
    return 0;
}

#endif
