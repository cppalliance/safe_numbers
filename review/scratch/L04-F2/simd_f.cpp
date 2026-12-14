// H2b: float SIMD forms, constant evaluation vs runtime vs the scalar loop.
// -DSN_F=32|64 -DSN_POL=0|1|2 (throwing, sat_, fallback handler), N = 4.
#include <boost/safe_numbers.hpp>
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
#include <span>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef SN_F
#  define SN_F 64
#endif
#ifndef SN_POL
#  define SN_POL 0
#endif

struct fb_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind, const U value, const char*) const noexcept -> U
    {
        return value;
    }
};

#if SN_F == 32
using B = float;
using bits_t = std::uint32_t;
#  if SN_POL == 0
using T = f32;
using TO = sat_f32;
#  elif SN_POL == 1
using T = sat_f32;
using TO = f32;
#  else
using T = basic_f32<fb_handler>;
using TO = sat_f32;
#  endif
#else
using B = double;
using bits_t = std::uint64_t;
#  if SN_POL == 0
using T = f64;
using TO = sat_f64;
#  elif SN_POL == 1
using T = sat_f64;
using TO = f64;
#  else
using T = basic_f64<fb_handler>;
using TO = sat_f64;
#  endif
#endif

constexpr int N {4};
constexpr std::size_t NZ {4};
using V = simd::vec<T, N>;
using arr_t = std::array<T, NZ>;
constexpr bool is_throw {SN_POL == 0};

constexpr auto& edges {sn::edges::float_edges<B>};
constexpr int NE {static_cast<int>(std::size(edges))};
constexpr int NP {NE * NE};
constexpr int NV {3 * NP};

constexpr auto lane_value(const int k, const int w, const int j) -> B
{
    const int fam {k / NP};
    const int p {k % NP};
    int q {p};
    if (fam == 0)
    {
        q = (p + j * 37) % NP;
    }
    else if (fam == 2 && j != p % N)
    {
        return B {1};
    }
    return std::bit_cast<B>(static_cast<bits_t>(w == 0 ? edges[static_cast<std::size_t>(q / NE)] : edges[static_cast<std::size_t>(q % NE)]));
}

constexpr auto lanes_of(const int k, const int w) -> std::array<B, NZ>
{
    std::array<B, NZ> r {};
    for (int j {}; j < N; ++j)
    {
        r[static_cast<std::size_t>(j)] = lane_value(k, w, j);
    }
    return r;
}

constexpr auto safe_lanes(const std::array<B, NZ>& r) -> arr_t
{
    return arr_t {T {r[0]}, T {r[1]}, T {r[2]}, T {r[3]}};
}

struct res_t
{
    std::array<std::uint64_t, 4> v {};
    std::uint32_t m {};
    int state {};
    int exc {};
    std::array<char, 96> msg {};
};

constexpr auto is_nan_bits(const std::uint64_t b) -> bool
{
    const auto x {std::bit_cast<B>(static_cast<bits_t>(b))};
    return x != x;
}

// Bit-identical lanes; any NaN matches any NaN (payloads are not part of the contract)
constexpr auto same_value(const res_t& x, const res_t& y) -> bool
{
    if (x.state != y.state)
    {
        return false;
    }
    if (x.state == 2)
    {
        return true;
    }
    for (std::size_t j {}; j < 4; ++j)
    {
        if (x.v[j] != y.v[j] && !(is_nan_bits(x.v[j]) && is_nan_bits(y.v[j])))
        {
            return false;
        }
    }
    return x.m == y.m;
}

template <typename U>
    requires detail::is_library_type_v<U>
constexpr auto bits_of(const U x) -> std::uint64_t
{
    return static_cast<std::uint64_t>(std::bit_cast<bits_t>(static_cast<B>(x)));
}

template <typename U>
    requires detail::is_library_type_v<U>
constexpr auto to_res(const U x) -> res_t
{
    res_t r {};
    r.v[0] = bits_of(x);
    return r;
}

constexpr auto to_res(const bool x) -> res_t
{
    res_t r {};
    r.m = x ? 1U : 0U;
    return r;
}

template <typename U>
constexpr auto to_res(const simd::vec<U, N>& x) -> res_t
{
    res_t r {};
    for (int j {}; j < N; ++j)
    {
        r.v[static_cast<std::size_t>(j)] = bits_of(x[j]);
    }
    return r;
}

template <typename M>
    requires requires (const M& m) { { m[0] } -> std::same_as<bool>; { M::size() }; }
constexpr auto to_res(const M& mk) -> res_t
{
    res_t r {};
    for (int j {}; j < N; ++j)
    {
        if (mk[j])
        {
            r.m |= (1U << j);
        }
    }
    return r;
}

