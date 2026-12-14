// L04-F1-02: float operations whose policy promises a value (a value-returning handler, overflowing_*,
// sat_f32/sat_f64) are not constant expressions when the IEEE result is not finite, although the same
// calls return that value at runtime and C.POLICY.CONSTEXPR.1 says they work in constant expressions.
// Prints "VIOLATION: ..." and returns 1 when a subject call is not a constant expression.

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <utility>

using namespace boost::safe_numbers;

// The documented wrapping handler (policies.adoc): returns the fallback, never throws
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_f64 = basic_f64<wrapping_handler>;
using wrap_u8 = basic_u8<wrapping_handler>;

constexpr double dmax {std::numeric_limits<double>::max()};
constexpr double dinf {std::numeric_limits<double>::infinity()};
constexpr double dnan {std::numeric_limits<double>::quiet_NaN()};
constexpr float fmax_f {std::numeric_limits<float>::max()};

constexpr std::uint64_t inf_bits {0x7ff0000000000000ULL};

constexpr bool is_nan_bits(const std::uint64_t b)
{
    return (b & 0x7fffffffffffffffULL) > inf_bits;
}

// Bits of the value widened to double (exact for float; infinity and NaN keep their class)
template <class T>
std::uint64_t bits_of(const T v)
{
    return std::bit_cast<std::uint64_t>(static_cast<double>(static_cast<typename T::basis_type>(v)));
}

struct row
{
    const char* what;
    bool is_constant;
    bool runtime_ok;
};

int main()
{
    // Controls: finite results, and the integer analogs the docs show, are constant expressions
    static_assert(SN_IS_CONSTANT(overflowing_add(f64 {1.0}, f64 {2.0})));
    static_assert(SN_IS_CONSTANT(sat_f64 {1.0} + sat_f64 {2.0}));
    static_assert(SN_IS_CONSTANT(wrap_f64 {1.0} / wrap_f64 {2.0}));
    static_assert(SN_IS_CONSTANT(sat_u8 {255} + sat_u8 {1}));
    static_assert(SN_IS_CONSTANT(wrap_u8 {255} + wrap_u8 {1}));
    static_assert(SN_IS_CONSTANT(overflowing_add(u8 {255}, u8 {1})));
    // Control: a non-finite operand alone does not stop constant evaluation
    static_assert(SN_IS_CONSTANT(f64 {dinf} == f64 {dinf}));
    static_assert(SN_IS_CONSTANT(f64 {dnan} == f64 {dnan}));

    const auto o_max {sn::opaque(dmax)};
    const auto o_one {sn::opaque(1.0)};
    const auto o_zero {sn::opaque(0.0)};
    const auto o_nan {sn::opaque(dnan)};
    const auto o_inf {sn::opaque(dinf)};

    const auto rt_ovf_add {overflowing_add(f64 {o_max}, f64 {o_max})};
    const auto rt_ovf_div {overflowing_div(f64 {o_one}, f64 {o_zero})};
    const auto rt_ovf_nan {overflowing_add(f64 {o_nan}, f64 {o_one})};
    const auto rt_ovf_sub {overflowing_sub(f64 {o_inf}, f64 {o_inf})};

    const row rows[] {
        // overflow of finite operands
        {"wrapping handler: basic_f64<H>{max} + basic_f64<H>{max}", SN_IS_CONSTANT(wrap_f64 {dmax} + wrap_f64 {dmax}),
         bits_of(wrap_f64 {o_max} + wrap_f64 {o_max}) == inf_bits},
        {"overflowing_add(f64{max}, f64{max})", SN_IS_CONSTANT(overflowing_add(f64 {dmax}, f64 {dmax})),
         bits_of(rt_ovf_add.first) == inf_bits && rt_ovf_add.second},
        {"sat_f64{max} + sat_f64{max}", SN_IS_CONSTANT(sat_f64 {dmax} + sat_f64 {dmax}),
         bits_of(sat_f64 {o_max} + sat_f64 {o_max}) == inf_bits},
        {"sat_f32{max} * sat_f32{2}", SN_IS_CONSTANT(sat_f32 {fmax_f} * sat_f32 {2.0F}),
         bits_of(sat_f32 {sn::opaque(fmax_f)} * sat_f32 {sn::opaque(2.0F)}) == inf_bits},
        // division by zero
        {"wrapping handler: basic_f64<H>{1} / basic_f64<H>{0}", SN_IS_CONSTANT(wrap_f64 {1.0} / wrap_f64 {0.0}),
         bits_of(wrap_f64 {o_one} / wrap_f64 {o_zero}) == inf_bits},
        {"overflowing_div(f64{1}, f64{0})", SN_IS_CONSTANT(overflowing_div(f64 {1.0}, f64 {0.0})),
         bits_of(rt_ovf_div.first) == inf_bits && rt_ovf_div.second},
        {"sat_f64{1} / sat_f64{0}", SN_IS_CONSTANT(sat_f64 {1.0} / sat_f64 {0.0}),
         bits_of(sat_f64 {o_one} / sat_f64 {o_zero}) == inf_bits},
        // quiet NaN operand
        {"wrapping handler: basic_f64<H>{NaN} + basic_f64<H>{1}", SN_IS_CONSTANT(wrap_f64 {dnan} + wrap_f64 {1.0}),
         is_nan_bits(bits_of(wrap_f64 {o_nan} + wrap_f64 {o_one}))},
        {"overflowing_add(f64{NaN}, f64{1})", SN_IS_CONSTANT(overflowing_add(f64 {dnan}, f64 {1.0})),
         is_nan_bits(bits_of(rt_ovf_nan.first)) && rt_ovf_nan.second},
        {"sat_f64{NaN} + sat_f64{1}", SN_IS_CONSTANT(sat_f64 {dnan} + sat_f64 {1.0}),
         is_nan_bits(bits_of(sat_f64 {o_nan} + sat_f64 {o_one}))},
        // indeterminate form
        {"overflowing_sub(f64{inf}, f64{inf})", SN_IS_CONSTANT(overflowing_sub(f64 {dinf}, f64 {dinf})),
         is_nan_bits(bits_of(rt_ovf_sub.first)) && rt_ovf_sub.second},
    };

    auto bad {0};
    for (const auto& r : rows)
    {
        if (!r.runtime_ok)
        {
            std::printf("VIOLATION: %s: unexpected runtime result\n", r.what);
            ++bad;
        }
        else if (!r.is_constant)
        {
            std::printf("VIOLATION: %s is not a constant expression; at runtime it returns the IEEE value without error\n",
                        r.what);
            ++bad;
        }
    }

    if (bad == 0)
    {
        std::printf("ok: every value-returning float form is a constant expression\n");
    }
    return bad == 0 ? 0 : 1;
}
