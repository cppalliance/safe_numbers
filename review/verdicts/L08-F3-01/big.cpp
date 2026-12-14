// L08-F3-01, validator probe: a larger kernel, to see whether layout-dependent library
// functions stay out of line at plain -O2. Built twice (-DPART=1, -DPART=2) and linked.
// Each step is t = (t + a) * b - a on 8 lanes of u32, with small values so no lane fails.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

#ifndef PART
#  error "build with -DPART=1 and -DPART=2"
#endif

using namespace boost::safe_numbers;

#if PART == 1
#  define NAME(x) x##_p1
#else
#  define NAME(x) x##_p2
#endif

#define STEP t = (t + va) * vb - va;
#define STEP4 STEP STEP STEP STEP
#define STEP16 STEP4 STEP4 STEP4 STEP4
#define STEP128 STEP16 STEP16 STEP16 STEP16 STEP16 STEP16 STEP16 STEP16

// -DBIG selects 128 steps, the default is 16
#ifdef BIG
#  define STEPS STEP128
#else
#  define STEPS STEP16
#endif

// Returns 0 and fills out, or 1 on std::overflow_error, or 2 on another exception
int NAME(kernel)(const std::uint32_t* a, const std::uint32_t* b, std::uint32_t* out)
{
    try
    {
        std::array<std::uint32_t, 8> la {};
        std::array<std::uint32_t, 8> lb {};
        for (std::size_t k {}; k < 8U; ++k)
        {
            la[k] = a[k];
            lb[k] = b[k];
        }

        const simd::vec<u32, 8> va {la};
        const simd::vec<u32, 8> vb {lb};
        auto t {va};
        STEPS
        const auto res {static_cast<std::array<std::uint32_t, 8>>(t)};
        for (std::size_t k {}; k < 8U; ++k)
        {
            out[k] = res[k];
        }

        return 0;
    }
    catch (const std::overflow_error&)
    {
        return 1;
    }
    catch (...)
    {
        return 2;
    }
}

#if PART == 2

int kernel_p1(const std::uint32_t*, const std::uint32_t*, std::uint32_t*);

int main()
{
    volatile std::uint32_t seed {3U};
    alignas(64) std::uint32_t a[8] {};
    alignas(64) std::uint32_t b[8] {};
    std::uint32_t want[8] {};
    for (std::uint32_t i {}; i < 8U; ++i)
    {
        a[i] = seed + i;
        b[i] = 1U;
        // b is 1, so every step leaves t unchanged: (t + a) * 1 - a == t == a
        want[i] = a[i];
    }

    int bad {};
    alignas(64) std::uint32_t o1[8] {};
    alignas(64) std::uint32_t o2[8] {};
    const int s1 {kernel_p1(a, b, o1)};
    const int s2 {kernel_p2(a, b, o2)};
    for (std::size_t i {}; i < 8U; ++i)
    {
        if (s1 != 0 || o1[i] != want[i])
        {
            ++bad;
            std::printf("VIOLATION: part 1 kernel: status %d, lane %u is %u (expected %u)\n", s1,
                        static_cast<unsigned>(i), static_cast<unsigned>(o1[i]), static_cast<unsigned>(want[i]));
            break;
        }
    }

    for (std::size_t i {}; i < 8U; ++i)
    {
        if (s2 != 0 || o2[i] != want[i])
        {
            ++bad;
            std::printf("VIOLATION: part 2 kernel: status %d, lane %u is %u (expected %u)\n", s2,
                        static_cast<unsigned>(i), static_cast<unsigned>(o2[i]), static_cast<unsigned>(want[i]));
            break;
        }
    }

    if (bad == 0)
    {
        std::puts("ok");
    }

    return bad != 0 ? 1 : 0;
}

#endif
