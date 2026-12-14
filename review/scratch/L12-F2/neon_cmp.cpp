// Probe: comparisons, min, max of simd::vec<f32, N> on subnormal lanes against the scalar f32 operators.
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

template <typename T>
[[gnu::noinline]] static T hide(const T v)
{
    volatile T x {v};
    return x;
}

constexpr std::uint32_t pool[] {0x00000000U, 0x80000000U, 0x00000001U, 0x80000001U, 0x007fffffU, 0x807fffffU, 0x00000002U,
                                0x00800000U, 0x80800000U, 0x3f800000U, 0xbf800000U, 0x00400000U};
constexpr int pool_size {static_cast<int>(sizeof(pool) / sizeof(pool[0]))};

template <int N>
[[gnu::noinline]] static std::array<bool, N> vec_cmp(const int op, const std::array<float, N>& a, const std::array<float, N>& b)
{
    const simd::vec<f32, N> x {a};
    const simd::vec<f32, N> y {b};
    std::array<bool, N> r {};
    const auto m {op == 0 ? (x == y) : op == 1 ? (x != y) : op == 2 ? (x < y) : op == 3 ? (x <= y) : op == 4 ? (x > y) : (x >= y)};
    for (int i {}; i < N; ++i)
    {
        r[static_cast<std::size_t>(i)] = m[i];
    }
    return r;
}

template <int N>
[[gnu::noinline]] static std::array<float, N> vec_minmax(const int op, const std::array<float, N>& a, const std::array<float, N>& b)
{
    const simd::vec<f32, N> x {a};
    const simd::vec<f32, N> y {b};
    return static_cast<std::array<float, N>>(op == 0 ? simd::min(x, y) : simd::max(x, y));
}

[[gnu::noinline]] static bool scalar_cmp(const int op, const float a, const float b)
{
    const f32 x {hide(a)};
    const f32 y {hide(b)};
    return op == 0 ? (x == y) : op == 1 ? (x != y) : op == 2 ? (x < y) : op == 3 ? (x <= y) : op == 4 ? (x > y) : (x >= y);
}

[[gnu::noinline]] static float scalar_minmax(const int op, const float a, const float b)
{
    const f32 x {hide(a)};
    const f32 y {hide(b)};
    return static_cast<float>(op == 0 ? std::min(x, y) : std::max(x, y));
}

template <int N>
static int run()
{
    int bad {};
    int bad_mm {};
    for (int i {}; i < pool_size; ++i)
    {
        for (int j {}; j < pool_size; ++j)
        {
            std::array<float, N> a {};
            std::array<float, N> b {};
            for (int k {}; k < N; ++k)
            {
                a[static_cast<std::size_t>(k)] = std::bit_cast<float>(pool[(i + k) % pool_size]);
                b[static_cast<std::size_t>(k)] = std::bit_cast<float>(pool[(j + 3 * k) % pool_size]);
            }
            for (int op {}; op < 6; ++op)
            {
                const auto r {vec_cmp<N>(op, a, b)};
                for (int k {}; k < N; ++k)
                {
                    const auto idx {static_cast<std::size_t>(k)};
                    const auto want {scalar_cmp(op, a[idx], b[idx])};
                    if (want != r[idx])
                    {
                        ++bad;
                        if (bad <= 3)
                        {
                            std::printf("MISMATCH: vec<f32,%d> cmp op %d lane %d: %08x ? %08x: vector %d, scalar %d\n", N, op, k,
                                        static_cast<unsigned>(std::bit_cast<std::uint32_t>(a[idx])),
                                        static_cast<unsigned>(std::bit_cast<std::uint32_t>(b[idx])), static_cast<int>(r[idx]), static_cast<int>(want));
                        }
                    }
                }
            }
            for (int op {}; op < 2; ++op)
            {
                const auto r {vec_minmax<N>(op, a, b)};
                for (int k {}; k < N; ++k)
                {
                    const auto idx {static_cast<std::size_t>(k)};
                    const auto want {std::bit_cast<std::uint32_t>(scalar_minmax(op, a[idx], b[idx]))};
                    const auto got {std::bit_cast<std::uint32_t>(r[idx])};
                    if (want != got)
                    {
                        ++bad_mm;
                        if (bad_mm <= 3)
                        {
                            std::printf("MISMATCH: vec<f32,%d> %s lane %d: %08x , %08x: vector %08x, scalar %08x\n", N, op == 0 ? "min" : "max", k,
                                        static_cast<unsigned>(std::bit_cast<std::uint32_t>(a[idx])),
                                        static_cast<unsigned>(std::bit_cast<std::uint32_t>(b[idx])), static_cast<unsigned>(got), static_cast<unsigned>(want));
                        }
                    }
                }
            }
        }
    }
    std::printf("vec<f32,%d>: comparison mismatches %d, min/max mismatches %d\n", N, bad, bad_mm);
    return bad + bad_mm;
}

int main()
{
    int bad {};
    bad += run<4>();
    bad += run<8>();
    bad += run<16>();
    std::printf("%s (%d)\n", bad == 0 ? "ok" : "bad", bad);
    return bad == 0 ? 0 : 1;
}
