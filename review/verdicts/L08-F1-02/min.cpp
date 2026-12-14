// L08-F1-02 validator minimization. No harness headers.
// Documented lane (simd.adoc:333-334): min(a, b) returns a when the lanes are equal,
// so min(vec{+0.0}, vec{-0.0}) must have lanes +0.0 (bits 00000000).
// The three control lines show where a wrong lane comes from.
// Returns 1 when the vector lane with a constant operand differs from the documented lane.

#include <boost/safe_numbers/simd.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::f32;
using V = simd::vec<f32, 4>;

static auto bits(const float x) -> std::uint32_t
{
    std::uint32_t u {};
    std::memcpy(&u, &x, sizeof(u));
    return u;
}

// Vector, constant first operand: the finding
[[gnu::noinline]] static auto vec_min_const(const V& v) -> V
{
    return simd::min(V{f32{0.0F}}, v);
}

// Vector, both operands runtime
[[gnu::noinline]] static auto vec_min_runtime(const V& a, const V& v) -> V
{
    return simd::min(a, v);
}

// Scalar safe type, constant first operand
[[gnu::noinline]] static auto scalar_min_const(const f32 x) -> f32
{
    return std::min(f32{0.0F}, x);
}

// No library at all: the definition of std::min(0.0F, x)
[[gnu::noinline]] static auto bare_min_const(const float x) -> float
{
    return x < 0.0F ? x : 0.0F;
}

int main()
{
    volatile float neg_zero {-0.0F};
    volatile float pos_zero {0.0F};
    const float nz {neg_zero};
    const float pz {pos_zero};

    const std::array<float, 4> in {nz, nz, nz, nz};
    const std::array<float, 4> zeros {pz, pz, pz, pz};

    const auto vec_const {bits(static_cast<float>(vec_min_const(V{in})[0]))};
    const auto vec_runtime {bits(static_cast<float>(vec_min_runtime(V{zeros}, V{in})[0]))};
    const auto scalar_const {bits(static_cast<float>(scalar_min_const(f32{nz})))};
    const auto bare_const {bits(bare_min_const(nz))};

    std::printf("simd::min(vec{+0.0}, vec{-0.0})[0]      bits %08x (documented 00000000)\n", static_cast<unsigned>(vec_const));
    std::printf("simd::min(runtime +0.0, runtime -0.0)[0] bits %08x (documented 00000000)\n", static_cast<unsigned>(vec_runtime));
    std::printf("std::min(f32{+0.0}, f32{-0.0})           bits %08x (IEEE 00000000)\n", static_cast<unsigned>(scalar_const));
    std::printf("float: -0.0F < 0.0F ? -0.0F : 0.0F       bits %08x (IEEE 00000000)\n", static_cast<unsigned>(bare_const));

    if (bare_const != 0U)
    {
        std::printf("CONTROL: plain float code with no library returns the wrong zero in this build\n");
    }

    if (vec_const != 0U)
    {
        std::printf("VIOLATION: min(vec{+0.0}, v) lane 0 is bits %08x, documented 00000000\n", static_cast<unsigned>(vec_const));
        return 1;
    }

    return 0;
}
