// Runtime operands; an erroring operation dominated by an equality test on a runtime operand.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

int g_ok {0};

#ifdef CASE_A
// table-driven test of the documented exception, operands read at runtime
[[gnu::noinline]] void run(const std::vector<std::int32_t>& divisors, const i32 num)
{
    for (const auto raw : divisors)
    {
        const i32 den {raw};
        if (den == i32 {0})
        {
            try
            {
                static_cast<void>(num / den);
            }
            catch (const std::domain_error&)
            {
                ++g_ok;
            }
        }
        else
        {
            static_cast<void>(num / den);
        }
    }
}
#endif
#ifdef CASE_B
// addition at the maximum
[[gnu::noinline]] void run(const std::vector<std::int32_t>& values, const i32)
{
    for (const auto raw : values)
    {
        const i32 x {raw};
        if (x == i32 {INT32_MAX})
        {
            try
            {
                static_cast<void>(x + i32 {1});
            }
            catch (const std::overflow_error&)
            {
                ++g_ok;
            }
        }
    }
}
#endif
#ifdef CASE_C
// unsigned subtraction at zero
[[gnu::noinline]] void run(const std::vector<std::int32_t>& values, const i32)
{
    for (const auto raw : values)
    {
        const u32 x {static_cast<std::uint32_t>(raw)};
        if (x == u32 {0U})
        {
            try
            {
                static_cast<void>(x - u32 {1U});
            }
            catch (const std::underflow_error&)
            {
                ++g_ok;
            }
        }
    }
}
#endif
#ifdef CASE_D
// loop exit condition leaves the divisor at zero
[[gnu::noinline]] void run(const std::vector<std::int32_t>& values, const i32 num)
{
    i32 d {values.at(0)};
    while (d != i32 {0})
    {
        d = d / i32 {2};
    }
    try
    {
        static_cast<void>(num % d);
    }
    catch (const std::domain_error&)
    {
        ++g_ok;
    }
}
#endif
#ifdef CASE_E
// min / -1 with both operands compared
[[gnu::noinline]] void run(const std::vector<std::int32_t>& values, const i32 num)
{
    const i32 a {values.at(0)};
    const i32 b {values.at(1)};
    if (a == i32 {INT32_MIN} && b == i32 {-1})
    {
        try
        {
            static_cast<void>(a / b);
        }
        catch (const std::overflow_error&)
        {
            ++g_ok;
        }
    }
    (void)num;
}
#endif
#ifdef CASE_F
// strict type: the documented response is exit(EXIT_FAILURE); here guarded so never executed with 0
[[gnu::noinline]] void run(const std::vector<std::int32_t>& values, const i32)
{
    const strict_i32 a {values.at(0)};
    const strict_i32 b {values.at(1)};
    if (b == strict_i32 {0})
    {
        ++g_ok;
        static_cast<void>(a / b);
    }
}
#endif
#ifdef CASE_G
// shift
[[gnu::noinline]] void run(const std::vector<std::int32_t>& values, const i32)
{
    const u32 s {static_cast<std::uint32_t>(values.at(2))};
    if (s == u32 {32U})
    {
        try
        {
            static_cast<void>(u32 {1U} << s);
        }
        catch (const std::overflow_error&)
        {
            ++g_ok;
        }
    }
}
#endif

int main(int argc, char**)
{
    // values a compiler cannot know
    std::vector<std::int32_t> v {sn::opaque(0), sn::opaque(3), sn::opaque(32), sn::opaque(INT32_MAX)};
#ifdef CASE_E
    v = {sn::opaque(INT32_MIN), sn::opaque(-1)};
#endif
#ifdef CASE_D
    v = {sn::opaque(40)};
#endif
#ifdef CASE_F
    v = {sn::opaque(40), sn::opaque(5)};
    g_ok = 1;
#endif
    run(v, i32 {sn::opaque(argc + 9)});
    std::printf("ok=%d\n", g_ok);
    return g_ok == 1 ? 0 : 1;
}
