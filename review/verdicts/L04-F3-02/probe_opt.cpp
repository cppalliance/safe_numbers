// Validator side experiment: does an optimizing build observably exploit the overflow?
// Not part of the minimized reproducer.
#include <boost/safe_numbers.hpp>
#include <climits>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

volatile std::uint32_t sink32;

// After the rotation, is a later test for INT_MIN still honored?
[[gnu::noinline]] int after_rotl(const u32 x, const int s)
{
    sink32 = static_cast<std::uint32_t>(rotl(x, s));
    if (s == INT_MIN)
    {
        return 1;
    }
    return 0;
}

[[gnu::noinline]] int after_rotr(const u32 x, const int s)
{
    sink32 = static_cast<std::uint32_t>(rotr(x, s));
    return s == INT_MIN ? 1 : 0;
}

[[gnu::noinline]] int after_rotl_neg(const u32 x, const int s)
{
    sink32 = static_cast<std::uint32_t>(rotl(x, s));
    return s < -INT_MAX ? 1 : 0;
}

int main()
{
    volatile int vs {INT_MIN};
    volatile std::uint32_t vx {0x12U};
    const int a {after_rotl(u32 {vx}, vs)};
    const int b {after_rotr(u32 {vx}, vs)};
    const int c {after_rotl_neg(u32 {vx}, vs)};
    std::printf("after_rotl=%d after_rotr=%d after_rotl_neg=%d (1 expected each)\n", a, b, c);
    return (a == 1 && b == 1 && c == 1) ? 0 : 1;
}
