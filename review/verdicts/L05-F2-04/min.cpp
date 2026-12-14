// L05-F2-04 validator minimization. No harness headers.
// Every call below is valid: the exact result is representable and no executed operation fails.
// Expected: the TU builds in every optimized mode and main returns 0.
// Build with -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -fsanitize=address to see the violation.
//
// MIN_CASE (default 1):
//   1  abs_diff(0_u32, 5_u32)                         library function, literal operands
//   2  abs_diff(u32 {0U}, u32 {5U})                   same values, brace-initialized (scope probe)
//   3  user ternary a > b ? a - b : b - a on 0_u32, 5_u32
//   4  user if/else with the same guard on 0_u32, 5_u32

#include <boost/safe_numbers.hpp>
#include <cstdio>

#ifndef MIN_CASE
#  define MIN_CASE 1
#endif

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

namespace
{

inline auto user_ternary(const u32 a, const u32 b) -> u32
{
    return a > b ? a - b : b - a;
}

inline auto user_if_else(const u32 a, const u32 b) -> u32
{
    if (a > b)
    {
        return a - b;
    }
    else
    {
        return b - a;
    }
}

} // namespace

int main()
{
#if MIN_CASE == 1
    const auto got {abs_diff(0_u32, 5_u32)};
#elif MIN_CASE == 2
    const auto got {abs_diff(u32 {0U}, u32 {5U})};
#elif MIN_CASE == 3
    const auto got {user_ternary(0_u32, 5_u32)};
#elif MIN_CASE == 4
    const auto got {user_if_else(0_u32, 5_u32)};
#else
#  error "MIN_CASE must be 1 to 4"
#endif

    // |0 - 5| == 5
    if (got != u32 {5U})
    {
        std::printf("VIOLATION: case %d returned a wrong value\n", MIN_CASE);
        return 1;
    }

    std::printf("ok: case %d == 5\n", MIN_CASE);
    return 0;
}
