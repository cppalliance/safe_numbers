// L12-F2-02 validator probes (information only, always exits 0).
//
// P1: FPSCR of the running program (bit 24 is FZ) on 32-bit ARM: is the default environment in effect?
// P2: the scalar types in four-wide and loop shapes: do f32 and sat_f32 themselves keep subnormals?
// P3: bare float comparisons in a four-wide shape.
// P4: size of the value error for multiplication (subnormal times a large value).
// P5: classification: lanes whose scalar result is not finite, vector against scalar loop.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/overflow_policy.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace {

[[gnu::noinline]] auto runtime_float(const std::uint32_t bits) -> float
{
    volatile std::uint32_t slot {bits};
    const std::uint32_t read {slot};
    return std::bit_cast<float>(read);
}

auto bits_of(const float value) -> unsigned
{
    return static_cast<unsigned>(std::bit_cast<std::uint32_t>(value));
}

// P2 shapes
[[gnu::noinline]] auto f32_add4(const std::array<f32, 4>& lhs, const std::array<f32, 4>& rhs) -> std::array<f32, 4>
{
    return std::array<f32, 4> {lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2], lhs[3] + rhs[3]};
}

[[gnu::noinline]] void f32_loop(const f32* lhs, const f32* rhs, f32* out, const std::size_t count)
{
    for (std::size_t i {}; i < count; ++i)
    {
        out[i] = lhs[i] + rhs[i];
    }
}

[[gnu::noinline]] void sat_loop(const sat_f32* lhs, const sat_f32* rhs, sat_f32* out, const std::size_t count)
{
    for (std::size_t i {}; i < count; ++i)
    {
        out[i] = lhs[i] + rhs[i];
    }
}

[[gnu::noinline]] void sat_fixed16(const std::array<sat_f32, 16>& lhs, const std::array<sat_f32, 16>& rhs, std::array<sat_f32, 16>& out)
{
    for (std::size_t i {}; i < 16U; ++i)
    {
        out[i] = lhs[i] * rhs[i];
    }
}

// P3 shape
struct four_floats
{
    float a;
    float b;
    float c;
    float d;
};

struct four_flags
{
    std::uint32_t a;
    std::uint32_t b;
    std::uint32_t c;
    std::uint32_t d;
};

[[gnu::noinline]] auto bare_eq4(const four_floats& lhs, const four_floats& rhs) -> four_flags
{
    return four_flags {lhs.a == rhs.a ? 0xffffffffU : 0U, lhs.b == rhs.b ? 0xffffffffU : 0U,
                       lhs.c == rhs.c ? 0xffffffffU : 0U, lhs.d == rhs.d ? 0xffffffffU : 0U};
}

// P4
[[gnu::noinline]] auto vec_mul8(const std::array<float, 8>& lhs, const std::array<float, 8>& rhs) -> std::array<float, 8>
{
    const simd::vec<f32, 8> x {lhs};
    const simd::vec<f32, 8> y {rhs};
    return static_cast<std::array<float, 8>>(x * y);
}

[[gnu::noinline]] auto scalar_mul(const float lhs, const float rhs) -> float
{
    return static_cast<float>(f32 {lhs} * f32 {rhs});
}

// P5
template <int Op>
[[gnu::noinline]] auto vec_outcome(const std::array<float, 8>& lhs, const std::array<float, 8>& rhs) -> std::string
{
    const simd::vec<f32, 8> x {lhs};
    const simd::vec<f32, 8> y {rhs};
    try
    {
        const auto r {Op == 0 ? x + y : (Op == 1 ? x - y : (Op == 2 ? x * y : x / y))};
        static_cast<void>(r);
        return "no error";
    }
    catch (const std::overflow_error& e)
    {
        return std::string {"overflow_error: "} + e.what();
    }
    catch (const std::underflow_error& e)
    {
        return std::string {"underflow_error: "} + e.what();
    }
    catch (const std::domain_error& e)
    {
        return std::string {"domain_error: "} + e.what();
    }
}

