// H2: SIMD forms in constant evaluation vs runtime vs the scalar loop (C.SIMD.RULE.1, RULE.2).
// Build with -DSN_BITS=8|16|32|64 -DSN_SIGNED=0|1 -DSN_POL=0|1|2 (throw, saturate, handler)
// and -DSN_N=<lanes>.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace boost::safe_numbers;
namespace bsn = boost::safe_numbers;

#ifndef SN_BITS
#  define SN_BITS 8
#endif
#ifndef SN_SIGNED
#  define SN_SIGNED 0
#endif
#ifndef SN_POL
#  define SN_POL 0
#endif
#ifndef SN_N
#  define SN_N 4
#endif

struct fb_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind, const U value, const char*) const noexcept -> U
    {
        return value;
    }
};

#if SN_POL == 0
#  define SN_TYPE(name) name
#  define SN_WIDE(name) name
#elif SN_POL == 1
#  define SN_TYPE(name) sat_##name
#  define SN_WIDE(name) sat_##name
#else
#  define SN_TYPE(name) basic_##name<fb_handler>
#  define SN_WIDE(name) basic_##name<fb_handler>
#endif

#if SN_SIGNED == 0
#  if SN_BITS == 8
using T = SN_TYPE(u8);
using TN = SN_TYPE(u8);
using TW = SN_TYPE(u16);
#  elif SN_BITS == 16
using T = SN_TYPE(u16);
using TN = SN_TYPE(u8);
using TW = SN_TYPE(u32);
#  elif SN_BITS == 32
using T = SN_TYPE(u32);
using TN = SN_TYPE(u16);
using TW = SN_TYPE(u64);
#  else
using T = SN_TYPE(u64);
using TN = SN_TYPE(u32);
using TW = SN_TYPE(u64);
#  endif
#else
#  if SN_BITS == 8
using T = SN_TYPE(i8);
using TN = SN_TYPE(i8);
using TW = SN_TYPE(i16);
#  elif SN_BITS == 16
using T = SN_TYPE(i16);
using TN = SN_TYPE(i8);
using TW = SN_TYPE(i32);
#  elif SN_BITS == 32
using T = SN_TYPE(i32);
using TN = SN_TYPE(i16);
using TW = SN_TYPE(i64);
#  else
using T = SN_TYPE(i64);
using TN = SN_TYPE(i32);
using TW = SN_TYPE(i64);
#  endif
#endif

constexpr int N {SN_N};
constexpr std::size_t NZ {static_cast<std::size_t>(N)};
using B = T::basis_type;
using V = simd::vec<T, N>;
using arr_t = std::array<T, NZ>;
using P = overflow_policy;

constexpr bool is_throw {SN_POL == 0};
constexpr bool is_sat {SN_POL == 1};

// ---------------- inputs ----------------

#if SN_SIGNED == 0
constexpr auto edges {[]
{
    constexpr B mx {std::numeric_limits<B>::max()};
    constexpr int d {std::numeric_limits<B>::digits};
    constexpr B h {static_cast<B>(B {1} << (d / 2))};
    return std::array<B, 17> {B {0}, B {1}, B {2}, B {3}, static_cast<B>(d - 1), static_cast<B>(d), static_cast<B>(d + 1),
                              mx, static_cast<B>(mx - 1), static_cast<B>(mx / 2), static_cast<B>(mx / 2 + 1),
                              static_cast<B>(h - 1), h, static_cast<B>(h + 1), static_cast<B>(B {1} << (d - 2)),
                              static_cast<B>(mx / 3), static_cast<B>(mx / 3 * 2)};
}()};
#else
constexpr auto edges {[]
{
    constexpr B mx {std::numeric_limits<B>::max()};
    constexpr B mn {std::numeric_limits<B>::min()};
    constexpr int d {std::numeric_limits<B>::digits};
    constexpr B h {static_cast<B>(B {1} << ((d + 1) / 2))};
    return std::array<B, 19> {B {0}, B {1}, B {2}, B {3}, B {-1}, B {-2}, B {-3},
                              mx, static_cast<B>(mx - 1), mn, static_cast<B>(mn + 1),
                              static_cast<B>(mx / 2), static_cast<B>(mx / 2 + 1), static_cast<B>(mn / 2), static_cast<B>(mn / 2 - 1),
                              static_cast<B>(h - 1), h, static_cast<B>(-h), static_cast<B>(-h + 1)};
}()};
#endif

constexpr int NE {static_cast<int>(edges.size())};
constexpr int NP {NE * NE};
#ifndef SN_FAMILIES
#  define SN_FAMILIES 3
#endif
constexpr int NV {SN_FAMILIES * NP};

// Vector k, operand w (0 = a, 1 = b), lane j
constexpr auto lane_value(const int k, const int w, const int j) -> B
{
    const int fam {k / NP};
    const int p {k % NP};
    int q {p};
    if (fam == 0)
    {
        q = (p + j * 37) % NP;
    }
    else if (fam == 2)
    {
        if (j != p % N)
        {
            return B {1};
        }
    }
    return w == 0 ? edges[static_cast<std::size_t>(q / NE)] : edges[static_cast<std::size_t>(q % NE)];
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
    arr_t s {};
    for (std::size_t j {}; j < NZ; ++j)
    {
        s[j] = T {r[j]};
    }
    return s;
}

