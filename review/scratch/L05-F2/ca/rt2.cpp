// Runtime operands; the erroring operation is dominated by an equality test on the operand.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

int g_count {0};

#ifdef CASE_A
[[gnu::noinline]] i32 f(const i32 num, const i32 den)
{
    if (den == i32 {0})
    {
        ++g_count;
        return num / den;   // reports the error through the documented exception
    }
    return num / den;
}
#endif
#ifdef CASE_B
[[gnu::noinline]] u32 f(const u32 num, const u32 den)
{
    if (den == u32 {0U})
    {
        ++g_count;
        return num / den;
    }
    return num / den;
}
#endif
#ifdef CASE_C
// switch on the raw value
[[gnu::noinline]] i32 f(const i32 num, const i32 den)
{
    switch (static_cast<std::int32_t>(den))
    {
        case 0:
            ++g_count;
            [[fallthrough]];
        case 1:
        case 2:
            return num % den;
        default:
            return num;
    }
}
#endif
#ifdef CASE_D
// loop whose first iteration has a zero divisor
[[gnu::noinline]] i32 f(const i32 num, const i32)
{
    i32 acc {0};
    for (std::int32_t d {0}; d < 4; ++d)
    {
        try
        {
            acc += num / i32 {d};
        }
        catch (const std::domain_error&)
        {
            ++g_count;
        }
    }
    if (g_count == 1) { throw std::domain_error("x"); }
    return acc;
}
#endif
#ifdef CASE_E
// table lookup with a constant table containing a zero
constexpr std::int32_t table[] {4, 2, 0, 1};
[[gnu::noinline]] i32 f(const i32 num, const i32 idx)
{
    const auto d {i32 {table[static_cast<std::int32_t>(idx) & 3]}};
    if (d == i32 {0}) { ++g_count; }
    return num / d;
}
#endif
#ifdef CASE_F
// std::min / clamp style producing a known-zero on one path
[[gnu::noinline]] i32 f(const i32 num, const i32 den)
{
    const i32 d {den < i32 {0} ? i32 {0} : den};
    if (d == i32 {0}) { ++g_count; }
    return num / d;
}
#endif

int main()
{
    try
    {
#if defined(CASE_B)
        const auto r {f(u32 {sn::opaque(10U)}, u32 {sn::opaque(0U)})};
#elif defined(CASE_E)
        const auto r {f(i32 {sn::opaque(10)}, i32 {sn::opaque(2)})};
#elif defined(CASE_F)
        const auto r {f(i32 {sn::opaque(10)}, i32 {sn::opaque(-5)})};
#else
        const auto r {f(i32 {sn::opaque(10)}, i32 {sn::opaque(0)})};
#endif
        (void)r;
        std::printf("no exception\n");
        return 2;
    }
    catch (const std::exception& e)
    {
        std::printf("caught: %s (count %d)\n", e.what(), g_count);
    }
    return g_count == 1 ? 0 : 3;
}