template <typename U, typename K>
constexpr auto to_res(const std::pair<simd::vec<U, N>, K>& x) -> res_t
{
    res_t r {to_res(x.first)};
    r.m = to_res(x.second).m;
    return r;
}

template <typename U>
constexpr auto to_res(const std::array<U, NZ>& x) -> res_t
{
    res_t r {};
    for (std::size_t j {}; j < NZ; ++j)
    {
        r.v[j] = bits_of(x[j]);
    }
    return r;
}

template <typename U>
    requires detail::is_library_type_v<U>
constexpr auto put(res_t& r, const std::size_t j, const U x) -> void { r.v[j] = bits_of(x); }
constexpr auto put(res_t& r, const std::size_t j, const bool x) -> void { if (x) { r.m |= (1U << j); } }
template <typename U>
constexpr auto put(res_t& r, const std::size_t j, const std::pair<U, bool>& x) -> void { r.v[j] = bits_of(x.first); put(r, j, x.second); }

template <typename F>
constexpr auto lanewise(const arr_t& a, const arr_t& b, F f) -> res_t
{
    res_t r {};
    for (std::size_t j {}; j < NZ; ++j)
    {
        put(r, j, f(a[j], b[j]));
    }
    return r;
}

template <typename F>
auto guarded(F f) -> res_t
{
    auto fail = [](const int kind, const char* w)
    {
        res_t r {};
        r.state = 2;
        r.exc = kind;
        std::strncpy(r.msg.data(), w, r.msg.size() - 1);
        return r;
    };
    try { return f(); }
    catch (const std::overflow_error& e) { return fail(1, e.what()); }
    catch (const std::underflow_error& e) { return fail(2, e.what()); }
    catch (const std::domain_error& e) { return fail(3, e.what()); }
    catch (const std::exception& e) { return fail(4, e.what()); }
}

// Does the IEEE result of x op y stay finite? Decided without evaluating a non-finite operation.
constexpr auto mag(const B x) -> B { return x < B {0} ? -x : x; }
constexpr auto finite(const B x) -> bool { return x == x && mag(x) <= std::numeric_limits<B>::max(); }

constexpr auto nonfinite_result(const int op, const T tx, const T ty) -> bool
{
    constexpr B mx {std::numeric_limits<B>::max()};
    constexpr B half_ulp_guard {mx / B {4}};
    const B x {static_cast<B>(tx)};
    const B y {static_cast<B>(ty)};
    if (!finite(x) || !finite(y))
    {
        return true; // any non-finite operand gives a non-finite result or an error for these inputs
    }
    switch (op)
    {
        case 0: return mag(x) > half_ulp_guard && mag(y) > half_ulp_guard && (x > B {0}) == (y > B {0});
        case 1: return mag(x) > half_ulp_guard && mag(y) > half_ulp_guard && (x > B {0}) != (y > B {0});
        case 2: return mag(y) > B {1} && mag(x) > mx / mag(y) / B {2};
        default: return y == B {0} || (mag(y) < B {1} && mag(x) > mx * mag(y) / B {2});
    }
}

template <int OP>
constexpr auto any_nonfinite(const arr_t& a, const arr_t& b) -> bool
{
    for (std::size_t j {}; j < NZ; ++j)
    {
        if (nonfinite_result(OP, a[j], b[j]))
        {
            return true;
        }
    }
    return false;
}

constexpr auto any_nan(const arr_t& a) -> bool
{
    for (std::size_t j {}; j < NZ; ++j)
    {
        const B x {static_cast<B>(a[j])};
        if (x != x)
        {
            return true;
        }
    }
    return false;
}

// kind: 0 never skipped; 1 arithmetic (skipped in constant evaluation when a lane is not finite,
// L04-F1-02); 2 precondition (skipped everywhere when it does not hold)
#define SN_FORM(id, label, kind_, vexpr, sexpr, texpr)                                     \
    struct id                                                                              \
    {                                                                                      \
        static constexpr const char* name {label};                                         \
        static constexpr int kind {kind_};                                                 \
        static constexpr auto v(const V& a, const V& b) -> res_t                           \
        {                                                                                  \
            static_cast<void>(a);                                                          \
            static_cast<void>(b);                                                          \
            return to_res(vexpr);                                                          \
        }                                                                                  \
        static constexpr auto s(const arr_t& la, const arr_t& lb) -> res_t                 \
        {                                                                                  \
            static_cast<void>(la);                                                         \
            static_cast<void>(lb);                                                         \
            return sexpr;                                                                  \
        }                                                                                  \
        static constexpr auto t(const arr_t& la, const arr_t& lb) -> bool                  \
        {                                                                                  \
            static_cast<void>(la);                                                         \
            static_cast<void>(lb);                                                         \
            return texpr;                                                                  \
        }                                                                                  \
    };

