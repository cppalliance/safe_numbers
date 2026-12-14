// Probe: is the bounded type needed, or does any range reach the guard?
// PROBE 1: a loop over failing counts, each shift caught (a test written with runtime operands)
// PROBE 2: a range test in user code (external-linkage function, unknown c)
// PROBE 3: bounded count, shift inside try/catch (the test shape of compile_time_checks.adoc:97-98)
// PROBE 4: control, plain u32 count with no range information
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if PROBE == 1
int count_throws(const u32 x, const std::uint32_t first, const std::uint32_t last)
{
    auto n {0};
    for (auto c {first}; c < last; ++c)
    {
        if (c < 32U)
        {
            continue;
        }
        try
        {
            static_cast<void>(x << u32 {c});
        }
        catch (const std::overflow_error&)
        {
            ++n;
        }
    }
    return n;
}
int main(int argc, char**)
{
    return count_throws(u32 {static_cast<std::uint32_t>(argc)}, static_cast<std::uint32_t>(29 + argc), static_cast<std::uint32_t>(39 + argc)) == 8 ? 0 : 1;
}
#elif PROBE == 2
u32 f(const u32 x, const u32 c)
{
    if (c >= u32 {40U})
    {
        return x << c;
    }
    return x;
}
int main(int argc, char**)
{
    return f(u32 {static_cast<std::uint32_t>(6 + argc)}, u32 {static_cast<std::uint32_t>(argc)}) == u32 {7U} ? 0 : 1;
}
#elif PROBE == 3
bool shift_throws(const u32 x, const bounded_uint<40U, 50U> count)
{
    try
    {
        static_cast<void>(x << static_cast<u32>(count));
        return false;
    }
    catch (const std::overflow_error&)
    {
        return true;
    }
}
int main(int argc, char**)
{
    return shift_throws(u32 {static_cast<std::uint32_t>(argc)}, bounded_uint<40U, 50U> {static_cast<std::uint8_t>(44 + argc)}) ? 0 : 1;
}
#elif PROBE == 4
bool shift_throws(const u32 x, const u32 count)
{
    try
    {
        static_cast<void>(x << count);
        return false;
    }
    catch (const std::overflow_error&)
    {
        return true;
    }
}
int main(int argc, char**)
{
    return shift_throws(u32 {static_cast<std::uint32_t>(argc)}, u32 {static_cast<std::uint32_t>(44 + argc)}) ? 0 : 1;
}
#endif