template <int Op>
[[gnu::noinline]] auto scalar_outcome(const std::array<float, 8>& lhs, const std::array<float, 8>& rhs) -> std::string
{
    try
    {
        for (std::size_t i {}; i < 8U; ++i)
        {
            const f32 x {runtime_float(std::bit_cast<std::uint32_t>(lhs[i]))};
            const f32 y {runtime_float(std::bit_cast<std::uint32_t>(rhs[i]))};
            const auto r {Op == 0 ? x + y : (Op == 1 ? x - y : (Op == 2 ? x * y : x / y))};
            static_cast<void>(r);
        }
        return "no error";
    }
    catch (const std::overflow_error& e)
    {
        return std::string {"overflow_error: "} + e.what();
    }
    catch (const std::underflow_error& e)
    {
        return std::string {"underflow_error: "} + e.what();
    }
    catch (const std::domain_error& e)
    {
        return std::string {"domain_error: "} + e.what();
    }
}

int g_class_diffs {};

template <int Op>
void compare_outcomes(const char* const label, const std::uint32_t lhs_bits, const std::uint32_t rhs_bits)
{
    // Lanes 0 to 2 are ordinary (1.0 op 2.0); lanes 3 to 7 hold the pair under test
    std::array<float, 8> a {};
    std::array<float, 8> b {};
    a.fill(runtime_float(0x3f800000U));
    b.fill(runtime_float(0x40000000U));
    for (std::size_t i {3U}; i < 8U; ++i)
    {
        a[i] = runtime_float(lhs_bits);
        b[i] = runtime_float(rhs_bits);
    }
    const auto v {vec_outcome<Op>(a, b)};
    const auto s {scalar_outcome<Op>(a, b)};
    const auto same {v == s};
    if (!same)
    {
        ++g_class_diffs;
    }
    std::printf("P5 %-28s vector: %-62s scalar loop: %-62s %s\n", label, v.c_str(), s.c_str(), same ? "same" : "DIFFERENT");
}

} // namespace

