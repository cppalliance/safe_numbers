// Probe: application shapes (no test macros) with constant zero divisors.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if SHAPE == 1
// main, two independent conditionals, one handler around both
int main(int argc, char**)
{
    const u32 n {static_cast<unsigned>(argc)};
    u32 a {0U};
    u32 b {0U};
    try
    {
        if (argc > 1)
        {
            a = n / u32{0U};
        }
        if (argc > 2)
        {
            b = (n + n) / u32{0U};
        }
    }
    catch (const std::exception& e)
    {
        std::printf("built; threw: %s\n", e.what());
        return 0;
    }
    std::printf("built; %u %u\n", static_cast<unsigned>(a), static_cast<unsigned>(b));
    return 0;
}
#elif SHAPE == 2
// main, no exception handling: two independent conditionals
int main(int argc, char**)
{
    const u32 n {static_cast<unsigned>(argc)};
    u32 a {0U};
    u32 b {0U};
    if (argc > 1)
    {
        a = n / u32{0U};
    }
    if (argc > 2)
    {
        b = (n + n) / u32{0U};
    }
    std::printf("built; %u %u\n", static_cast<unsigned>(a), static_cast<unsigned>(b));
    return 0;
}
#elif SHAPE == 3
// external function: a likely fine division and an unlikely constant violation
u32 f(u32 n, bool rare)
{
    if (rare) [[unlikely]]
    {
        return n / u32{0U};
    }
    return n / u32{2U};
}
int main(int argc, char**)
{
    std::printf("built; %u\n", static_cast<unsigned>(f(u32{static_cast<unsigned>(argc)}, argc > 5)));
    return 0;
}
#elif SHAPE == 4
// main: three fine divisions by runtime values and one constant violation, no handlers
int main(int argc, char**)
{
    const u32 n {static_cast<unsigned>(argc)};
    const u32 q1 {u32{100U} / n};
    const u32 q2 {u32{200U} / (n + n)};
    const u32 q3 {u32{300U} / (n + u32{2U})};
    u32 bad {0U};
    if (argc > 3)
    {
        bad = q1 / u32{0U};
    }
    std::printf("built; %u %u %u %u\n", static_cast<unsigned>(q1), static_cast<unsigned>(q2), static_cast<unsigned>(q3), static_cast<unsigned>(bad));
    return 0;
}
#elif SHAPE == 5
// external function with two violations in the handlers of two catch blocks
void risky(int v);
u32 g(u32 n, int v)
{
    u32 r {n};
    try { risky(v); } catch (const std::runtime_error&) { r = n / u32{0U}; }
    try { risky(v + 1); } catch (const std::logic_error&) { r = (n + n) / u32{0U}; }
    return r;
}
void risky(int v) { if (v == 12345) { throw std::runtime_error("x"); } }
int main(int argc, char**)
{
    std::printf("built; %u\n", static_cast<unsigned>(g(u32{static_cast<unsigned>(argc)}, argc)));
    return 0;
}
#elif SHAPE == 6
// static init: two globals each initialized from a constant violation inside a noexcept(false) lambda
static u32 safe_div(u32 a, u32 b) { try { return a / b; } catch (const std::domain_error&) { return u32{0U}; } }
static const u32 g1 {safe_div(u32{10U}, u32{0U})};
static const u32 g2 {safe_div(u32{20U}, u32{0U})};
int main()
{
    std::printf("built; %u %u\n", static_cast<unsigned>(g1), static_cast<unsigned>(g2));
    return 0;
}
#endif
