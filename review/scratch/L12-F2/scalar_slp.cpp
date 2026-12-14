// Probe: scalar f32 operations written as straight-line code (four in a row) on a target whose
// vector unit flushes subnormals. Do the scalar types report another kind or deliver another value
// than one operation at a time?
#include <boost/safe_numbers/floats.hpp>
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

constexpr std::uint32_t pool[] {0x00000001U, 0x807fffffU, 0x007fffffU, 0x00800000U, 0x7f7fffffU, 0xff7fffffU, 0x3f800000U,
                                0x00000000U, 0x80000000U, 0xbf800000U, 0x7e800000U, 0x00000003U, 0x4d800000U, 0x80000001U};
constexpr int pool_size {static_cast<int>(sizeof(pool) / sizeof(pool[0]))};

template <typename E>
struct quad
{
    E v[4];
};

template <typename E>
[[gnu::noinline]] static quad<E> four(const int op, const quad<E>& a, const quad<E>& b)
{
    switch (op)
    {
        case 0: return quad<E> {{a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3]}};
        case 1: return quad<E> {{a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2], a.v[3] - b.v[3]}};
        case 2: return quad<E> {{a.v[0] * b.v[0], a.v[1] * b.v[1], a.v[2] * b.v[2], a.v[3] * b.v[3]}};
        default: return quad<E> {{a.v[0] / b.v[0], a.v[1] / b.v[1], a.v[2] / b.v[2], a.v[3] / b.v[3]}};
    }
}

template <typename E>
[[gnu::noinline]] static std::array<bool, 4> four_eq(const quad<E>& a, const quad<E>& b)
{
    return std::array<bool, 4> {a.v[0] == b.v[0], a.v[1] == b.v[1], a.v[2] == b.v[2], a.v[3] == b.v[3]};
}

template <typename E>
[[gnu::noinline]] static E one(const int op, const float a, const float b)
{
    const E x {hide(a)};
    const E y {hide(b)};
    return op == 0 ? x + y : op == 1 ? x - y : op == 2 ? x * y : x / y;
}

template <typename E>
[[gnu::noinline]] static bool one_eq(const float a, const float b)
{
    const E x {hide(a)};
    const E y {hide(b)};
    return x == y;
}

template <typename E>
static void run(const char* name)
{
    long value_diff {};
    long kind_diff {};
    long eq_diff {};
    long cases {};
    for (int op {}; op < 4; ++op)
    {
        for (int i {}; i < pool_size; ++i)
        {
            for (int j {}; j < pool_size; ++j)
            {
                quad<E> a {};
                quad<E> b {};
                float fa[4] {};
                float fb[4] {};
                for (int k {}; k < 4; ++k)
                {
                    fa[k] = std::bit_cast<float>(pool[(i + k) % pool_size]);
                    fb[k] = std::bit_cast<float>(pool[(j + 3 * k) % pool_size]);
                    a.v[k] = E {fa[k]};
                    b.v[k] = E {fb[k]};
                }
                g_log.clear();
                const auto r {four<E>(op, a, b)};
                const auto flog {g_log};
                g_log.clear();
                std::uint32_t want[4] {};
                for (int k {}; k < 4; ++k)
                {
                    want[k] = std::bit_cast<std::uint32_t>(static_cast<float>(one<E>(op, fa[k], fb[k])));
                }
                ++cases;
                if (flog != g_log)
                {
                    ++kind_diff;
                    if (kind_diff <= 3)
                    {
                        std::printf("KINDDIFF: %s op %c i=%d j=%d: four-in-a-row kinds", name, "+-*/"[op], i, j);
                        for (const auto k : flog) { std::printf(" %d", k); }
                        std::printf("; one at a time");
                        for (const auto k : g_log) { std::printf(" %d", k); }
                        std::printf("\n");
                    }
                }
                for (int k {}; k < 4; ++k)
                {
                    const auto got {std::bit_cast<std::uint32_t>(static_cast<float>(r.v[k]))};
                    const bool nan_both {(got & 0x7fffffffU) > 0x7f800000U && (want[k] & 0x7fffffffU) > 0x7f800000U};
                    if (got != want[k] && !nan_both)
                    {
                        ++value_diff;
                        if (value_diff <= 3)
                        {
                            std::printf("VALUEDIFF: %s %08x %c %08x: four-in-a-row %08x, one at a time %08x\n", name,
                                        static_cast<unsigned>(std::bit_cast<std::uint32_t>(fa[k])), "+-*/"[op],
                                        static_cast<unsigned>(std::bit_cast<std::uint32_t>(fb[k])), static_cast<unsigned>(got), static_cast<unsigned>(want[k]));
                        }
                    }
                }
                if (op == 0)
                {
                    const auto e {four_eq<E>(a, b)};
                    for (int k {}; k < 4; ++k)
                    {
                        if (e[static_cast<std::size_t>(k)] != one_eq<E>(fa[k], fb[k]))
                        {
                            ++eq_diff;
                        }
                    }
                }
            }
        }
    }
    std::printf("%s: %ld groups of four; kind log differs %ld; value differs %ld; == differs %ld\n", name, cases, kind_diff, value_diff, eq_diff);
}

int main()
{
    run<h32>("basic_f32<H>");
    run<sat_f32>("sat_f32");
    return 0;
}
