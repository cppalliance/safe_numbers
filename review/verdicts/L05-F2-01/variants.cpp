// Validator probes for L05-F2-01. SN_V selects one shape. Every operand is derived from argc.
// Each shape is valid with the macro off: the documented exception is thrown and caught in main.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if SN_V == 1
// range only: neither operand is a constant, the relation a < b dominates
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (a < b)
    {
        return a - b;
    }
    return a;
}
#elif SN_V == 2
// range only: runtime lhs, count >= 32
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (b >= u32 {32U})
    {
        return a << b;
    }
    return a;
}
#elif SN_V == 3
// comparison does not dominate: log, then subtract
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (a == u32 {0U})
    {
        std::puts("a is zero");
    }
    return a - u32 {1U} + b - b;
}
#elif SN_V == 4
// comparison does not dominate: log, then divide
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (b == u32 {0U})
    {
        std::puts("b is zero");
    }
    return a / b;
}
#elif SN_V == 5
// range: divisor below 1
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (b < u32 {1U})
    {
        return a / b;
    }
    return a;
}
#elif SN_V == 6
// the docs' own "fine" example, unchanged
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    return a / b;
}
#elif SN_V == 7
// the claim's shape with the documented test macro idea: plain if, no try in the function
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (b == u32 {0U})
    {
        return a / b;
    }
    return a;
}
#elif SN_V == 8
// range only, addition: neither operand constant
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    if (a > u32 {0x80000000U} && b > u32 {0x80000000U})
    {
        return a + b;
    }
    return a;
}
#elif SN_V == 9
// switch on the raw value
[[gnu::noipa]] u32 probe(const u32 a, const u32 b)
{
    switch (static_cast<std::uint32_t>(b))
    {
        case 0U:
            return a / b;
        default:
            return a;
    }
}
#endif

int main(int argc, char**)
{
    const u32 a {static_cast<std::uint32_t>(argc - 1)};
    const u32 b {static_cast<std::uint32_t>(argc - 1)};
    try
    {
        static_cast<void>(probe(a, b));
    }
    catch (const std::exception& e)
    {
        std::printf("caught: %s\n", e.what());
    }
    return 0;
}