// ---------------- results ----------------

struct res_t
{
    std::array<std::uint64_t, 16> v {};
    std::uint32_t m {};
    int state {}; // 0 value, 1 nullopt, 2 threw (or skipped in constant evaluation)
    int exc {};   // runtime only: 1 overflow, 2 underflow, 3 domain, 4 other
    std::array<char, 96> msg {};
};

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
    return x.v == y.v && x.m == y.m;
}

template <typename U>
constexpr auto bits_of(const U x) -> std::uint64_t
{
    using UB = typename U::basis_type;
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<UB>(x)));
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

constexpr auto to_res(const int x) -> res_t
{
    res_t r {};
    r.v[0] = static_cast<std::uint64_t>(static_cast<std::int64_t>(x));
    return r;
}

template <typename U, int M>
constexpr auto to_res(const simd::vec<U, M>& x) -> res_t
{
    res_t r {};
    for (int j {}; j < M; ++j)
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
    for (int j {}; j < static_cast<int>(M::size()); ++j)
    {
        if (mk[j])
        {
            r.m |= (1U << j);
        }
    }
    return r;
}

template <typename U, int M, typename K>
constexpr auto to_res(const std::pair<simd::vec<U, M>, K>& x) -> res_t
{
    res_t r {to_res(x.first)};
    r.m = to_res(x.second).m;
    return r;
}

