// L07-F2-02 validator: the five below-midpoint pairs through the library, no harness header.
// Each constant-evaluated call must compile and equal FLT_MAX (static_assert); the same operands
// at runtime either return a value or throw. Exit 1 if any pair throws at runtime, else 0.
// GCC only: std::pow is not usable in constant expressions with Clang.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#define SN_PAIRS(F)                                \
    F(0x1.04c354p+0f, 0x1.2ccde2p+12f)             \
    F(0x1.04d6d8p+0f, 0x1.281beap+12f)             \
    F(0x1.08c4fep+0f, 0x1.4943bep+11f)             \
    F(0x1.0bc9a2p+0f, 0x1.ecb888p+10f)             \
    F(0x1.18a02ap+0f, 0x1.e30202p+9f)

#define SN_STATIC(X, Y) static_assert(static_cast<float>(pow(f32 {X}, f32 {Y})) == 0x1.fffffep+127f);
SN_PAIRS(SN_STATIC)

static auto runtime_throws(const float x, const float y) -> bool
{
    volatile float vx {x};
    volatile float vy {y};
    try
    {
        const f32 r {pow(f32 {vx}, f32 {vy})};
        std::printf("pow(f32{%a}, f32{%a}): constant FLT_MAX, runtime %a\n", static_cast<double>(x),
                    static_cast<double>(y), static_cast<double>(static_cast<float>(r)));
        return false;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("VIOLATION: pow(f32{%a}, f32{%a}): constant FLT_MAX, runtime throws std::overflow_error (%s)\n",
                    static_cast<double>(x), static_cast<double>(y), e.what());
        return true;
    }
}

int main()
{
    int violations {};
#define SN_RUN(X, Y) violations += runtime_throws(X, Y) ? 1 : 0;
    SN_PAIRS(SN_RUN)
    std::printf("%d of 5 pairs diverge\n", violations);
    return violations != 0 ? 1 : 0;
}
