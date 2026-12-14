// L08-F1: float min, max, clamp, select with one constant operand, against a reference that the
// optimizer cannot turn into fmax/fmin instructions (comparisons run out of line, selection is on bits).
// Reason: Clang on arm64 lowers a plain "b >= c ? b : c" to fmaxnm, which returns NaN for a
// signaling NaN b. This checks whether the vector operations are affected.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/edge_values.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace bsn = boost::safe_numbers;
namespace simd = boost::safe_numbers::simd;
using namespace boost::safe_numbers;

static long g_cases {};
static long g_vec_fail {};
static long g_scalar_fail {};

template <class F>
[[gnu::noinline]] auto lt(const F a, const F b) -> bool
{
    return a < b;
}

template <class F>
using bits_t = std::conditional_t<sizeof(F) == 4, std::uint32_t, std::uint64_t>;

template <class F>
auto bits(const F x) -> bits_t<F>
{
    return std::bit_cast<bits_t<F>>(x);
}

// Bit selection, so no floating point select exists for the optimizer to match
template <class F>
auto pick(const bool c, const F a, const F b) -> F
{
    const auto m {static_cast<bits_t<F>>(bits_t<F>{0} - static_cast<bits_t<F>>(sn::opaque(c)))};
    return std::bit_cast<F>(static_cast<bits_t<F>>((bits(a) & m) | (bits(b) & static_cast<bits_t<F>>(~m))));
}

template <class F>
auto ref_min(const F a, const F b) -> F
{
    return pick(lt(b, a), b, a);
}

template <class F>
auto ref_max(const F a, const F b) -> F
{
    return pick(lt(a, b), b, a);
}

template <class F>
auto ref_clamp(const F v, const F lo, const F hi) -> F
{
    return pick(lt(v, lo), lo, pick(lt(hi, v), hi, v));
}

template <class T, int N, class FV, class FS, class FR>
void check(const char* name, const std::array<typename T::basis_type, static_cast<std::size_t>(N)>& a, FV fv, FS fs, FR fr)
{
    using F = typename T::basis_type;
    const simd::vec<T, N> va {sn::opaque(a)};
    const auto r {fv(va)};
    for (int i {}; i < N; ++i)
    {
        const auto idx {static_cast<std::size_t>(i)};
        const F want {fr(a[idx])};
        const F vec_lane {static_cast<F>(r[i])};
        const F scalar {static_cast<F>(fs(T{sn::opaque(a[idx])}))};
        ++g_cases;
        if (bits(vec_lane) != bits(want))
        {
            if (++g_vec_fail <= 100000)
            {
                std::printf("VECTOR differs: %s N=%d lane=%d input=%llx vector=%llx expected=%llx scalar=%llx\n", name, N, i,
                            static_cast<unsigned long long>(bits(a[idx])), static_cast<unsigned long long>(bits(vec_lane)),
                            static_cast<unsigned long long>(bits(want)), static_cast<unsigned long long>(bits(scalar)));
            }
        }
        if (bits(scalar) != bits(want))
        {
            if (++g_scalar_fail <= 6)
            {
                std::printf("scalar differs: %s N=%d lane=%d input=%llx scalar=%llx expected=%llx\n", name, N, i,
                            static_cast<unsigned long long>(bits(a[idx])), static_cast<unsigned long long>(bits(scalar)),
                            static_cast<unsigned long long>(bits(want)));
            }
        }
    }
}

template <class T, int N>
void run()
{
    using F = typename T::basis_type;
    using V = simd::vec<T, N>;
    constexpr auto n {static_cast<std::size_t>(N)};

    std::vector<F> vals {};
    for (const auto e : sn::edges::float_edges<F>)
    {
        vals.push_back(std::bit_cast<F>(static_cast<bits_t<F>>(e)));
    }
    for (const F x : {F{0.5}, F{-0.5}, F{3}, F{-3}})
    {
        vals.push_back(x);
    }

    for (std::size_t start {}; start < vals.size(); ++start)
    {
        std::array<F, n> a {};
        for (std::size_t i {}; i < n; ++i)
        {
            a[i] = vals[(start + i * 7U) % vals.size()];
        }

#define C1(name, cexpr, vexpr, sexpr, rexpr) \
        check<T, N>(name, a, [](const V& v) { const V c {T{cexpr}}; return vexpr; }, \
                    [](const T x) { const T c {cexpr}; return sexpr; }, \
                    [](const F x) { const F c {cexpr}; return rexpr; })

        C1("max(v, 0)", F{0}, simd::max(v, c), std::max(x, c), ref_max(x, c));
        C1("max(0, v)", F{0}, simd::max(c, v), std::max(c, x), ref_max(c, x));
        C1("min(v, 0)", F{0}, simd::min(v, c), std::min(x, c), ref_min(x, c));
        C1("min(0, v)", F{0}, simd::min(c, v), std::min(c, x), ref_min(c, x));
        C1("max(v, -1)", F{-1}, simd::max(v, c), std::max(x, c), ref_max(x, c));
        C1("max(-1, v)", F{-1}, simd::max(c, v), std::max(c, x), ref_max(c, x));
        C1("min(v, 1)", F{1}, simd::min(v, c), std::min(x, c), ref_min(x, c));
        C1("min(1, v)", F{1}, simd::min(c, v), std::min(c, x), ref_min(c, x));
        C1("max(v, -0.0)", F{-0.0}, simd::max(v, c), std::max(x, c), ref_max(x, c));
        C1("min(-0.0, v)", F{-0.0}, simd::min(c, v), std::min(c, x), ref_min(c, x));
        C1("clamp(v, -1, 1)", F{1}, simd::clamp(v, V{T{F{-1}}}, c), std::clamp(x, T{F{-1}}, c), ref_clamp(x, F{-1}, c));
        C1("clamp(v, 0, 1)", F{1}, simd::clamp(v, V{T{F{0}}}, c), std::clamp(x, T{F{0}}, c), ref_clamp(x, F{0}, c));
        C1("clamp(v, -0.0, 0.0)", F{0}, simd::clamp(v, V{T{F{-0.0}}}, c), std::clamp(x, T{F{-0.0}}, c), ref_clamp(x, F{-0.0}, c));
        C1("select(v >= -1, v, -1)", F{-1}, simd::select(v >= c, v, c), (x >= c ? x : c), pick(!lt(x, c) && x == x, x, c));
        C1("select(v < 1, v, 1)", F{1}, simd::select(v < c, v, c), (x < c ? x : c), pick(lt(x, c), x, c));
        C1("select(v > 0, v, 0)", F{0}, simd::select(v > c, v, c), (x > c ? x : c), pick(lt(c, x), x, c));
        C1("select(0 < v, v, 0)", F{0}, simd::select(c < v, v, c), (c < x ? x : c), pick(lt(c, x), x, c));
        C1("select(v <= 0, v, 0)", F{0}, simd::select(v <= c, v, c), (x <= c ? x : c), pick(!lt(c, x) && x == x, x, c));

#undef C1
    }
}

#define RUN(T) run<T, 1>(); run<T, 2>(); run<T, 3>(); run<T, 4>(); run<T, 5>(); run<T, 7>(); run<T, 8>(); run<T, 11>(); run<T, 16>(); run<T, 17>()

int main()
{
    RUN(f32);
    RUN(f64);
    RUN(sat_f32);
    RUN(sat_f64);

    std::printf("TOTAL cases=%ld vector_mismatches=%ld scalar_mismatches=%ld\n", g_cases, g_vec_fail, g_scalar_fail);
    return g_vec_fail == 0 ? 0 : 1;
}
