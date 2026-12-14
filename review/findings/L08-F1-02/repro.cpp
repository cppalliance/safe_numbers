// L08-F1-02: simd::min, simd::max and simd::select on float lanes when one operand is a
// compile time constant vector (C.SIMD.FLOAT.2).
//
// Documented results (doc/modules/ROOT/pages/simd.adoc:333-334): lane i of min and max is
// std::min and std::max of lane i, "min(a, b) and max(a, b) return a when the lanes are unordered
// or equal (for example -0.0 and +0.0)"; select returns the chosen lane bit for bit.
// Every expected lane below is written as a bit pattern, and the same expression is also evaluated
// in constant evaluation (static_assert), so no reference value is computed at runtime.
// Prints "VIOLATION: ..." and returns 1 when a runtime lane differs from the documented lane.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"

#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::f32;

using V = simd::vec<f32, 4>;
using lanes_t = std::array<float, 4>;
using bits_t = std::array<std::uint32_t, 4>;

constexpr auto bits_of(const V& v) -> bits_t
{
    bits_t res {};
    for (int i {}; i < 4; ++i)
    {
        res[static_cast<std::size_t>(i)] = std::bit_cast<std::uint32_t>(static_cast<float>(v[i]));
    }
    return res;
}

constexpr float snan {std::numeric_limits<float>::signaling_NaN()};

// Operands: every lane is an ordinary value in the first three checks
constexpr lanes_t neg_zero_lanes {-0.0F, 1.0F, -2.0F, -0.0F};
constexpr lanes_t pos_zero_lanes {0.0F, -1.0F, 2.0F, 0.0F};
constexpr lanes_t snan_lanes {snan, 0.5F, -0.5F, snan};

// The operations, written once and used in constant evaluation and at runtime
constexpr auto min_zero_v(const V& v) -> V { return simd::min(V{f32{0.0F}}, v); }
constexpr auto max_negzero_v(const V& v) -> V { return simd::max(V{f32{-0.0F}}, v); }
constexpr auto select_less(const V& v) -> V { const V zero {f32{0.0F}}; return simd::select(v < zero, v, zero); }
constexpr auto min_one_v(const V& v) -> V { return simd::min(V{f32{1.0F}}, v); }
constexpr auto select_greater(const V& v) -> V { const V zero {f32{0.0F}}; return simd::select(v > zero, v, zero); }

// Documented lanes
constexpr bits_t want_min_zero {0x00000000U, 0x00000000U, 0xC0000000U, 0x00000000U};      // a = +0.0 where the lanes are equal
constexpr bits_t want_max_negzero {0x80000000U, 0x80000000U, 0x40000000U, 0x80000000U};   // a = -0.0 where the lanes are equal
constexpr bits_t want_select_less {0x00000000U, 0x00000000U, 0xC0000000U, 0x00000000U};   // -0.0 < +0.0 is false: the lane of zero
constexpr bits_t want_min_one {0x3F800000U, 0x3F000000U, 0xBF000000U, 0x3F800000U};       // a = 1.0 where the lanes are unordered
constexpr bits_t want_select_greater {0x00000000U, 0x3F000000U, 0x00000000U, 0x00000000U}; // NaN > 0 is false: the lane of zero

// Constant evaluation gives the documented lanes on every compiler
static_assert(bits_of(min_zero_v(V{neg_zero_lanes})) == want_min_zero);
static_assert(bits_of(max_negzero_v(V{pos_zero_lanes})) == want_max_negzero);
static_assert(bits_of(select_less(V{neg_zero_lanes})) == want_select_less);
static_assert(bits_of(min_one_v(V{snan_lanes})) == want_min_one);
static_assert(bits_of(select_greater(V{snan_lanes})) == want_select_greater);

static int report(const char* what, const lanes_t& in, const bits_t& got, const bits_t& want)
{
    auto bad {0};
    for (std::size_t i {}; i < 4U; ++i)
    {
        if (got[i] != want[i])
        {
            std::printf("VIOLATION: %s: lane %zu is %a (bits %08x), documented %a (bits %08x); operand lane %a (bits %08x)\n",
                        what, i, static_cast<double>(std::bit_cast<float>(got[i])), static_cast<unsigned>(got[i]),
                        static_cast<double>(std::bit_cast<float>(want[i])), static_cast<unsigned>(want[i]),
                        static_cast<double>(in[i]), static_cast<unsigned>(std::bit_cast<std::uint32_t>(in[i])));
            bad = 1;
        }
    }
    return bad;
}

int main()
{
    auto rc {0};

    rc |= report("min(vec{+0.0}, v)", neg_zero_lanes, bits_of(min_zero_v(V{sn::opaque(neg_zero_lanes)})), want_min_zero);
    rc |= report("max(vec{-0.0}, v)", pos_zero_lanes, bits_of(max_negzero_v(V{sn::opaque(pos_zero_lanes)})), want_max_negzero);
    rc |= report("select(v < vec{+0.0}, v, vec{+0.0})", neg_zero_lanes, bits_of(select_less(V{sn::opaque(neg_zero_lanes)})), want_select_less);
    rc |= report("min(vec{1.0}, v) with signaling NaN lanes", snan_lanes, bits_of(min_one_v(V{sn::opaque(snan_lanes)})), want_min_one);
    rc |= report("select(v > vec{+0.0}, v, vec{+0.0}) with signaling NaN lanes", snan_lanes, bits_of(select_greater(V{sn::opaque(snan_lanes)})), want_select_greater);

    if (rc == 0)
    {
        std::printf("every lane equals the documented lane\n");
    }

    return rc;
}
