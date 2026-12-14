// Valid code: a helper that guards the failing case, called with constant operands.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

int g_n {0};
template <typename X> [[gnu::noinline]] void sink(const X&) { ++g_n; }

// a zero count yields zero instead of dividing
constexpr auto ratio_or_zero(const u32 total, const u32 count) -> u32
{
    return count != u32 {0U} ? total / count : u32 {0U};
}
constexpr auto sratio_or_zero(const i32 total, const i32 count) -> i32
{
    return count != i32 {0} ? total / count : i32 {0};
}
// the smaller value is subtracted from the larger one
constexpr auto distance(const u32 a, const u32 b) -> u32
{
    return a > b ? a - b : b - a;
}
// a count past the width yields zero
constexpr auto shl_or_zero(const u32 v, const u32 count) -> u32
{
    return count < u32 {32U} && v == u32 {0U} ? v << count : u32 {0U};
}
// MIN / -1 yields MAX
constexpr auto sdiv_clamped(const i32 a, const i32 b) -> i32
{
    return (a == std::numeric_limits<i32>::min() && b == i32 {-1}) ? std::numeric_limits<i32>::max() : a / b;
}
// remainder with a zero divisor yields the dividend
constexpr auto mod_or_self(const u64 a, const u64 b) -> u64
{
    return b == u64 {0U} ? a : a % b;
}

#if V == 1
void f() { sink(ratio_or_zero(100_u32, 0_u32)); }
#elif V == 2
void f() { sink(ratio_or_zero(u32 {100U}, u32 {0U})); }
#elif V == 3
void f() { sink(sratio_or_zero(100_i32, 0_i32)); }
#elif V == 4
void f() { sink(distance(0_u32, 5_u32)); }
#elif V == 5
void f() { sink(distance(u32 {0U}, u32 {5U})); }
#elif V == 6
void f() { sink(sdiv_clamped(std::numeric_limits<i32>::min(), i32 {-1})); }
#elif V == 7
void f() { sink(mod_or_self(7_u64, 0_u64)); }
#elif V == 8
void f() { sink(ratio_or_zero(std::numeric_limits<u32>::max(), std::numeric_limits<u32>::min())); }
#elif V == 9
void f() { const auto total {100_u32}; const auto count {0_u32}; sink(ratio_or_zero(total, count)); }
#elif V == 10
void f() { sink(sratio_or_zero(i32 {100}, i32 {0})); }
#endif

int main()
{
    f();
    std::puts("ok");
    return 0;
}
