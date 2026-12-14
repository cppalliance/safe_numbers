// L08-F1-01: simd.hpp with the std::simd backend.
// The docs select that backend for GCC 16 libstdc++ with -std=c++26 on x86 (SSE2 or later).
// This TU uses only public headers. It must compile there, and lane i must equal the scalar
// operation on lane i (C.SIMD.RULE.1) whichever backend is selected.
// Prints the selected backend, "VIOLATION: ..." and returns 1 when a lane is wrong, else returns 0.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstdint>
#include <cstdio>

int main()
{
    using namespace boost::safe_numbers;

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd\n");
#else
    std::printf("backend: array\n");
#endif

    const simd::vec<u32, 4> ua {std::array<std::uint32_t, 4> {1U, 2U, 3U, 4U}};
    const simd::vec<u32, 4> ub {u32 {40U}};
    const auto us {ua + ub};

    const simd::vec<i32, 4> ia {std::array<std::int32_t, 4> {-1, 2, -3, 4}};
    const simd::vec<i32, 4> ib {i32 {10}};
    const auto is {ia * ib};

    auto rc {0};
    for (int i {}; i < 4; ++i)
    {
        const auto want_u {u32 {static_cast<std::uint32_t>(i + 1)} + u32 {40U}};
        const auto want_i {ia[i] * i32 {10}};
        if (us[i] != want_u || is[i] != want_i)
        {
            std::printf("VIOLATION: lane %d differs from the scalar operation\n", i);
            rc = 1;
        }
    }

    return rc;
}
