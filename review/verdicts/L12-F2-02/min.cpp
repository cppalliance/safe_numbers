// L12-F2-02 validator minimization. No harness header, literal expected values.
//
// Part A: simd::vec<f32, 8> operator+ with subnormal lanes. 1 * 2^-149 + 3 * 2^-149 is exactly
//         4 * 2^-149 (bits 0x00000004); the scalar f32 operator must and does return that.
// Part B: simd::vec<f32, 16> operator== on -0x007fffff * 2^-149 and +0x007fffff * 2^-149.
//         IEEE 754 equality is false; the scalar f32 operator== must and does return false.
// Part C: no library type at all: four float additions written out on a plain struct.
//         Shows whether the compiler itself lowers the same shape the same way.
// Part D: the scalar sat_f32 type in the same four-wide shape (std::array<sat_f32, 4>).
//
// Exit 1 and "VIOLATION" when part A or part B differs from the literal IEEE result.
// Parts C and D only print (lines starting with "INFO").

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

namespace {

// Runtime-only source of a bit pattern, so nothing is folded at compile time
[[gnu::noinline]] auto runtime_float(const std::uint32_t bits) -> float
{
    volatile std::uint32_t slot {bits};
    const std::uint32_t read {slot};
    return std::bit_cast<float>(read);
}

auto bits_of(const float value) -> std::uint32_t
{
    return std::bit_cast<std::uint32_t>(value);
}

[[gnu::noinline]] auto vec_add8(const std::array<float, 8>& lhs, const std::array<float, 8>& rhs) -> std::array<float, 8>
{
    const simd::vec<f32, 8> x {lhs};
    const simd::vec<f32, 8> y {rhs};
    return static_cast<std::array<float, 8>>(x + y);
}

[[gnu::noinline]] auto scalar_add(const float lhs, const float rhs) -> float
{
    const f32 x {lhs};
    const f32 y {rhs};
    return static_cast<float>(x + y);
}

[[gnu::noinline]] auto vec_eq16(const std::array<float, 16>& lhs, const std::array<float, 16>& rhs) -> std::array<bool, 16>
{
    const simd::vec<f32, 16> x {lhs};
    const simd::vec<f32, 16> y {rhs};
    const auto mask {x == y};
    std::array<bool, 16> result {};
    for (int k {}; k < 16; ++k)
    {
        result[static_cast<std::size_t>(k)] = mask[k];
    }
    return result;
}

[[gnu::noinline]] auto scalar_eq(const float lhs, const float rhs) -> bool
{
    const f32 x {lhs};
    const f32 y {rhs};
    return x == y;
}

struct four_floats
{
    float a;
    float b;
    float c;
    float d;
};

[[gnu::noinline]] auto bare_add4(const four_floats& lhs, const four_floats& rhs) -> four_floats
{
    return four_floats {lhs.a + rhs.a, lhs.b + rhs.b, lhs.c + rhs.c, lhs.d + rhs.d};
}

[[gnu::noinline]] auto sat_add4(const std::array<sat_f32, 4>& lhs, const std::array<sat_f32, 4>& rhs) -> std::array<sat_f32, 4>
{
    return std::array<sat_f32, 4> {lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2], lhs[3] + rhs[3]};
}

} // namespace

int main()
{
    int violations {};

    // Part A
    const auto one_ulp {runtime_float(0x00000001U)};
    const auto three_ulp {runtime_float(0x00000003U)};
    std::array<float, 8> a8 {};
    std::array<float, 8> b8 {};
    a8.fill(one_ulp);
    b8.fill(three_ulp);
    const auto sum8 {vec_add8(a8, b8)};
    const auto scalar_sum {bits_of(scalar_add(one_ulp, three_ulp))};
    std::printf("A: scalar f32 0x00000001 + 0x00000003 = 0x%08x (IEEE 754: 0x00000004)\n", static_cast<unsigned>(scalar_sum));
    if (scalar_sum != 0x00000004U)
    {
        std::printf("VIOLATION: scalar f32 sum is not the IEEE result\n");
        ++violations;
    }
    for (std::size_t k {}; k < 8U; ++k)
    {
        if (bits_of(sum8[k]) != 0x00000004U)
        {
            std::printf("VIOLATION: simd::vec<f32, 8> lane %d of 0x00000001 + 0x00000003 is 0x%08x, expected 0x00000004\n",
                        static_cast<int>(k), static_cast<unsigned>(bits_of(sum8[k])));
            ++violations;
        }
    }

    // Part B
    const auto neg_sub {runtime_float(0x807fffffU)};
    const auto pos_sub {runtime_float(0x007fffffU)};
    std::array<float, 16> a16 {};
    std::array<float, 16> b16 {};
    a16.fill(neg_sub);
    b16.fill(pos_sub);
    const auto eq16 {vec_eq16(a16, b16)};
    const auto scalar_equal {scalar_eq(neg_sub, pos_sub)};
    std::printf("B: scalar f32 0x807fffff == 0x007fffff is %s (IEEE 754: false)\n", scalar_equal ? "true" : "false");
    if (scalar_equal)
    {
        std::printf("VIOLATION: scalar f32 comparison is not the IEEE result\n");
        ++violations;
    }
    for (std::size_t k {}; k < 16U; ++k)
    {
        if (eq16[k])
        {
            std::printf("VIOLATION: simd::vec<f32, 16> lane %d of 0x807fffff == 0x007fffff is true, expected false\n",
                        static_cast<int>(k));
            ++violations;
        }
    }

    // Part C: plain floats, no library type
    const four_floats p {one_ulp, one_ulp, one_ulp, one_ulp};
    const four_floats q {three_ulp, three_ulp, three_ulp, three_ulp};
    const auto bare {bare_add4(p, q)};
    std::printf("INFO C: plain struct of four float, 0x00000001 + 0x00000003 per member = 0x%08x 0x%08x 0x%08x 0x%08x\n",
                static_cast<unsigned>(bits_of(bare.a)), static_cast<unsigned>(bits_of(bare.b)),
                static_cast<unsigned>(bits_of(bare.c)), static_cast<unsigned>(bits_of(bare.d)));

    // Part D: scalar sat_f32 in a four-wide shape
    std::array<sat_f32, 4> s {};
    std::array<sat_f32, 4> t {};
    s.fill(sat_f32 {one_ulp});
    t.fill(sat_f32 {three_ulp});
    const auto sat {sat_add4(s, t)};
    std::printf("INFO D: std::array<sat_f32, 4> scalar operator+ per element = 0x%08x 0x%08x 0x%08x 0x%08x\n",
                static_cast<unsigned>(bits_of(static_cast<float>(sat[0]))), static_cast<unsigned>(bits_of(static_cast<float>(sat[1]))),
                static_cast<unsigned>(bits_of(static_cast<float>(sat[2]))), static_cast<unsigned>(bits_of(static_cast<float>(sat[3]))));

    if (violations != 0)
    {
        std::printf("VIOLATION: %d lane(s) differ from the literal IEEE 754 result\n", violations);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
