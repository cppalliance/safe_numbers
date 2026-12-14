// L07-F2-02 validator minimization. No harness header.
// pow(f32{x}, f32{y}) with x = 0x1.04c354p+0f, y = 0x1.2ccde2p+12f.
// The exact x^y is 9.7e-4 ulp below the midpoint 0x1.ffffffp+127 (exact_check.cpp), so the
// correctly rounded float result is FLT_MAX = 0x1.fffffep+127f.
//
// Exit 0: constant evaluation and runtime agree on error versus value (or the call is not
//         usable in constant expressions and SN_SKIP_CONSTEXPR was defined).
// Exit 1: constant evaluation returned a value and runtime threw.
// Build with -DSN_SKIP_CONSTEXPR where std::pow is not constexpr (Clang).

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include <cmath>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef SN_SKIP_CONSTEXPR
// Constant evaluation: this compiles only if the call is a constant expression with this value
constexpr f32 folded {pow(f32 {0x1.04c354p+0f}, f32 {0x1.2ccde2p+12f})};
static_assert(static_cast<float>(folded) == 0x1.fffffep+127f);

// Control one ulp of y lower: 151 ulp under the midpoint, finite in both contexts
constexpr f32 folded_control {pow(f32 {0x1.04c354p+0f}, f32 {0x1.2ccde0p+12f})};
static_assert(static_cast<float>(folded_control) == 0x1.fffedp+127f);
#endif

// 0: returned a finite value; 1: threw std::overflow_error; 2: anything else
static auto runtime_outcome(const float x, const float y, float& value) -> int
{
    volatile float vx {x};
    volatile float vy {y};
    try
    {
        const f32 r {pow(f32 {vx}, f32 {vy})};
        value = static_cast<float>(r);
        return 0;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("  runtime threw std::overflow_error: %s\n", e.what());
        return 1;
    }
    catch (...)
    {
        return 2;
    }
}

int main()
{
    volatile float bx {0x1.04c354p+0f};
    volatile float by {0x1.2ccde2p+12f};
    const float bare {std::pow(static_cast<float>(bx), static_cast<float>(by))};
    std::printf("bare std::pow(float, float) on runtime operands: %a\n", static_cast<double>(bare));

    float control_value {};
    const int control {runtime_outcome(0x1.04c354p+0f, 0x1.2ccde0p+12f, control_value)};
    std::printf("control: runtime outcome %d value %a\n", control, static_cast<double>(control_value));
    if (control != 0 || control_value != 0x1.fffedp+127f)
    {
        std::printf("control failed: the test is not valid on this platform\n");
        return 2;
    }

    float value {};
    const int rt {runtime_outcome(0x1.04c354p+0f, 0x1.2ccde2p+12f, value)};

#ifdef SN_SKIP_CONSTEXPR
    std::printf("constant evaluation not compared (SN_SKIP_CONSTEXPR); runtime outcome %d value %a\n",
                rt, static_cast<double>(value));
    return 0;
#else
    if (rt == 1)
    {
        std::printf("VIOLATION: constant evaluation returned f32{0x1.fffffep+127}; runtime threw std::overflow_error\n");
        return 1;
    }
    if (rt == 0)
    {
        std::printf("agree: constant evaluation 0x1.fffffep+127, runtime %a\n", static_cast<double>(value));
        return 0;
    }
    return 2;
#endif
}