int main()
{
#if defined(__arm__)
    std::uint32_t fpscr {};
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    std::printf("P1 FPSCR = 0x%08x, FZ (bit 24) = %u, DN (bit 25) = %u, RMode (bits 23:22) = %u\n",
                static_cast<unsigned>(fpscr), static_cast<unsigned>((fpscr >> 24U) & 1U),
                static_cast<unsigned>((fpscr >> 25U) & 1U), static_cast<unsigned>((fpscr >> 22U) & 3U));
#else
    std::printf("P1 not a 32-bit ARM build\n");
#endif

    const auto one_ulp {runtime_float(0x00000001U)};
    const auto three_ulp {runtime_float(0x00000003U)};

    // P2
    std::array<f32, 4> fa {};
    std::array<f32, 4> fb {};
    fa.fill(f32 {one_ulp});
    fb.fill(f32 {three_ulp});
    const auto f4 {f32_add4(fa, fb)};
    std::printf("P2 std::array<f32, 4> scalar operator+ written out four times: 0x%08x 0x%08x 0x%08x 0x%08x (IEEE: 0x00000004)\n",
                bits_of(static_cast<float>(f4[0])), bits_of(static_cast<float>(f4[1])),
                bits_of(static_cast<float>(f4[2])), bits_of(static_cast<float>(f4[3])));

    std::array<f32, 16> la {};
    std::array<f32, 16> lb {};
    std::array<f32, 16> lo {};
    la.fill(f32 {one_ulp});
    lb.fill(f32 {three_ulp});
    f32_loop(la.data(), lb.data(), lo.data(), 16U);
    std::printf("P2 loop of 16 scalar f32 additions: first 0x%08x, last 0x%08x (IEEE: 0x00000004)\n",
                bits_of(static_cast<float>(lo[0])), bits_of(static_cast<float>(lo[15])));

    std::array<sat_f32, 16> sa {};
    std::array<sat_f32, 16> sb {};
    std::array<sat_f32, 16> so {};
    sa.fill(sat_f32 {one_ulp});
    sb.fill(sat_f32 {three_ulp});
    sat_loop(sa.data(), sb.data(), so.data(), 16U);
    std::printf("P2 loop of 16 scalar sat_f32 additions (runtime count): first 0x%08x, last 0x%08x (IEEE: 0x00000004)\n",
                bits_of(static_cast<float>(so[0])), bits_of(static_cast<float>(so[15])));

    std::array<sat_f32, 16> ma {};
    std::array<sat_f32, 16> mb {};
    std::array<sat_f32, 16> mo {};
    ma.fill(sat_f32 {runtime_float(0x007fffffU)});
    mb.fill(sat_f32 {runtime_float(0x7f7fffffU)});
    sat_fixed16(ma, mb, mo);
    std::printf("P2 loop of 16 scalar sat_f32 multiplications (fixed count) 0x007fffff * 0x7f7fffff: first 0x%08x (%a), last 0x%08x\n",
                bits_of(static_cast<float>(mo[0])), static_cast<double>(static_cast<float>(mo[0])), bits_of(static_cast<float>(mo[15])));

    // P3
    const auto neg_sub {runtime_float(0x807fffffU)};
    const auto pos_sub {runtime_float(0x007fffffU)};
    const four_floats p {neg_sub, neg_sub, neg_sub, neg_sub};
    const four_floats q {pos_sub, pos_sub, pos_sub, pos_sub};
    const auto eq {bare_eq4(p, q)};
    std::printf("P3 plain struct of four float, 0x807fffff == 0x007fffff per member: %08x %08x %08x %08x (IEEE: all 00000000)\n",
                static_cast<unsigned>(eq.a), static_cast<unsigned>(eq.b), static_cast<unsigned>(eq.c), static_cast<unsigned>(eq.d));

    // P4
    std::array<float, 8> m8a {};
    std::array<float, 8> m8b {};
    m8a.fill(pos_sub);
    m8b.fill(runtime_float(0x7f7fffffU));
    const auto prod {vec_mul8(m8a, m8b)};
    const auto scalar_prod {scalar_mul(pos_sub, runtime_float(0x7f7fffffU))};
    std::printf("P4 0x007fffff * 0x7f7fffff: simd::vec<f32, 8> lane 0 = 0x%08x (%a), scalar f32 = 0x%08x (%a)\n",
                bits_of(prod[0]), static_cast<double>(prod[0]), bits_of(scalar_prod), static_cast<double>(scalar_prod));

    // P5: pairs whose scalar result is not finite, or which involve a subnormal next to an infinity or NaN
    compare_outcomes<2>("inf * subnormal", 0x7f800000U, 0x00000001U);
    compare_outcomes<2>("-inf * subnormal", 0xff800000U, 0x00000001U);
    compare_outcomes<2>("subnormal * inf", 0x007fffffU, 0x7f800000U);
    compare_outcomes<2>("inf * zero", 0x7f800000U, 0x00000000U);
    compare_outcomes<0>("inf + subnormal", 0x7f800000U, 0x00000001U);
    compare_outcomes<1>("subnormal - inf", 0x00000001U, 0x7f800000U);
    compare_outcomes<0>("qnan + subnormal", 0x7fc00000U, 0x00000001U);
    compare_outcomes<0>("snan + subnormal", 0x7fa00000U, 0x00000001U);
    compare_outcomes<2>("max * max", 0x7f7fffffU, 0x7f7fffffU);
    compare_outcomes<2>("subnormal * max", 0x007fffffU, 0x7f7fffffU);
    compare_outcomes<0>("subnormal + subnormal", 0x00000001U, 0x00000003U);
    compare_outcomes<3>("1 / subnormal", 0x3f800000U, 0x00000001U);
    compare_outcomes<3>("subnormal / subnormal", 0x00000001U, 0x00000003U);
    compare_outcomes<3>("zero / subnormal", 0x00000000U, 0x00000001U);
    compare_outcomes<3>("subnormal / zero", 0x00000001U, 0x00000000U);
    compare_outcomes<3>("1 / zero", 0x3f800000U, 0x00000000U);
    compare_outcomes<3>("zero / zero", 0x00000000U, 0x00000000U);
    std::printf("P5 classification differences between the vector and the scalar loop: %d\n", g_class_diffs);

    return 0;
}
