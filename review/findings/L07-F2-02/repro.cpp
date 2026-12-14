// L07-F2-02: pow on f32 at the overflow frontier. In constant evaluation the call returns
// f32{FLT_MAX} (the correctly rounded result); the same call on runtime operands throws
// std::overflow_error, because the platform's powf returns +inf for these arguments.
// C.CMATH.VALUE.2: an error in one of the two contexts where the other returns a value is a finding.
//
// Constant evaluation of the cmath wrappers needs a compiler whose std::pow is usable in constant
// expressions (GCC). Where it is not (Clang), the comparison does not apply and the program returns 0.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

// Value of L() when it is a constant expression; the second overload is chosen when it is not.
template <auto L>
    requires sn::constant_evaluable<L>
constexpr auto constant_value(int) -> float
{
    constexpr auto v {L()};
    return static_cast<float>(v);
}

template <auto L>
constexpr auto constant_value(long) -> float
{
    return 0.0f;
}

struct outcome
{
    bool threw {};
    float value {};
    std::string what {};
};

// The wrapper on operands the optimizer can not see
[[gnu::noinline]] auto runtime_pow(const float x, const float y) -> outcome
{
    outcome out {};
    try
    {
        out.value = static_cast<float>(pow(f32 {sn::opaque(x)}, f32 {sn::opaque(y)}));
    }
    catch (const std::overflow_error& e)
    {
        out.threw = true;
        out.what = std::string {"std::overflow_error \""} + e.what() + "\"";
    }
    catch (const std::exception& e)
    {
        out.threw = true;
        out.what = std::string {"another exception \""} + e.what() + "\"";
    }
    return out;
}

static int g_violations {};
static int g_constant {};

// X and Y are float literals: the constant side uses them as constants, the runtime side through sn::opaque
#define SN_CASE(X, Y)                                                                                              \
    {                                                                                                              \
        const bool is_constant {SN_IS_CONSTANT(pow(f32 {X}, f32 {Y}))};                                            \
        const float cv {constant_value<[] { return pow(f32 {X}, f32 {Y}); }>(0)};                                  \
        const outcome rt {runtime_pow(X, Y)};                                                                      \
        if (SN_IS_CONSTANT(std::pow(X, Y)))                                                                        \
        {                                                                                                          \
            /* the bare twin: std::pow(float, float) in constant evaluation and on runtime operands */             \
            std::printf("NOTE: std::pow(%s, %s): constant evaluation %a, runtime %a\n", #X, #Y,                    \
                        static_cast<double>(constant_value<[] { return std::pow(X, Y); }>(0)),                     \
                        static_cast<double>(std::pow(sn::opaque(X), sn::opaque(Y))));                              \
        }                                                                                                          \
        if (is_constant)                                                                                           \
        {                                                                                                          \
            ++g_constant;                                                                                          \
            if (rt.threw)                                                                                          \
            {                                                                                                      \
                ++g_violations;                                                                                    \
                std::printf("VIOLATION: pow(f32{%s}, f32{%s}): constant evaluation returns %a; "                   \
                            "runtime throws %s (std::pow(float, float) on the same operands: %a)\n",               \
                            #X, #Y, static_cast<double>(cv), rt.what.c_str(),                                      \
                            static_cast<double>(std::pow(sn::opaque(X), sn::opaque(Y))));                          \
            }                                                                                                      \
            else if (rt.value != cv)                                                                               \
            {                                                                                                      \
                std::printf("NOTE: pow(f32{%s}, f32{%s}): constant %a, runtime %a (value difference only)\n",      \
                            #X, #Y, static_cast<double>(cv), static_cast<double>(rt.value));                       \
            }                                                                                                      \
        }                                                                                                          \
        else if (!rt.threw)                                                                                        \
        {                                                                                                          \
            std::printf("NOTE: pow(f32{%s}, f32{%s}) is not a constant expression here; runtime returns %a\n",     \
                        #X, #Y, static_cast<double>(rt.value));                                                    \
        }                                                                                                          \
        else                                                                                                       \
        {                                                                                                          \
            std::printf("NOTE: pow(f32{%s}, f32{%s}) is not a constant expression here; runtime throws %s\n",      \
                        #X, #Y, rt.what.c_str());                                                                  \
        }                                                                                                          \
    }

int main()
{
    // Controls: far from the frontier both contexts agree
    SN_CASE(2.0f, 10.0f)
    SN_CASE(0x1.04c354p+0f, 0x1.2ccde0p+12f)

    // Exact results just below the rounding midpoint 0x1.ffffffp+127: the correctly rounded result is FLT_MAX
    SN_CASE(0x1.04c354p+0f, 0x1.2ccde2p+12f)
    SN_CASE(0x1.04d6d8p+0f, 0x1.281beap+12f)
    SN_CASE(0x1.08c4fep+0f, 0x1.4943bep+11f)
    SN_CASE(0x1.0bc9a2p+0f, 0x1.ecb888p+10f)
    SN_CASE(0x1.18a02ap+0f, 0x1.e30202p+9f)

    // The reverse case, printed as a NOTE only: the exact result is above the midpoint (it rounds to +inf),
    // the compiler does not fold the call, and the platform function returns FLT_MAX at runtime
    SN_CASE(0x1.0006eap+0f, 0x1.9aa72cp+19f)

    if (g_constant == 0)
    {
        std::printf("not applicable: std::pow is not usable in constant expressions with this compiler (C.CMATH.CONSTEXPR.1)\n");
        return 0;
    }
    if (g_violations != 0)
    {
        std::printf("%d violations\n", g_violations);
        return 1;
    }
    std::printf("contract holds: constant evaluation and runtime agree on error versus value\n");
    return 0;
}
