// L08-F1: float vector arithmetic with one compile time constant operand against the scalar
// loop with an opaque constant. Build with -DBASIS=float or double.

#include "drv.hpp"
#include <bit>
#include <cmath>

#ifndef BASIS
#  define BASIS float
#endif

using B = BASIS;
using bits_t = std::conditional_t<sizeof(B) == 4, std::uint32_t, std::uint64_t>;

using T_throw = bsn::detail::float_basis<B, bsn::overflow_policy::throw_exception>;
using T_sat = bsn::detail::float_basis<B, bsn::overflow_policy::saturate>;
using T_hand = bsn::detail::float_basis<B, drv::sent_h{}>;

template <int N>
using input_t = std::pair<std::array<B, static_cast<std::size_t>(N)>, std::array<B, static_cast<std::size_t>(N)>>;

template <int N>
auto make_inputs(const std::size_t count) -> std::vector<input_t<N>>
{
    std::vector<B> vals {};
    for (const auto e : sn::edges::float_edges<B>)
    {
        vals.push_back(std::bit_cast<B>(static_cast<bits_t>(e)));
    }
    const auto mx {std::numeric_limits<B>::max()};
    for (const B x : {mx / B{2}, std::nextafter(mx / B{2}, mx), -mx / B{2}, B{3}, B{-3}, B{0.1}, std::numeric_limits<B>::min() * B{2}})
    {
        vals.push_back(x);
    }

    std::vector<input_t<N>> in {};
    drv::rng r {0x5EEDULL + static_cast<std::uint64_t>(N) + sizeof(B)};
    for (std::size_t k {}; k < count; ++k)
    {
        input_t<N> x {};
        for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
        {
            const auto mode {(k + r.next()) % 3U};
            if (mode == 0U)
            {
                x.first[i] = vals[r.next() % vals.size()];
            }
            else if (mode == 1U)
            {
                x.first[i] = static_cast<B>(static_cast<int>(r.next() % 41U) - 20) / B{4};
            }
            else
            {
                x.first[i] = std::bit_cast<B>(static_cast<bits_t>(r.next()));
            }
            x.second[i] = x.first[i];
        }
        in.push_back(x);
    }
    return in;
}

#define K(name, C, vexpr, sexpr) \
    drv::check_whole<T, N>(name " with constant " #C, tn, in, \
                           [](const auto& a, const auto&) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; const simd::vec<T, N> k {T{static_cast<B>(C)}}; return vexpr; }, \
                           [](drv::outcome& o, const std::array<T, static_cast<std::size_t>(N)>& a, const std::array<T, static_cast<std::size_t>(N)>&) \
                           { \
                               using namespace boost::safe_numbers; \
                               const T k {sn::opaque(static_cast<B>(C))}; \
                               for (const auto x : a) { drv::absorb(o, sexpr); } \
                           })

#define ALL_OPS(C) \
    K("a + k", C, a + k, x + k); \
    K("k + a", C, k + a, k + x); \
    K("a - k", C, a - k, x - k); \
    K("k - a", C, k - a, k - x); \
    K("a * k", C, a * k, x * k); \
    K("k * a", C, k * a, k * x); \
    K("a / k", C, a / k, x / k); \
    K("k / a", C, k / a, k / x); \
    K("overflowing_add", C, overflowing_add(a, k), overflowing_add(x, k)); \
    K("overflowing_sub", C, overflowing_sub(k, a), overflowing_sub(k, x)); \
    K("overflowing_mul", C, overflowing_mul(a, k), overflowing_mul(x, k)); \
    K("overflowing_div", C, overflowing_div(a, k), overflowing_div(x, k)); \
    K("overflowing_div k/a", C, overflowing_div(k, a), overflowing_div(k, x)); \
    K("a == k", C, a == k, x == k); \
    K("a < k", C, a < k, x < k); \
    K("a >= k", C, a >= k, x >= k); \
    K("a != k", C, a != k, x != k)

template <class T, int N>
void run_type(const char* tn, const std::vector<input_t<N>>& in)
{
    constexpr auto mx {std::numeric_limits<B>::max()};
    constexpr auto inf {std::numeric_limits<B>::infinity()};
    constexpr auto nan {std::numeric_limits<B>::quiet_NaN()};
    constexpr auto tiny {std::numeric_limits<B>::denorm_min()};

    drv::g_canon_nan = true;
    ALL_OPS(0.0);
    ALL_OPS(-0.0);
    ALL_OPS(1.0);
    ALL_OPS(-1.0);
    ALL_OPS(2.0);
    ALL_OPS(0.5);
    ALL_OPS(mx);
    ALL_OPS(-mx);
    ALL_OPS(tiny);
    ALL_OPS(inf);
    ALL_OPS(-inf);
    ALL_OPS(nan);
    drv::g_canon_nan = false;
}

template <int N>
void run_n()
{
    const auto in {make_inputs<N>(1500U)};
    run_type<T_throw, N>("throw", in);
    run_type<T_sat, N>("sat", in);
    run_type<T_hand, N>("handler", in);
    std::printf("done N=%d cases=%ld mismatches=%ld\n", N, drv::g_cases, drv::g_mismatches);
    std::fflush(stdout);
}

int main()
{
#ifdef NONE
    run_n<NONE>();
#else
    run_n<static_cast<int>(16U / sizeof(B))>();
    run_n<3>();
    run_n<1>();
    run_n<7>();
#endif
    std::printf("TOTAL cases=%ld mismatches=%ld\n", drv::g_cases, drv::g_mismatches);
    return drv::g_mismatches == 0 ? 0 : 1;
}