#define LW(expr) lanewise(la, lb, [](const T x, const T y) { static_cast<void>(x); static_cast<void>(y); return (expr); })

SN_FORM(f_add, "a + b", 1, a + b, LW(x + y), any_nonfinite<0>(la, lb))
SN_FORM(f_sub, "a - b", 1, a - b, LW(x - y), any_nonfinite<1>(la, lb))
SN_FORM(f_mul, "a * b", 1, a * b, LW(x * y), any_nonfinite<2>(la, lb))
SN_FORM(f_div, "a / b", 1, a / b, LW(x / y), any_nonfinite<3>(la, lb))
SN_FORM(f_badd, "a + T", 1, a + b[0], lanewise(la, lb, [s = lb[0]](const T x, T) { return x + s; }), any_nonfinite<0>(la, arr_t {lb[0], lb[0], lb[0], lb[0]}))
SN_FORM(f_bdiv, "T / b", 1, a[0] / b, lanewise(la, lb, [s = la[0]](T, const T y) { return s / y; }), any_nonfinite<3>(arr_t {la[0], la[0], la[0], la[0]}, lb))
SN_FORM(f_oadd, "overflowing_add", 1, simd::overflowing_add(a, b), LW(overflowing_add(x, y)), any_nonfinite<0>(la, lb))
SN_FORM(f_osub, "overflowing_sub", 1, simd::overflowing_sub(a, b), LW(overflowing_sub(x, y)), any_nonfinite<1>(la, lb))
SN_FORM(f_omul, "overflowing_mul", 1, simd::overflowing_mul(a, b), LW(overflowing_mul(x, y)), any_nonfinite<2>(la, lb))
SN_FORM(f_odiv, "overflowing_div", 1, simd::overflowing_div(a, b), LW(overflowing_div(x, y)), any_nonfinite<3>(la, lb))
SN_FORM(f_eq, "a == b", 0, a == b, LW(x == y), false)
SN_FORM(f_ne, "a != b", 0, a != b, LW(x != y), false)
SN_FORM(f_lt, "a < b", 0, a < b, LW(x < y), false)
SN_FORM(f_le, "a <= b", 0, a <= b, LW(x <= y), false)
SN_FORM(f_gt, "a > b", 0, a > b, LW(x > y), false)
SN_FORM(f_ge, "a >= b", 0, a >= b, LW(x >= y), false)
SN_FORM(f_beq, "a == T", 0, a == b[0], lanewise(la, lb, [s = lb[0]](const T x, T) { return x == s; }), false)
SN_FORM(f_min, "min", 0, simd::min(a, b), LW(std::min(x, y)), false)
SN_FORM(f_max, "max", 0, simd::max(a, b), LW(std::max(x, y)), false)
SN_FORM(f_select, "select", 0, simd::select(a < b, a, b), LW(x < y ? x : y), false)
SN_FORM(f_clamp, "clamp", 2, simd::clamp(a, V {T {B {-2}}}, V {T {B {3}}}), LW(std::clamp(x, T {B {-2}}, T {B {3}})), false)
SN_FORM(f_all, "all_of", 0, all_of(a <= b), [&] { bool r {true}; for (std::size_t j {}; j < NZ; ++j) { r = r && (la[j] <= lb[j]); } return to_res(r); }(), false)
SN_FORM(f_any, "any_of", 0, any_of(a < b), [&] { bool r {false}; for (std::size_t j {}; j < NZ; ++j) { r = r || (la[j] < lb[j]); } return to_res(r); }(), false)
SN_FORM(f_rmin, "reduce_min", 2, simd::reduce_min(a), [&] { auto acc {la[0]}; for (std::size_t j {1}; j < NZ; ++j) { acc = std::min(acc, la[j]); } return to_res(acc); }(), any_nan(la))
SN_FORM(f_rmax, "reduce_max", 2, simd::reduce_max(b), [&] { auto acc {lb[0]}; for (std::size_t j {1}; j < NZ; ++j) { acc = std::max(acc, lb[j]); } return to_res(acc); }(), any_nan(lb))

constexpr auto v_store(const V& a) -> arr_t { arr_t out {T {B {0}}, T {B {0}}, T {B {0}}, T {B {0}}}; simd::unchecked_store(a, out); return out; }
constexpr auto v_pstore(const V& a, const std::size_t n) -> arr_t
{
    arr_t out {T {B {0}}, T {B {0}}, T {B {0}}, T {B {0}}};
    simd::partial_store(a, std::span<T> {out.data(), n});
    return out;
}
constexpr auto s_partial(const arr_t& la, const std::size_t n) -> arr_t
{
    arr_t out {T {B {0}}, T {B {0}}, T {B {0}}, T {B {0}}};
    for (std::size_t j {}; j < n; ++j)
    {
        out[j] = la[j];
    }
    return out;
}