template <typename U, int M>
constexpr auto to_res(const std::optional<simd::vec<U, M>>& x) -> res_t
{
    if (!x.has_value())
    {
        res_t r {};
        r.state = 1;
        return r;
    }
    return to_res(*x);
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

// Scalar loop: f(x, y) per lane, results merged into one res_t
template <typename U>
    requires detail::is_library_type_v<U>
constexpr auto put(res_t& r, const std::size_t j, const U x) -> void
{
    r.v[j] = bits_of(x);
}

constexpr auto put(res_t& r, const std::size_t j, const bool x) -> void
{
    if (x)
    {
        r.m |= (1U << j);
    }
}

template <typename U>
constexpr auto put(res_t& r, const std::size_t j, const std::pair<U, bool>& x) -> void
{
    r.v[j] = bits_of(x.first);
    put(r, j, x.second);
}

template <typename U>
constexpr auto put(res_t& r, const std::size_t j, const std::optional<U>& x) -> void
{
    if (!x.has_value())
    {
        r.state = 1;
    }
    else
    {
        r.v[j] = bits_of(*x);
    }
}

template <typename F>
constexpr auto lanewise(const arr_t& a, const arr_t& b, F f) -> res_t
{
    res_t r {};
    for (std::size_t j {}; j < NZ; ++j)
    {
        put(r, j, f(a[j], b[j]));
    }
    if (r.state == 1)
    {
        r.v = {};
        r.m = 0;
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
    try
    {
        return f();
    }
    catch (const std::overflow_error& e)
    {
        return fail(1, e.what());
    }
    catch (const std::underflow_error& e)
    {
        return fail(2, e.what());
    }
    catch (const std::domain_error& e)
    {
        return fail(3, e.what());
    }
    catch (const std::exception& e)
    {
        return fail(4, e.what());
    }
}

// ---------------- lane error predicates (which lanes make a throwing form throw) ----------------

constexpr auto e_never(T, T) -> bool { return false; }
constexpr auto e_zero(const T, const T y) -> bool { return y == T {B {0}}; }

#define SN_ERR(name, call)                                             \
    constexpr auto name(const T x, const T y) -> bool                  \
    {                                                                  \
        static_cast<void>(x);                                          \
        static_cast<void>(y);                                          \
        return !(call).has_value();                                    \
    }

SN_ERR(c_add, checked_add(x, y))
SN_ERR(c_sub, checked_sub(x, y))
SN_ERR(c_mul, checked_mul(x, y))
SN_ERR(c_div, checked_div(x, y))
SN_ERR(c_mod, checked_mod(x, y))
#if SN_SIGNED == 0
SN_ERR(c_shl, checked_shl(x, y))
SN_ERR(c_shr, checked_shr(x, y))
#endif
SN_ERR(c_inc, checked_add(x, T {B {1}}))
SN_ERR(c_dec, checked_sub(x, T {B {1}}))
#if SN_SIGNED == 1
SN_ERR(c_neg, checked_sub(T {B {0}}, x))
#endif

// Error predicate of the element type's own operator
#define SN_TYPE_ERR(name, thrower, satter)                             \
    constexpr auto name(const T x, const T y) -> bool                  \
    {                                                                  \
        return is_throw ? thrower(x, y) : (is_sat ? satter(x, y) : false); \
    }

SN_TYPE_ERR(t_add, c_add, e_never)
SN_TYPE_ERR(t_sub, c_sub, e_never)
SN_TYPE_ERR(t_mul, c_mul, e_never)
SN_TYPE_ERR(t_div, c_div, e_zero)
SN_TYPE_ERR(t_mod, c_mod, e_zero)
#if SN_SIGNED == 0
SN_TYPE_ERR(t_shl, c_shl, e_never)
SN_TYPE_ERR(t_shr, c_shr, e_never)
#endif
SN_TYPE_ERR(t_inc, c_inc, e_never)
SN_TYPE_ERR(t_dec, c_dec, e_never)
#if SN_SIGNED == 1
SN_TYPE_ERR(t_neg, c_neg, e_never)
#endif

template <typename E>
constexpr auto any_lane(const arr_t& a, const arr_t& b, E e) -> bool
{
    for (std::size_t j {}; j < NZ; ++j)
    {
        if (e(a[j], b[j]))
        {
            return true;
        }
    }
    return false;
}

// Left fold error for reduce
template <typename C>
constexpr auto fold_err(const arr_t& a, C checked) -> bool
{
    if (!is_throw)
    {
        return false;
    }
    auto acc {a[0]};
    for (std::size_t j {1}; j < NZ; ++j)
    {
        const auto r {checked(acc, a[j])};
        if (!r.has_value())
        {
            return true;
        }
        acc = *r;
    }
    return false;
}

// ---------------- forms ----------------

// Each form: v(a, b) on vectors, s(la, lb) the scalar loop, t(la, lb) whether the form throws
#define SN_FORM(id, label, vexpr, sexpr, texpr)                                            \
    struct id                                                                              \
    {                                                                                      \
        static constexpr const char* name {label};                                         \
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
#define ANY(e) any_lane(la, lb, e)

// Statement forms need a helper
constexpr auto v_preinc(V a) -> V { ++a; return a; }
constexpr auto v_predec(V a) -> V { --a; return a; }
constexpr auto v_postinc(V a) -> std::pair<V, V> { const auto old {a++}; return {old, a}; }
constexpr auto v_postdec(V a) -> std::pair<V, V> { const auto old {a--}; return {old, a}; }
constexpr auto s_preinc(T x) -> T { ++x; return x; }
constexpr auto s_predec(T x) -> T { --x; return x; }
constexpr auto s_postinc_old(T x) -> T { const auto old {x++}; return old; }

constexpr auto v_cadd(V a, const V& b) -> V { a += b; return a; }
constexpr auto v_csub(V a, const V& b) -> V { a -= b; return a; }
constexpr auto v_cmul(V a, const V& b) -> V { a *= b; return a; }
constexpr auto v_cdiv(V a, const V& b) -> V { a /= b; return a; }
constexpr auto v_cmod(V a, const V& b) -> V { a %= b; return a; }

SN_FORM(f_add, "a + b", a + b, LW(x + y), ANY(t_add))
SN_FORM(f_sub, "a - b", a - b, LW(x - y), ANY(t_sub))
SN_FORM(f_mul, "a * b", a * b, LW(x * y), ANY(t_mul))
SN_FORM(f_div, "a / b", a / b, LW(x / y), ANY(t_div))
SN_FORM(f_mod, "a % b", a % b, LW(x % y), ANY(t_mod))
SN_FORM(f_cadd, "a += b", v_cadd(a, b), LW(x + y), ANY(t_add))
SN_FORM(f_csub, "a -= b", v_csub(a, b), LW(x - y), ANY(t_sub))
SN_FORM(f_cmul, "a *= b", v_cmul(a, b), LW(x * y), ANY(t_mul))
SN_FORM(f_cdiv, "a /= b", v_cdiv(a, b), LW(x / y), ANY(t_div))
SN_FORM(f_cmod, "a %= b", v_cmod(a, b), LW(x % y), ANY(t_mod))
SN_FORM(f_badd, "a + T", a + b[0], lanewise(la, lb, [s = lb[0]](const T x, T) { return x + s; }), any_lane(la, lb, [s = lb[0]](const T x, T) { return t_add(x, s); }))
SN_FORM(f_bsub, "T - b", a[0] - b, lanewise(la, lb, [s = la[0]](T, const T y) { return s - y; }), any_lane(la, lb, [s = la[0]](T, const T y) { return t_sub(s, y); }))
SN_FORM(f_bmul, "a * T", a * b[N - 1], lanewise(la, lb, [s = lb[NZ - 1]](const T x, T) { return x * s; }), any_lane(la, lb, [s = lb[NZ - 1]](const T x, T) { return t_mul(x, s); }))
SN_FORM(f_bdiv, "T / b", a[0] / b, lanewise(la, lb, [s = la[0]](T, const T y) { return s / y; }), any_lane(la, lb, [s = la[0]](T, const T y) { return t_div(s, y); }))
SN_FORM(f_bmod, "a % T", a % b[0], lanewise(la, lb, [s = lb[0]](const T x, T) { return x % s; }), any_lane(la, lb, [s = lb[0]](const T x, T) { return t_mod(x, s); }))
SN_FORM(f_preinc, "++a", v_preinc(a), LW(s_preinc(x)), ANY(t_inc))
SN_FORM(f_predec, "--a", v_predec(a), LW(s_predec(x)), ANY(t_dec))
SN_FORM(f_postinc_old, "a++ (old)", v_postinc(a).first, LW(s_postinc_old(x)), ANY(t_inc))
SN_FORM(f_postinc_new, "a++ (new)", v_postinc(a).second, LW(s_preinc(x)), ANY(t_inc))
SN_FORM(f_postdec_new, "a-- (new)", v_postdec(a).second, LW(s_predec(x)), ANY(t_dec))
SN_FORM(f_uplus, "+a", +a, LW(+x), false)

SN_FORM(f_sat_add, "saturating_add", simd::saturating_add(a, b), LW(saturating_add(x, y)), false)
SN_FORM(f_sat_sub, "saturating_sub", simd::saturating_sub(a, b), LW(saturating_sub(x, y)), false)
SN_FORM(f_sat_mul, "saturating_mul", simd::saturating_mul(a, b), LW(saturating_mul(x, y)), false)
SN_FORM(f_sat_div, "saturating_div", simd::saturating_div(a, b), LW(saturating_div(x, y)), ANY(e_zero))
SN_FORM(f_sat_mod, "saturating_mod", simd::saturating_mod(a, b), LW(saturating_mod(x, y)), ANY(e_zero))
SN_FORM(f_ovf_add, "overflowing_add", simd::overflowing_add(a, b), LW(overflowing_add(x, y)), false)
SN_FORM(f_ovf_sub, "overflowing_sub", simd::overflowing_sub(a, b), LW(overflowing_sub(x, y)), false)
SN_FORM(f_ovf_mul, "overflowing_mul", simd::overflowing_mul(a, b), LW(overflowing_mul(x, y)), false)
SN_FORM(f_ovf_div, "overflowing_div", simd::overflowing_div(a, b), LW(overflowing_div(x, y)), ANY(e_zero))
SN_FORM(f_ovf_mod, "overflowing_mod", simd::overflowing_mod(a, b), LW(overflowing_mod(x, y)), ANY(e_zero))
SN_FORM(f_chk_add, "checked_add", simd::checked_add(a, b), LW(checked_add(x, y)), false)
SN_FORM(f_chk_sub, "checked_sub", simd::checked_sub(a, b), LW(checked_sub(x, y)), false)
SN_FORM(f_chk_mul, "checked_mul", simd::checked_mul(a, b), LW(checked_mul(x, y)), false)
SN_FORM(f_chk_div, "checked_div", simd::checked_div(a, b), LW(checked_div(x, y)), false)
SN_FORM(f_chk_mod, "checked_mod", simd::checked_mod(a, b), LW(checked_mod(x, y)), false)
// strict_*: success inputs only (an error exits); t() marks the error inputs as skipped
SN_FORM(f_str_add, "strict_add", simd::strict_add(a, b), LW(strict_add(x, y)), ANY(c_add))
SN_FORM(f_str_sub, "strict_sub", simd::strict_sub(a, b), LW(strict_sub(x, y)), ANY(c_sub))
SN_FORM(f_str_mul, "strict_mul", simd::strict_mul(a, b), LW(strict_mul(x, y)), ANY(c_mul))
SN_FORM(f_str_div, "strict_div", simd::strict_div(a, b), LW(strict_div(x, y)), ANY(c_div))
SN_FORM(f_str_mod, "strict_mod", simd::strict_mod(a, b), LW(strict_mod(x, y)), ANY(c_mod))
#if SN_BITS < 64
SN_FORM(f_wid_add, "widening_add", simd::widening_add(a, b), LW(widening_add(x, y)), false)
SN_FORM(f_wid_mul, "widening_mul", simd::widening_mul(a, b), LW(widening_mul(x, y)), false)
SN_FORM(f_g_wid_add, "add<widen>", simd::add<P::widen>(a, b), LW(bsn::add<P::widen>(x, y)), false)
SN_FORM(f_g_wid_mul, "mul<widen>", simd::mul<P::widen>(a, b), LW(bsn::mul<P::widen>(x, y)), false)
#endif
SN_FORM(f_g_thr_add, "add<throw>", simd::add<P::throw_exception>(a, b), LW(bsn::add<P::throw_exception>(x, y)), ANY(c_add))
SN_FORM(f_g_thr_sub, "sub<throw>", simd::sub<P::throw_exception>(a, b), LW(bsn::sub<P::throw_exception>(x, y)), ANY(c_sub))
SN_FORM(f_g_thr_mul, "mul<throw>", simd::mul<P::throw_exception>(a, b), LW(bsn::mul<P::throw_exception>(x, y)), ANY(c_mul))
SN_FORM(f_g_thr_div, "div<throw>", simd::div<P::throw_exception>(a, b), LW(bsn::div<P::throw_exception>(x, y)), ANY(c_div))
SN_FORM(f_g_thr_mod, "mod<throw>", simd::mod<P::throw_exception>(a, b), LW(bsn::mod<P::throw_exception>(x, y)), ANY(c_mod))
SN_FORM(f_g_sat_add, "add<saturate>", simd::add<P::saturate>(a, b), LW(bsn::add<P::saturate>(x, y)), false)
SN_FORM(f_g_sat_sub, "sub<saturate>", simd::sub<P::saturate>(a, b), LW(bsn::sub<P::saturate>(x, y)), false)
SN_FORM(f_g_sat_mul, "mul<saturate>", simd::mul<P::saturate>(a, b), LW(bsn::mul<P::saturate>(x, y)), false)
SN_FORM(f_g_sat_div, "div<saturate>", simd::div<P::saturate>(a, b), LW(bsn::div<P::saturate>(x, y)), ANY(e_zero))
SN_FORM(f_g_sat_mod, "mod<saturate>", simd::mod<P::saturate>(a, b), LW(bsn::mod<P::saturate>(x, y)), ANY(e_zero))
SN_FORM(f_g_ovf_add, "add<overflow_tuple>", simd::add<P::overflow_tuple>(a, b), LW(bsn::add<P::overflow_tuple>(x, y)), false)
SN_FORM(f_g_ovf_mul, "mul<overflow_tuple>", simd::mul<P::overflow_tuple>(a, b), LW(bsn::mul<P::overflow_tuple>(x, y)), false)
SN_FORM(f_g_ovf_div, "div<overflow_tuple>", simd::div<P::overflow_tuple>(a, b), LW(bsn::div<P::overflow_tuple>(x, y)), ANY(e_zero))
SN_FORM(f_g_chk_sub, "sub<checked>", simd::sub<P::checked>(a, b), LW(bsn::sub<P::checked>(x, y)), false)
SN_FORM(f_g_chk_mul, "mul<checked>", simd::mul<P::checked>(a, b), LW(bsn::mul<P::checked>(x, y)), false)
SN_FORM(f_g_chk_mod, "mod<checked>", simd::mod<P::checked>(a, b), LW(bsn::mod<P::checked>(x, y)), false)

SN_FORM(f_eq, "a == b", a == b, LW(x == y), false)
SN_FORM(f_ne, "a != b", a != b, LW(x != y), false)
SN_FORM(f_lt, "a < b", a < b, LW(x < y), false)
SN_FORM(f_le, "a <= b", a <= b, LW(x <= y), false)
SN_FORM(f_gt, "a > b", a > b, LW(x > y), false)
SN_FORM(f_ge, "a >= b", a >= b, LW(x >= y), false)
SN_FORM(f_beq, "a == T", a == b[0], lanewise(la, lb, [s = lb[0]](const T x, T) { return x == s; }), false)
SN_FORM(f_blt, "T < b", a[0] < b, lanewise(la, lb, [s = la[0]](T, const T y) { return s < y; }), false)
SN_FORM(f_min, "min", simd::min(a, b), LW(std::min(x, y)), false)
SN_FORM(f_max, "max", simd::max(a, b), LW(std::max(x, y)), false)
SN_FORM(f_clamp, "clamp", simd::clamp(V {T {B {2}}}, simd::min(a, b), simd::max(a, b)), LW(std::clamp(T {B {2}}, std::min(x, y), std::max(x, y))), false)
SN_FORM(f_select, "select", simd::select(a < b, a, b), LW(x < y ? x : y), false)
SN_FORM(f_all, "all_of", all_of(a < b), to_res(!any_lane(la, lb, [](const T x, const T y) { return !(x < y); })), false)
SN_FORM(f_any, "any_of", any_of(a < b), to_res(any_lane(la, lb, [](const T x, const T y) { return x < y; })), false)
SN_FORM(f_none, "none_of", none_of(a < b), to_res(!any_lane(la, lb, [](const T x, const T y) { return x < y; })), false)
SN_FORM(f_count, "reduce_count", static_cast<int>(reduce_count(a < b)), [&] { int c {}; for (std::size_t j {}; j < NZ; ++j) { c += (la[j] < lb[j]) ? 1 : 0; } return to_res(c); }(), false)
SN_FORM(f_reduce, "reduce +", simd::reduce(a), [&] { auto acc {la[0]}; for (std::size_t j {1}; j < NZ; ++j) { acc = acc + la[j]; } return to_res(acc); }(), fold_err(la, [](const T x, const T y) { return checked_add(x, y); }))
SN_FORM(f_reduce_mul, "reduce *", simd::reduce(b, std::multiplies<> {}), [&] { auto acc {lb[0]}; for (std::size_t j {1}; j < NZ; ++j) { acc = acc * lb[j]; } return to_res(acc); }(), fold_err(lb, [](const T x, const T y) { return checked_mul(x, y); }))
SN_FORM(f_reduce_min, "reduce_min", simd::reduce_min(a), [&] { auto acc {la[0]}; for (std::size_t j {1}; j < NZ; ++j) { acc = std::min(acc, la[j]); } return to_res(acc); }(), false)
SN_FORM(f_reduce_max, "reduce_max", simd::reduce_max(b), [&] { auto acc {lb[0]}; for (std::size_t j {1}; j < NZ; ++j) { acc = std::max(acc, lb[j]); } return to_res(acc); }(), false)

// Loads and stores
constexpr auto v_store(const V& a) -> arr_t { arr_t out {}; simd::unchecked_store(a, out); return out; }
constexpr auto v_store_it(const V& a) -> arr_t { arr_t out {}; simd::unchecked_store(a, out.begin(), static_cast<std::ptrdiff_t>(NZ)); return out; }
constexpr auto v_pstore(const V& a, const std::size_t n) -> arr_t
{
    arr_t out {};
    simd::partial_store(a, std::span<T> {out.data(), n});
    return out;
}
constexpr auto s_partial(const arr_t& la, const std::size_t n) -> arr_t
{
    arr_t out {};
    for (std::size_t j {}; j < n && j < NZ; ++j)
    {
        out[j] = la[j];
    }
    return out;
}

SN_FORM(f_load, "unchecked_load(range)", simd::unchecked_load<V>(static_cast<arr_t>(v_store(a))), to_res(la), false)
SN_FORM(f_load_it, "unchecked_load(it, n)", [&] { const auto src {v_store_it(b)}; return simd::unchecked_load<V>(src.begin(), static_cast<std::ptrdiff_t>(NZ)); }(), to_res(lb), false)
SN_FORM(f_pload, "partial_load(span n-1)", [&] { const auto src {v_store(a)}; return simd::partial_load<V>(std::span<const T> {src.data(), NZ - 1}); }(), to_res(s_partial(la, NZ - 1)), false)
SN_FORM(f_pload_it, "partial_load(it, 1)", [&] { const auto src {v_store(b)}; return simd::partial_load<V>(src.begin(), std::ptrdiff_t {1}); }(), to_res(s_partial(lb, 1)), false)
SN_FORM(f_pload_big, "partial_load(it, n + 0)", [&] { const auto src {v_store(b)}; return simd::partial_load<V>(src.begin(), static_cast<std::ptrdiff_t>(NZ)); }(), to_res(lb), false)
SN_FORM(f_pstore, "partial_store(span n-1)", v_pstore(a, NZ - 1), to_res(s_partial(la, NZ - 1)), false)
SN_FORM(f_pstore0, "partial_store(span 0)", v_pstore(b, 0), to_res(s_partial(lb, 0)), false)
SN_FORM(f_to_array, "to array and back", (V {static_cast<std::array<B, NZ>>(a)}), to_res(la), false)

// Converting constructor: narrower (checked, throws domain_error whatever the policy) and wider
constexpr auto fits_narrow(const T x, T) -> bool
{
    using NB = TN::basis_type;
    const auto raw {static_cast<B>(x)};
    return raw > static_cast<B>(std::numeric_limits<NB>::max()) || raw < static_cast<B>(std::numeric_limits<NB>::min());
}
SN_FORM(f_narrow, "vec<narrower>(a)", (simd::vec<TN, N> {a}), LW(TN {static_cast<TN::basis_type>(x)}), ANY(fits_narrow))
SN_FORM(f_widen, "vec<wider>(a)", (simd::vec<TW, N> {a}), LW(TW {static_cast<TW::basis_type>(static_cast<B>(x))}), false)

#if SN_SIGNED == 0
constexpr auto v_cshl(V a, const V& b) -> V { a <<= b; return a; }
constexpr auto v_cshr(V a, const V& b) -> V { a >>= b; return a; }
constexpr auto v_cand(V a, const V& b) -> V { a &= b; return a; }
constexpr auto v_cor(V a, const V& b) -> V { a |= b; return a; }
constexpr auto v_cxor(V a, const V& b) -> V { a ^= b; return a; }
SN_FORM(f_shl, "a << b", a << b, LW(x << y), ANY(t_shl))
SN_FORM(f_shr, "a >> b", a >> b, LW(x >> y), ANY(t_shr))
SN_FORM(f_cshl, "a <<= b", v_cshl(a, b), LW(x << y), ANY(t_shl))
SN_FORM(f_cshr, "a >>= b", v_cshr(a, b), LW(x >> y), ANY(t_shr))
SN_FORM(f_bshl, "a << T", a << b[0], lanewise(la, lb, [s = lb[0]](const T x, T) { return x << s; }), any_lane(la, lb, [s = lb[0]](const T x, T) { return t_shl(x, s); }))
SN_FORM(f_bshr, "T >> b", a[0] >> b, lanewise(la, lb, [s = la[0]](T, const T y) { return s >> y; }), any_lane(la, lb, [s = la[0]](T, const T y) { return t_shr(s, y); }))
SN_FORM(f_and, "a & b", a & b, LW(x & y), false)
SN_FORM(f_or, "a | b", a | b, LW(x | y), false)
SN_FORM(f_xor, "a ^ b", a ^ b, LW(x ^ y), false)
SN_FORM(f_not, "~a", ~a, LW(~x), false)
SN_FORM(f_cand, "a &= b", v_cand(a, b), LW(x & y), false)
SN_FORM(f_cor, "a |= b", v_cor(a, b), LW(x | y), false)
SN_FORM(f_cxor, "a ^= b", v_cxor(a, b), LW(x ^ y), false)
SN_FORM(f_sat_shl, "saturating_shl", simd::saturating_shl(a, b), LW(saturating_shl(x, y)), false)
SN_FORM(f_sat_shr, "saturating_shr", simd::saturating_shr(a, b), LW(saturating_shr(x, y)), false)
SN_FORM(f_ovf_shl, "overflowing_shl", simd::overflowing_shl(a, b), LW(overflowing_shl(x, y)), false)
SN_FORM(f_ovf_shr, "overflowing_shr", simd::overflowing_shr(a, b), LW(overflowing_shr(x, y)), false)
SN_FORM(f_chk_shl, "checked_shl", simd::checked_shl(a, b), LW(checked_shl(x, y)), false)
SN_FORM(f_chk_shr, "checked_shr", simd::checked_shr(a, b), LW(checked_shr(x, y)), false)
SN_FORM(f_str_shl, "strict_shl", simd::strict_shl(a, b), LW(strict_shl(x, y)), ANY(c_shl))
SN_FORM(f_str_shr, "strict_shr", simd::strict_shr(a, b), LW(strict_shr(x, y)), ANY(c_shr))
SN_FORM(f_g_thr_shl, "shl<throw>", simd::shl<P::throw_exception>(a, b), LW(bsn::shl<P::throw_exception>(x, y)), ANY(c_shl))
SN_FORM(f_g_sat_shr, "shr<saturate>", simd::shr<P::saturate>(a, b), LW(bsn::shr<P::saturate>(x, y)), false)
SN_FORM(f_g_chk_shl, "shl<checked>", simd::shl<P::checked>(a, b), LW(bsn::shl<P::checked>(x, y)), false)
SN_FORM(f_g_ovf_shl, "shl<overflow_tuple>", simd::shl<P::overflow_tuple>(a, b), LW(bsn::shl<P::overflow_tuple>(x, y)), false)
#else
SN_FORM(f_neg, "-a", -a, LW(-x), ANY(t_neg))
#endif

// ---------------- driver ----------------

static long n_cases {};
static long n_bad {};
static long n_probe {};
static long n_probe_bad {};

static void show(const char* tag, const res_t& r)
{
    std::printf("    %s: state %d exc %d mask %x lanes", tag, r.state, r.exc, r.m);
    for (std::size_t j {}; j < NZ && j < 8; ++j)
    {
        std::printf(" %llx", static_cast<unsigned long long>(r.v[j]));
    }
    std::printf(" \"%s\"\n", r.msg.data());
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
            tab[static_cast<std::size_t>(k)].state = 2;
        }
        else
        {
            tab[static_cast<std::size_t>(k)] = F::v(V {ra}, V {rb});
        }
    }
    return tab;
}

// Probe: is F::v on input K a constant expression?
template <typename F, int K>
concept ce_ok = requires { typename std::integral_constant<int, ((void)F::v(V {lanes_of(K, 0)}, V {lanes_of(K, 1)}), 0)>; };

constexpr int NPROBE {8};

// The first NPROBE throwing inputs of F, spread over the input set (-1 when there are fewer)
template <typename F>
constexpr auto throwing_inputs() -> std::array<int, NPROBE>
{
    std::array<int, NPROBE> r {};
    r.fill(-1);
    int total {};
    for (int k {}; k < NV; ++k)
    {
        if (F::t(safe_lanes(lanes_of(k, 0)), safe_lanes(lanes_of(k, 1))))
        {
            ++total;
        }
    }
    if (total == 0)
    {
        return r;
    }
    const int step {total / NPROBE > 0 ? total / NPROBE : 1};
    int seen {};
    int filled {};
    for (int k {}; k < NV && filled < NPROBE; ++k)
    {
        if (F::t(safe_lanes(lanes_of(k, 0)), safe_lanes(lanes_of(k, 1))))
        {
            if (seen % step == 0)
            {
                r[static_cast<std::size_t>(filled++)] = k;
            }
            ++seen;
        }
    }
    return r;
}

template <typename F, int I>
constexpr auto probe_one() -> int
{
    constexpr auto ks {throwing_inputs<F>()};
    constexpr int k {ks[static_cast<std::size_t>(I)]};
    if constexpr (k < 0)
    {
        return -1;
    }
    else
    {
        return ce_ok<F, k> ? 1 : 0;
    }
}

template <typename F>
void run_form(const bool strict_form = false)
{
    static constexpr auto tab {ce_table<F>()};

    long bad {};
    long threw {};
    for (int k {}; k < NV; ++k)
    {
        const auto ra {sn::opaque(lanes_of(k, 0))};
        const auto rb {sn::opaque(lanes_of(k, 1))};
        const auto la {safe_lanes(ra)};
        const auto lb {safe_lanes(rb)};
        const bool will_throw {F::t(la, lb)};
        ++n_cases;

        if (strict_form && will_throw)
        {
            continue; // strict exits on error: not run
        }

        const auto rv {guarded([&] { return F::v(V {ra}, V {rb}); })};
        const auto rs {guarded([&] { return F::s(la, lb); })};
        const auto& ce {tab[static_cast<std::size_t>(k)]};

        const char* why {nullptr};
        if (!same_value(ce, rv))
        {
            why = "constant evaluation differs from runtime";
        }
        else if (!same_value(rv, rs))
        {
            why = "vector differs from scalar loop";
        }
        else if (rv.state == 2 && (rv.exc != rs.exc || std::strcmp(rv.msg.data(), rs.msg.data()) != 0))
        {
            why = "vector exception differs from scalar loop";
        }
        else if (will_throw != (rs.state == 2))
        {
            why = "harness: throw predicate disagrees with scalar loop";
        }
        if (rv.state == 2)
        {
            ++threw;
        }
        if (why != nullptr)
        {
            ++bad;
            if (bad <= 3)
            {
                std::printf("MISMATCH %s input %d: %s\n", F::name, k, why);
                show("constant", ce);
                show("runtime ", rv);
                show("scalar  ", rs);
            }
        }
    }

    // Throwing inputs must not be constant expressions
    constexpr std::array<int, NPROBE> pr {[]<std::size_t... I>(std::index_sequence<I...>)
    {
        return std::array<int, NPROBE> {probe_one<F, static_cast<int>(I)>()...};
    }(std::make_index_sequence<NPROBE> {})};
    long pbad {};
    long pn {};
    for (const auto p : pr)
    {
        if (p >= 0)
        {
            ++pn;
            if (p == 1)
            {
                ++pbad;
            }
        }
    }
    n_probe += pn;
    n_probe_bad += pbad;
    if (pbad != 0)
    {
        std::printf("PROBE %s: %ld of %ld erroring inputs are constant expressions\n", F::name, pbad, pn);
    }

    n_bad += bad;
    #ifdef SN_VERBOSE
    std::printf("%-26s threw %ld bad %ld probes %ld\n", F::name, threw, bad, pn);
    #endif
}

int main()
{
    run_form<f_add>(); run_form<f_sub>(); run_form<f_mul>(); run_form<f_div>(); run_form<f_mod>();
    run_form<f_cadd>(); run_form<f_csub>(); run_form<f_cmul>(); run_form<f_cdiv>(); run_form<f_cmod>();
    run_form<f_badd>(); run_form<f_bsub>(); run_form<f_bmul>(); run_form<f_bdiv>(); run_form<f_bmod>();
    run_form<f_preinc>(); run_form<f_predec>(); run_form<f_postinc_old>(); run_form<f_postinc_new>(); run_form<f_postdec_new>();
    run_form<f_uplus>();
    run_form<f_sat_add>(); run_form<f_sat_sub>(); run_form<f_sat_mul>(); run_form<f_sat_div>(); run_form<f_sat_mod>();
    run_form<f_ovf_add>(); run_form<f_ovf_sub>(); run_form<f_ovf_mul>(); run_form<f_ovf_div>(); run_form<f_ovf_mod>();
    run_form<f_chk_add>(); run_form<f_chk_sub>(); run_form<f_chk_mul>(); run_form<f_chk_div>(); run_form<f_chk_mod>();
    run_form<f_str_add>(true); run_form<f_str_sub>(true); run_form<f_str_mul>(true); run_form<f_str_div>(true); run_form<f_str_mod>(true);
    #if SN_BITS < 64
    run_form<f_wid_add>(); run_form<f_wid_mul>(); run_form<f_g_wid_add>(); run_form<f_g_wid_mul>();
    #endif
    run_form<f_g_thr_add>(); run_form<f_g_thr_sub>(); run_form<f_g_thr_mul>(); run_form<f_g_thr_div>(); run_form<f_g_thr_mod>();
    run_form<f_g_sat_add>(); run_form<f_g_sat_sub>(); run_form<f_g_sat_mul>(); run_form<f_g_sat_div>(); run_form<f_g_sat_mod>();
    run_form<f_g_ovf_add>(); run_form<f_g_ovf_mul>(); run_form<f_g_ovf_div>();
    run_form<f_g_chk_sub>(); run_form<f_g_chk_mul>(); run_form<f_g_chk_mod>();
    run_form<f_eq>(); run_form<f_ne>(); run_form<f_lt>(); run_form<f_le>(); run_form<f_gt>(); run_form<f_ge>();
    run_form<f_beq>(); run_form<f_blt>();
    run_form<f_min>(); run_form<f_max>(); run_form<f_clamp>(); run_form<f_select>();
    run_form<f_all>(); run_form<f_any>(); run_form<f_none>(); run_form<f_count>();
    run_form<f_reduce>(); run_form<f_reduce_mul>(); run_form<f_reduce_min>(); run_form<f_reduce_max>();
    run_form<f_load>(); run_form<f_load_it>(); run_form<f_pload>(); run_form<f_pload_it>(); run_form<f_pload_big>();
    run_form<f_pstore>(); run_form<f_pstore0>(); run_form<f_to_array>();
    #if SN_BITS > 8
    run_form<f_narrow>();
    #endif
    #if SN_BITS < 64
    run_form<f_widen>();
    #endif
    #if SN_SIGNED == 0
    run_form<f_shl>(); run_form<f_shr>(); run_form<f_cshl>(); run_form<f_cshr>(); run_form<f_bshl>(); run_form<f_bshr>();
    run_form<f_and>(); run_form<f_or>(); run_form<f_xor>(); run_form<f_not>(); run_form<f_cand>(); run_form<f_cor>(); run_form<f_cxor>();
    run_form<f_sat_shl>(); run_form<f_sat_shr>(); run_form<f_ovf_shl>(); run_form<f_ovf_shr>(); run_form<f_chk_shl>(); run_form<f_chk_shr>();
    run_form<f_str_shl>(true); run_form<f_str_shr>(true);
    run_form<f_g_thr_shl>(); run_form<f_g_sat_shr>(); run_form<f_g_chk_shl>(); run_form<f_g_ovf_shl>();
    #else
    run_form<f_neg>();
    #endif

    std::printf("bits %d signed %d policy %d lanes %d: cases %ld, mismatches %ld, error probes %ld, constant error probes %ld\n",
                SN_BITS, SN_SIGNED, SN_POL, N, n_cases, n_bad, n_probe, n_probe_bad);
    return (n_bad != 0 || n_probe_bad != 0) ? 1 : 0;
}
