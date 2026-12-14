// Probe: error lanes of simd::vec<basic_f32<H>, N> against the scalar loop when lanes hold
// subnormals, infinities, max and zeros (does the vector report another set of errors?).
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace boost::safe_numbers;

static std::vector<int> g_log {};

struct handler
{
    template <typename B>
    constexpr auto on_error(const error_kind k, const B fallback, const char*) const noexcept -> B
    {
        if (!std::is_constant_evaluated())
        {
            g_log.push_back(static_cast<int>(k));
            g_log.push_back(static_cast<int>(std::bit_cast<std::uint32_t>(fallback) >> 20));
        }
        return fallback;
    }
};

using h32 = basic_f32<handler>;

template <typename T>
[[gnu::noinline]] static T hide(const T v)
{
    volatile T x {v};
    return x;
}

constexpr std::uint32_t pool[] {0x00000001U, 0x807fffffU, 0x007fffffU, 0x00800000U, 0x7f7fffffU, 0xff7fffffU, 0x7f800000U,
                                0xff800000U, 0x00000000U, 0x80000000U, 0x3f800000U, 0x7e800000U, 0x00000003U, 0x4d800000U};
constexpr int pool_size {static_cast<int>(sizeof(pool) / sizeof(pool[0]))};

[[gnu::noinline]] static float scalar_op(const int op, const float a, const float b)
{
    const h32 x {hide(a)};
    const h32 y {hide(b)};
    return static_cast<float>(op == 0 ? x + y : op == 1 ? x - y : op == 2 ? x * y : x / y);
}

template <int N>
[[gnu::noinline]] static std::array<float, N> vector_op(const int op, const std::array<float, N>& a, const std::array<float, N>& b)
{
    const simd::vec<h32, N> x {a};
    const simd::vec<h32, N> y {b};
    return static_cast<std::array<float, N>>(op == 0 ? x + y : op == 1 ? x - y : op == 2 ? x * y : x / y);
}

template <int N>
static void run()
{
    long cases {};
    long log_diff {};
    long value_diff {};
    long nonfinite_diff {};
    for (int op {}; op < 4; ++op)
    {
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
                g_log.clear();
                const auto r {vector_op<N>(op, a, b)};
                const auto vlog {g_log};
                g_log.clear();
                std::array<float, N> s {};
                for (int k {}; k < N; ++k)
                {
                    s[static_cast<std::size_t>(k)] = scalar_op(op, a[static_cast<std::size_t>(k)], b[static_cast<std::size_t>(k)]);
                }
                ++cases;
                if (vlog != g_log)
                {
                    ++log_diff;
                    if (log_diff <= 3)
                    {
                        std::printf("LOGDIFF: N=%d op %c i=%d j=%d: vector handler calls %zu, scalar %zu\n", N, "+-*/"[op], i, j, vlog.size() / 2, g_log.size() / 2);
                    }
                }
                for (int k {}; k < N; ++k)
                {
                    const auto rb {std::bit_cast<std::uint32_t>(r[static_cast<std::size_t>(k)])};
                    const auto sb {std::bit_cast<std::uint32_t>(s[static_cast<std::size_t>(k)])};
                    const bool rnf {(rb & 0x7f800000U) == 0x7f800000U};
                    const bool snf {(sb & 0x7f800000U) == 0x7f800000U};
                    if (rnf != snf)
                    {
                        ++nonfinite_diff;
                    }
                    else if (rb != sb && !(rnf && snf))
                    {
                        ++value_diff;
                    }
                }
            }
        }
    }
    std::printf("vec<basic_f32<H>,%d>: %ld vectors; handler log differs %ld; finite-vs-nonfinite lane differs %ld; finite value differs %ld\n",
                N, cases, log_diff, nonfinite_diff, value_diff);
}

int main()
{
    run<4>();
    run<8>();
    run<16>();
    return 0;
}