SN_FORM(f_load, "store then load", 0, simd::unchecked_load<V>(static_cast<arr_t>(v_store(a))), to_res(la), false)
SN_FORM(f_pload, "partial_load(span 3)", 0, [&] { const auto src {v_store(b)}; return simd::partial_load<V>(std::span<const T> {src.data(), 3}); }(), to_res(s_partial(lb, 3)), false)
SN_FORM(f_pstore, "partial_store(span 2)", 0, v_pstore(a, 2), to_res(s_partial(la, 2)), false)
SN_FORM(f_array, "array round trip", 0, (V {static_cast<std::array<B, NZ>>(a)}), to_res(la), false)
SN_FORM(f_policy, "vec<other policy>(a)", 0, (simd::vec<TO, N> {a}), LW(TO {static_cast<B>(x)}), false)

static long n_cases {};
static long n_bad {};
static long n_skipped_ce {};

static void show(const char* tag, const res_t& r)
{
    std::printf("    %s: state %d exc %d mask %x lanes %llx %llx %llx %llx \"%s\"\n", tag, r.state, r.exc, r.m,
                static_cast<unsigned long long>(r.v[0]), static_cast<unsigned long long>(r.v[1]),
                static_cast<unsigned long long>(r.v[2]), static_cast<unsigned long long>(r.v[3]), r.msg.data());
}

template <typename F>
constexpr auto ce_table() -> std::array<res_t, static_cast<std::size_t>(NV)>
{
    std::array<res_t, static_cast<std::size_t>(NV)> tab {};
    for (int k {}; k < NV; ++k)
    {
        const auto ra {lanes_of(k, 0)};
        const auto rb {lanes_of(k, 1)};
        if (F::t(safe_lanes(ra), safe_lanes(rb)))
        {
            tab[static_cast<std::size_t>(k)].state = 3; // not evaluated in constant evaluation
        }
        else
        {
            tab[static_cast<std::size_t>(k)] = F::v(V {ra}, V {rb});
        }
    }
    return tab;
}

template <typename F>
void run_form()
{
    static constexpr auto tab {ce_table<F>()};
    long bad {};
    for (int k {}; k < NV; ++k)
    {
        const auto ra {sn::opaque(lanes_of(k, 0))};
        const auto rb {sn::opaque(lanes_of(k, 1))};
        const auto la {safe_lanes(ra)};
        const auto lb {safe_lanes(rb)};
        const bool skip {F::t(la, lb)};
        if (F::kind == 2 && skip)
        {
            continue;
        }
        ++n_cases;
        const auto rv {guarded([&] { return F::v(V {ra}, V {rb}); })};
        const auto rs {guarded([&] { return F::s(la, lb); })};
        const auto& ce {tab[static_cast<std::size_t>(k)]};
        const char* why {nullptr};
        if (!same_value(rv, rs))
        {
            why = "vector differs from scalar loop";
        }
        else if (rv.state == 2 && (rv.exc != rs.exc || std::strcmp(rv.msg.data(), rs.msg.data()) != 0))
        {
            why = "vector exception differs from scalar loop";
        }
        else if (ce.state == 3)
        {
            ++n_skipped_ce;
        }
        else if (!same_value(ce, rv))
        {
            why = "constant evaluation differs from runtime";
        }
        if (why != nullptr && ++bad <= 3)
        {
            std::printf("MISMATCH %s input %d: %s\n", F::name, k, why);
            show("constant", ce);
            show("runtime ", rv);
            show("scalar  ", rs);
        }
    }
    n_bad += bad;
    #ifdef SN_VERBOSE
    std::printf("%-24s bad %ld\n", F::name, bad);
    #endif
}

int main()
{
    run_form<f_add>(); run_form<f_sub>(); run_form<f_mul>(); run_form<f_div>(); run_form<f_badd>(); run_form<f_bdiv>();
    run_form<f_oadd>(); run_form<f_osub>(); run_form<f_omul>(); run_form<f_odiv>();
    run_form<f_eq>(); run_form<f_ne>(); run_form<f_lt>(); run_form<f_le>(); run_form<f_gt>(); run_form<f_ge>(); run_form<f_beq>();
    run_form<f_min>(); run_form<f_max>(); run_form<f_select>(); run_form<f_clamp>(); run_form<f_all>(); run_form<f_any>();
    run_form<f_rmin>(); run_form<f_rmax>();
    run_form<f_load>(); run_form<f_pload>(); run_form<f_pstore>(); run_form<f_array>(); run_form<f_policy>();
    std::printf("f%d policy %d: cases %ld, mismatches %ld, arithmetic inputs not evaluated in constant evaluation %ld\n",
                SN_F, SN_POL, n_cases, n_bad, n_skipped_ce);
    return n_bad != 0 ? 1 : 0;
}
