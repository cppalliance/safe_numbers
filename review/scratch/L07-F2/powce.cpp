#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
using namespace boost::safe_numbers;

constexpr float X {0x1.04c354p+0f};
constexpr float Y {0x1.2ccde2p+12f};

template <bool IsConstant>
constexpr float constant_value()
{
    if constexpr (IsConstant)
    {
        constexpr f32 c {pow(f32 {X}, f32 {Y})};
        return static_cast<float>(c);
    }
    else
    {
        return 0.0f;
    }
}

int main()
{
    const bool is_const {SN_IS_CONSTANT(pow(f32 {X}, f32 {Y}))};
    std::printf("constant expression: %d", is_const);
    if (is_const) { std::printf(", value %a", static_cast<double>(constant_value<SN_IS_CONSTANT(pow(f32 {X}, f32 {Y}))>())); }
    std::printf("\n");
    try
    {
        const f32 r {pow(f32 {sn::opaque(X)}, f32 {sn::opaque(Y)})};
        std::printf("runtime: value %a\n", static_cast<double>(static_cast<float>(r)));
    }
    catch (const std::overflow_error& e)
    {
        std::printf("runtime: std::overflow_error \"%s\"\n", e.what());
    }
    try
    {
        const f32 r {pow(f32 {X}, f32 {Y})};
        std::printf("runtime, literal operands: value %a\n", static_cast<double>(static_cast<float>(r)));
    }
    catch (const std::overflow_error& e)
    {
        std::printf("runtime, literal operands: std::overflow_error \"%s\"\n", e.what());
    }
    std::printf("bare std::pow(float, float) on runtime operands: %a\n", static_cast<double>(std::pow(sn::opaque(X), sn::opaque(Y))));
    return 0;
}
