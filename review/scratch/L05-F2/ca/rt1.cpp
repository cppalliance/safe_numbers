// Runtime operands; the zero divisor is tested before the division, which is left to report it.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

int g_zero_divisors {0};

#ifdef CASE_A
[[gnu::noinline]] i32 ratio(const i32 num, const i32 den)
{
    if (den == i32 {0})
    {
        ++g_zero_divisors;
    }
    return num / den;
}
#endif
#ifdef CASE_B
[[gnu::noinline]] u32 ratio(const u32 num, const u32 den)
{
    if (den == u32 {0U})
    {
        ++g_zero_divisors;
    }
    return num / den;
}
#endif
#ifdef CASE_C
[[gnu::noinline]] i32 ratio(const i32 num, const i32 den)
{
    if (den == i32 {0})
    {
        ++g_zero_divisors;
    }
    return num % den;
}
#endif
#ifdef CASE_D
// overflow counted, then left to the operator
[[gnu::noinline]] i32 ratio(const i32 num, const i32 den)
{
    if (num == i32 {INT32_MIN} && den == i32 {-1})
    {
        ++g_zero_divisors;
    }
    return num / den;
}
#endif
#ifdef CASE_E
[[gnu::noinline]] u8 ratio(const u8 num, const u8 den)
{
    if (num == u8 {255} && den == u8 {1})
    {
        ++g_zero_divisors;
    }
    return num + den;
}
#endif

int main()
{
    try
    {
#if defined(CASE_B)
        const auto r {ratio(u32 {sn::opaque(10U)}, u32 {sn::opaque(0U)})};
#elif defined(CASE_E)
        const auto r {ratio(u8 {sn::opaque(std::uint8_t {255})}, u8 {sn::opaque(std::uint8_t {1})})};
#elif defined(CASE_D)
        const auto r {ratio(i32 {sn::opaque(INT32_MIN)}, i32 {sn::opaque(-1)})};
#else
        const auto r {ratio(i32 {sn::opaque(10)}, i32 {sn::opaque(0)})};
#endif
        (void)r;
        std::printf("no exception\n");
        return 2;
    }
    catch (const std::exception& e)
    {
        std::printf("caught: %s (count %d)\n", e.what(), g_zero_divisors);
    }
    return g_zero_divisors == 1 ? 0 : 3;
}
