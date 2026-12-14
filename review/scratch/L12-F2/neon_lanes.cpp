// Probe (L08 territory): do simd::vec<f32> lanes equal the scalar f32 operation for subnormal
// operands and results on a target whose vector unit flushes them (ARMv7 NEON)?
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

using namespace boost::safe_numbers;

template <typename T>
__attribute__((noinline)) static T hide(T v)
{
    volatile T x {v};
    return x;
}

static std::uint32_t bits_of(const float f)
{
    std::uint32_t b {};
    std::memcpy(&b, &f, sizeof(b));
    return b;
}

static float from_bits(const std::uint32_t b)
{
    float f {};
    std::memcpy(&f, &b, sizeof(f));
    return f;
}

__attribute__((noinline)) static float scalar_op(const int op, const float a, const float b)
{
    const sat_f32 x {hide(a)};
    const sat_f32 y {hide(b)};
    switch (op)
    {
        case 0: return static_cast<float>(x + y);
        case 1: return static_cast<float>(x - y);
        default: return static_cast<float>(x * y);
    }
}

template <typename E, int N>
__attribute__((noinline)) static std::array<float, N> vector_op(const int op, const std::array<float, N>& a, const std::array<float, N>& b)
{
    const simd::vec<E, N> x {a};
    const simd::vec<E, N> y {b};
    switch (op)
    {
        case 0: return static_cast<std::array<float, N>>(x + y);
        case 1: return static_cast<std::array<float, N>>(x - y);
        default: return static_cast<std::array<float, N>>(x * y);
    }
}

template <typename E, int N>
static int run(const char* name)
{
    // subnormal operands, normal operands with subnormal results, plain values
    const std::uint32_t pool[] {0x00000001U, 0x00000003U, 0x007fffffU, 0x00800000U, 0x00800001U, 0x80000001U, 0x807fffffU,
                                0x3f000000U, 0x3f800000U, 0x40000000U, 0x4d800000U, 0x00ffffffU, 0x3e800000U, 0xbf000000U};
    constexpr int pool_size {static_cast<int>(sizeof(pool) / sizeof(pool[0]))};
    int bad {};
    long cases {};
    for (int op {}; op < 3; ++op)
    {
        for (int i {}; i < pool_size; ++i)
        {
            for (int j {}; j < pool_size; ++j)
            {
                std::array<float, N> a {};
                std::array<float, N> b {};
                for (int k {}; k < N; ++k)
                {
                    a[static_cast<std::size_t>(k)] = from_bits(pool[(i + k) % pool_size]);
                    b[static_cast<std::size_t>(k)] = from_bits(pool[(j + 2 * k) % pool_size]);
                }
                const auto r {vector_op<E, N>(op, a, b)};
                for (int k {}; k < N; ++k)
                {
                    const auto idx {static_cast<std::size_t>(k)};
                    const auto want {bits_of(scalar_op(op, a[idx], b[idx]))};
                    const auto got {bits_of(r[idx])};
                    ++cases;
                    if (want != got)
                    {
                        ++bad;
                        if (bad <= 4)
                        {
                            std::printf("MISMATCH: vec<%s,%d> lane %d: %08x %c %08x: vector %08x, scalar %08x\n", name, N, k,
                                        static_cast<unsigned>(bits_of(a[idx])), "+-*"[op], static_cast<unsigned>(bits_of(b[idx])),
                                        static_cast<unsigned>(got), static_cast<unsigned>(want));
                        }
                    }
                }
            }
        }
    }
    std::printf("vec<%s,%d>: %ld lanes, %d mismatches\n", name, N, cases, bad);
    return bad;
}

int main()
{
    int bad {};
    bad += run<sat_f32, 4>("sat_f32");
    bad += run<f32, 4>("f32");
    bad += run<sat_f32, 8>("sat_f32");
    bad += run<f32, 16>("f32");
    bad += run<f32, 3>("f32");
    std::printf("%s (%d)\n", bad == 0 ? "ok" : "bad", bad);
    return bad == 0 ? 0 : 1;
}
