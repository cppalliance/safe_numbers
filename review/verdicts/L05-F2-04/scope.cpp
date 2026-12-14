// L05-F2-04 validator scope probes. No harness headers. Select one shape with -DV=<n>.
// Every shape except V=1 is valid code: no executed operation fails, and main returns 0.
// Build with -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, with and without -fsanitize=address.
//
//  V  shape                                                   exact result
//  1  0_u32 - 5_u32 (true positive: must NOT build)           n/a
//  2  abs_diff(5_u32, 0_u32)                                  5
//  3  abs_diff(5_u32, 5_u32) (no arm can underflow)           0
//  4  limit > used ? limit - used : 0 on (100, 4096)          0
//  5  abs_diff on namespace-scope constexpr constants         5
//  6  count != 0 ? total / count : 0 on (100, 0)              0
//  7  count > 0 ? total / count : 0 on (100, 0)               0
//  8  abs_diff reached through one more inlined function      5
//  9  a < 100 ? a + b : a on u8 (200, 100)                    200
// 10  ternary written directly in main on literals            5
// 11  abs_diff on local const variables                       5
// 12  abs_diff with one runtime operand                       5

#include <boost/safe_numbers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

inline constexpr auto k_lo {0_u32};
inline constexpr auto k_hi {5_u32};

inline auto headroom(const u32 limit, const u32 used) -> u32
{
    return limit > used ? limit - used : 0_u32;
}

inline auto safe_ratio_ne(const u32 total, const u32 count) -> u32
{
    return count != 0_u32 ? total / count : 0_u32;
}

inline auto safe_ratio_gt(const u32 total, const u32 count) -> u32
{
    return count > 0_u32 ? total / count : 0_u32;
}

inline auto outer(const u32 x) -> u32
{
    return abs_diff(x, 5_u32);
}

inline auto guarded_add(const u8 a, const u8 b) -> u8
{
    return a < 100_u8 ? a + b : a;
}

int main()
{
#if V == 1
    const auto got {0_u32 - 5_u32};
    return got == u32 {0U} ? 0 : 1;
#elif V == 2
    const auto got {abs_diff(5_u32, 0_u32)};
    return got == u32 {5U} ? 0 : 1;
#elif V == 3
    const auto got {abs_diff(5_u32, 5_u32)};
    return got == u32 {0U} ? 0 : 1;
#elif V == 4
    const auto got {headroom(100_u32, 4096_u32)};
    return got == u32 {0U} ? 0 : 1;
#elif V == 5
    const auto got {abs_diff(k_lo, k_hi)};
    return got == u32 {5U} ? 0 : 1;
#elif V == 6
    const auto got {safe_ratio_ne(100_u32, 0_u32)};
    return got == u32 {0U} ? 0 : 1;
#elif V == 7
    const auto got {safe_ratio_gt(100_u32, 0_u32)};
    return got == u32 {0U} ? 0 : 1;
#elif V == 8
    const auto got {outer(0_u32)};
    return got == u32 {5U} ? 0 : 1;
#elif V == 9
    const auto got {guarded_add(200_u8, 100_u8)};
    return got == u8 {std::uint8_t {200}} ? 0 : 1;
#elif V == 10
    const auto got {0_u32 > 5_u32 ? 0_u32 - 5_u32 : 5_u32 - 0_u32};
    return got == u32 {5U} ? 0 : 1;
#elif V == 11
    const auto lo {0_u32};
    const auto hi {5_u32};
    const auto got {abs_diff(lo, hi)};
    return got == u32 {5U} ? 0 : 1;
#elif V == 12
    volatile std::uint32_t raw {0U};
    const auto got {abs_diff(u32 {raw}, 5_u32)};
    return got == u32 {5U} ? 0 : 1;
#else
#  error "define V (1 to 12)"
#endif
}
