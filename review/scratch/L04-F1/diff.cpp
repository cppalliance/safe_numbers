// L04-F1 differential: constant evaluation vs runtime vs the cpp_int oracle, one type family per TU.
// Build: -DSN_FAM=u64 -DSN_BITS=64 -DSN_SIGNED=0 -DSN_GROUP=<n> -DSN_INPUTS='"inc/inputs_u64.inc"'
//        [-DSN_TRY (GCC -std=c++26: catch constant-evaluated throws)] [-DSN_STRIDE=k]
// Prints one line per mismatch (capped per combo) and a summary; exit 1 on any mismatch.

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/opaque.hpp"
#include <array>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

#ifndef SN_STRIDE
#  define SN_STRIDE 1
#endif

struct raw2
{
    std::uint64_t ah;
    std::uint64_t al;
    std::uint64_t bh;
    std::uint64_t bl;
};

#include SN_INPUTS

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

#define SN_CAT2(a, b) a##b
#define SN_CAT(a, b) SN_CAT2(a, b)

// Returns the fallback unchanged
struct fb_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

// Returns a code for the error kind so the kind is visible in both contexts
struct kind_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind k, const T, const char*) const noexcept -> T
    {
        return static_cast<T>(101 + static_cast<int>(k));
    }
};

using t_thr = SN_FAM;
using t_sat = SN_CAT(sat_, SN_FAM);
using t_strict = SN_CAT(strict_, SN_FAM);
using t_fb = SN_CAT(basic_, SN_FAM)<fb_handler>;
using t_kind = SN_CAT(basic_, SN_FAM)<kind_handler>;

// form: 0 value, 1 pair, 2 engaged, 3 nullopt, 4 error, 5 skipped
struct enc
{
    std::uint8_t form {0};
    bool flag {false};
    std::uint8_t exc {0}; // 1 overflow_error, 2 underflow_error, 3 domain_error, 9 other
    std::uint64_t hi {0};
    std::uint64_t lo {0};
};

template <class B>
constexpr void put_raw(enc& e, const B b)
{
    if constexpr (std::is_integral_v<B>)
    {
        if constexpr (std::is_signed_v<B>)
        {
            const auto s {static_cast<std::int64_t>(b)};
            e.lo = static_cast<std::uint64_t>(s);
            e.hi = s < 0 ? ~std::uint64_t {0} : std::uint64_t {0};
        }
        else
        {
            e.lo = static_cast<std::uint64_t>(b);
            e.hi = 0;
        }
    }
    else
    {
        e.lo = static_cast<std::uint64_t>(b.low);
        e.hi = static_cast<std::uint64_t>(b.high);
    }
}

template <class R>
constexpr enc encode(const R& r)
{
    enc e {};
    if constexpr (std::is_integral_v<R>)
    {
        put_raw(e, r);
    }
    else if constexpr (requires {
                           r.second;
                           r.first;
                       })
    {
        e.form = 1;
        put_raw(e, static_cast<typename std::remove_cvref_t<decltype(r.first)>::basis_type>(r.first));
        e.flag = r.second;
    }
    else if constexpr (requires { r.has_value(); })
    {
        if (r.has_value())
        {
            e.form = 2;
            put_raw(e, static_cast<typename std::remove_cvref_t<decltype(*r)>::basis_type>(*r));
        }
        else
        {
            e.form = 3;
        }
    }
    else
    {
        put_raw(e, static_cast<typename R::basis_type>(r));
    }
    return e;
}

template <class T>
constexpr T make(const std::uint64_t hi, const std::uint64_t lo)
{
    using B = typename T::basis_type;
    if constexpr (std::is_integral_v<B>)
    {
        return T {static_cast<B>(lo)};
    }
    else if constexpr (std::numeric_limits<B>::is_signed)
    {
        return T {B {static_cast<std::int64_t>(hi), lo}};
    }
    else
    {
        return T {B {hi, lo}};
    }
}

// Skip rules for the constant side: 0 never, 1 skip when the oracle class is an error, 2 skip on division by zero
constexpr bool skip_ct(const int rule, const unsigned char cls)
{
    return (rule == 1 && cls != 0) || (rule == 2 && cls == 3);
}

template <class C, std::size_t N>
constexpr auto fill(const raw2 (&in)[N], const unsigned char* const cls)
{
    std::array<enc, N> out {};
    for (std::size_t i {0}; i < N; i += SN_STRIDE)
    {
        const auto a {make<typename C::type>(in[i].ah, in[i].al)};
        const auto b {make<typename C::type>(in[i].bh, in[i].bl)};
#ifdef SN_TRY
        if (C::try_ok)
        {
            try
            {
                out[i] = encode(C::apply(a, b));
            }
            catch (const std::overflow_error&)
            {
                out[i].form = 4;
                out[i].exc = 1;
            }
            catch (const std::underflow_error&)
            {
                out[i].form = 4;
                out[i].exc = 2;
            }
            catch (const std::domain_error&)
            {
                out[i].form = 4;
                out[i].exc = 3;
            }
            catch (...)
            {
                out[i].form = 4;
                out[i].exc = 9;
            }
            continue;
        }
#endif
        if (cls != nullptr && skip_ct(C::rule, cls[i]))
        {
            out[i].form = 5;
            continue;
        }
        out[i] = encode(C::apply(a, b));
    }
    return out;
}

template <class C>
enc run_rt(const typename C::type a, const typename C::type b)
{
    enc e {};
    try
    {
        e = encode(C::apply(sn::opaque(a), sn::opaque(b)));
    }
    catch (const std::overflow_error&)
    {
        e.form = 4;
        e.exc = 1;
    }
    catch (const std::underflow_error&)
    {
        e.form = 4;
        e.exc = 2;
    }
    catch (const std::domain_error&)
    {
        e.form = 4;
        e.exc = 3;
    }
    catch (...)
    {
        e.form = 4;
        e.exc = 9;
    }
    return e;
}

static big to_big(const std::uint64_t hi, const std::uint64_t lo)
{
    big u {(big {hi} << 64) | big {lo}};
    if (SN_SIGNED && (hi >> 63) != 0)
    {
        u -= big {1} << 128;
    }
    if (!SN_SIGNED && SN_BITS < 128)
    {
        u &= (big {1} << SN_BITS) - 1;
    }
    return u;
}

static void words(const big& v, std::uint64_t& hi, std::uint64_t& lo)
{
    const big u {v < 0 ? big {v + (big {1} << 128)} : v};
    lo = static_cast<std::uint64_t>(u & big {UINT64_MAX});
    hi = static_cast<std::uint64_t>((u >> 64) & big {UINT64_MAX});
}

// hmode: 0 plain, 1 fallback handler, 2 kind handler, 3 three-way compare, 4 equality
static enc expected(const so::policy pol, const so::op o, const int hmode, const big& a, const big& b, bool& usable)
{
    enc e {};
    usable = true;
    if (hmode == 3)
    {
        const int c {a < b ? -1 : (a > b ? 1 : 0)};
        put_raw(e, c);
        return e;
    }
    if (hmode == 4)
    {
        put_raw(e, a == b ? 1 : 0);
        return e;
    }
    const so::int_type t {SN_BITS, SN_SIGNED != 0};
    const auto x {so::expect(t, pol, o, a, b)};
    switch (x.form)
    {
        case so::outcome::value:
            words(x.value, e.hi, e.lo);
            break;
        case so::outcome::value_flag:
            e.form = 1;
            e.flag = x.flag;
            words(x.value, e.hi, e.lo);
            break;
        case so::outcome::engaged:
            e.form = 2;
            words(x.value, e.hi, e.lo);
            break;
        case so::outcome::nullopt:
            e.form = 3;
            break;
        case so::outcome::throws:
            e.form = 4;
            e.exc = x.exception == so::exc::overflow_error
                        ? 1
                        : (x.exception == so::exc::underflow_error ? 2 : (x.exception == so::exc::domain_error ? 3 : 9));
            break;
        case so::outcome::exits:
            e.form = 4;
            e.exc = 0; // any error at compile time; not run at runtime
            break;
        case so::outcome::handler:
            if (hmode == 2)
            {
                const int k {x.error == so::kind::overflow ? 0 : (x.error == so::kind::underflow ? 1 : 2)};
                words(big {101 + k}, e.hi, e.lo);
            }
            else
            {
                words(x.value, e.hi, e.lo);
            }
            break;
        default:
            usable = false;
            break;
    }
    return e;
}

static bool same(const enc& x, const enc& y, const bool cmp_exc)
{
    if (x.form != y.form)
    {
        return false;
    }
    if (x.form == 4)
    {
        return !cmp_exc || x.exc == 0 || y.exc == 0 || x.exc == y.exc;
    }
    if (x.form == 3)
    {
        return true;
    }
    return x.hi == y.hi && x.lo == y.lo && (x.form != 1 || x.flag == y.flag);
}

static void show(char* buf, const std::size_t n, const enc& e)
{
    static const char* const names[] {"value", "pair", "engaged", "nullopt", "error", "skipped"};
    std::snprintf(buf, n, "%s 0x%016llx:%016llx flag=%d exc=%d", names[e.form], static_cast<unsigned long long>(e.hi),
                  static_cast<unsigned long long>(e.lo), e.flag ? 1 : 0, static_cast<int>(e.exc));
}

static long g_bad {0};
static long g_cases {0};

template <class C, std::size_t N>
void compare(const raw2 (&in)[N], const std::array<enc, N>& ct)
{
    long bad {0};
    long n {0};
    long ct_skipped {0};
    for (std::size_t i {0}; i < N; i += SN_STRIDE)
    {
        const big a {to_big(in[i].ah, in[i].al)};
        const big b {to_big(in[i].bh, in[i].bl)};
        bool usable {};
        const enc ex {expected(C::pol, C::oper, C::hmode, a, b, usable)};
        if (!usable)
        {
            continue;
        }
        ++n;
        const bool exits {C::pol == so::policy::strict && ex.form == 4};
        enc rt {};
        bool have_rt {false};
        if (!exits)
        {
            rt = run_rt<C>(make<typename C::type>(in[i].ah, in[i].al), make<typename C::type>(in[i].bh, in[i].bl));
            have_rt = true;
        }
        bool ok {true};
        const char* why {""};
        if (ct[i].form == 5)
        {
            ++ct_skipped;
            if (ex.form != 4)
            {
                ok = false;
                why = "harness: constant side skipped a non-error input";
            }
        }
        else if (!same(ct[i], ex, true))
        {
            ok = false;
            why = "constant evaluation differs from the oracle";
        }
        if (have_rt && !same(rt, ex, true))
        {
            ok = false;
            why = why[0] != '\0' ? "both contexts differ from the oracle" : "runtime differs from the oracle";
        }
        if (!ok)
        {
            ++bad;
            if (bad <= 8)
            {
                char e1[96];
                char e2[96];
                char e3[96];
                show(e1, sizeof(e1), ex);
                show(e2, sizeof(e2), ct[i]);
                show(e3, sizeof(e3), rt);
                std::printf("MISMATCH %s [%zu] a=0x%016llx:%016llx b=0x%016llx:%016llx: %s\n    expected %s\n    constant %s\n    runtime  %s%s\n",
                            C::name, i, static_cast<unsigned long long>(in[i].ah), static_cast<unsigned long long>(in[i].al),
                            static_cast<unsigned long long>(in[i].bh), static_cast<unsigned long long>(in[i].bl), why, e1, e2,
                            e3, have_rt ? "" : " (not run)");
            }
        }
    }
    std::printf("%-28s cases=%ld ct_skipped=%ld mismatches=%ld\n", C::name, n, ct_skipped, bad);
    g_bad += bad;
    g_cases += n;
}

#define SN_COMBO(NAME, TYPE, POL, OPER, HMODE, RULE, TRYOK, EXPR)                                                      \
    struct NAME                                                                                                        \
    {                                                                                                                  \
        using type = TYPE;                                                                                             \
        static constexpr const char* name {#NAME};                                                                     \
        static constexpr so::policy pol {so::policy::POL};                                                             \
        static constexpr so::op oper {so::op::OPER};                                                                   \
        static constexpr int hmode {HMODE};                                                                            \
        static constexpr int rule {RULE};                                                                              \
        static constexpr bool try_ok {TRYOK};                                                                          \
        static constexpr auto apply([[maybe_unused]] TYPE a, [[maybe_unused]] TYPE b)                                  \
        {                                                                                                              \
            return EXPR;                                                                                               \
        }                                                                                                              \
    };

#define SN_RUN(NAME, IN, CLS)                                                                                          \
    {                                                                                                                  \
        static constexpr auto tab {fill<NAME>(IN, CLS)};                                                               \
        compare<NAME>(IN, tab);                                                                                        \
    }

// Statement-expression free helpers for unary and compound forms
template <class T>
constexpr T pre_inc(T a)
{
    ++a;
    return a;
}
template <class T>
constexpr T pre_dec(T a)
{
    --a;
    return a;
}
template <class T>
constexpr T post_inc(T a)
{
    a++;
    return a;
}
template <class T>
constexpr T post_dec(T a)
{
    a--;
    return a;
}
template <class T>
constexpr int cmp3(const T a, const T b)
{
    const auto c {a <=> b};
    return c < 0 ? -1 : (c > 0 ? 1 : 0);
}
template <class T>
constexpr int cmp_rel(const T a, const T b)
{
    // Packs the six relational operators so each one is checked against the three-way result
    const int lt {a < b ? 1 : 0};
    const int gt {a > b ? 1 : 0};
    const int le {a <= b ? 1 : 0};
    const int ge {a >= b ? 1 : 0};
    const int eq {a == b ? 1 : 0};
    const int ne {a != b ? 1 : 0};
    const bool consistent {le == (lt | eq) && ge == (gt | eq) && ne == 1 - eq && (lt + gt + eq) == 1};
    return consistent ? (lt ? -1 : (gt ? 1 : 0)) : 77;
}

// ---- throwing type ----
SN_COMBO(thr_add, t_thr, throw_exception, add, 0, 1, true, a + b)
SN_COMBO(thr_sub, t_thr, throw_exception, sub, 0, 1, true, a - b)
SN_COMBO(thr_mul, t_thr, throw_exception, mul, 0, 1, true, a * b)
SN_COMBO(thr_div, t_thr, throw_exception, div, 0, 1, true, a / b)
SN_COMBO(thr_mod, t_thr, throw_exception, mod, 0, 1, true, a % b)
SN_COMBO(thr_inc, t_thr, throw_exception, inc, 0, 1, false, pre_inc(a))
SN_COMBO(thr_dec, t_thr, throw_exception, dec, 0, 1, false, pre_dec(a))
SN_COMBO(thr_pinc, t_thr, throw_exception, inc, 0, 1, false, post_inc(a))
SN_COMBO(thr_pdec, t_thr, throw_exception, dec, 0, 1, false, post_dec(a))
SN_COMBO(thr_cmp3, t_thr, throw_exception, add, 3, 0, false, cmp3(a, b))
SN_COMBO(thr_rel, t_thr, throw_exception, add, 3, 0, false, cmp_rel(a, b))
SN_COMBO(gen_add, t_thr, throw_exception, add, 0, 1, true, add<overflow_policy::throw_exception>(a, b))
SN_COMBO(gen_sub, t_thr, throw_exception, sub, 0, 1, true, sub<overflow_policy::throw_exception>(a, b))
SN_COMBO(gen_mul, t_thr, throw_exception, mul, 0, 1, true, mul<overflow_policy::throw_exception>(a, b))
SN_COMBO(gen_div, t_thr, throw_exception, div, 0, 1, false, div<overflow_policy::throw_exception>(a, b))
SN_COMBO(gen_mod, t_thr, throw_exception, mod, 0, 1, false, mod<overflow_policy::throw_exception>(a, b))
// ---- saturating type ----
SN_COMBO(sat_add, t_sat, saturate, add, 0, 0, false, a + b)
SN_COMBO(sat_sub, t_sat, saturate, sub, 0, 0, false, a - b)
SN_COMBO(sat_mul, t_sat, saturate, mul, 0, 0, false, a * b)
SN_COMBO(sat_div, t_sat, saturate, div, 0, 2, true, a / b)
SN_COMBO(sat_mod, t_sat, saturate, mod, 0, 2, true, a % b)
SN_COMBO(sat_inc, t_sat, saturate, inc, 0, 0, false, pre_inc(a))
SN_COMBO(sat_dec, t_sat, saturate, dec, 0, 0, false, pre_dec(a))
// ---- strict type ----
SN_COMBO(sty_add, t_strict, strict, add, 0, 1, false, a + b)
SN_COMBO(sty_sub, t_strict, strict, sub, 0, 1, false, a - b)
SN_COMBO(sty_mul, t_strict, strict, mul, 0, 1, false, a * b)
SN_COMBO(sty_div, t_strict, strict, div, 0, 1, false, a / b)
SN_COMBO(sty_mod, t_strict, strict, mod, 0, 1, false, a % b)
SN_COMBO(sty_inc, t_strict, strict, inc, 0, 1, false, pre_inc(a))
SN_COMBO(sty_dec, t_strict, strict, dec, 0, 1, false, pre_dec(a))
// ---- handler types ----
SN_COMBO(fb_add, t_fb, handler, add, 1, 0, false, a + b)
SN_COMBO(fb_sub, t_fb, handler, sub, 1, 0, false, a - b)
SN_COMBO(fb_mul, t_fb, handler, mul, 1, 0, false, a * b)
SN_COMBO(fb_div, t_fb, handler, div, 1, 0, false, a / b)
SN_COMBO(fb_mod, t_fb, handler, mod, 1, 0, false, a % b)
SN_COMBO(fb_inc, t_fb, handler, inc, 1, 0, false, pre_inc(a))
SN_COMBO(fb_dec, t_fb, handler, dec, 1, 0, false, pre_dec(a))
SN_COMBO(kind_add, t_kind, handler, add, 2, 0, false, a + b)
SN_COMBO(kind_sub, t_kind, handler, sub, 2, 0, false, a - b)
SN_COMBO(kind_mul, t_kind, handler, mul, 2, 0, false, a * b)
SN_COMBO(kind_div, t_kind, handler, div, 2, 0, false, a / b)
SN_COMBO(kind_mod, t_kind, handler, mod, 2, 0, false, a % b)
SN_COMBO(kind_inc, t_kind, handler, inc, 2, 0, false, pre_inc(a))
SN_COMBO(kind_dec, t_kind, handler, dec, 2, 0, false, pre_dec(a))
// ---- named free functions on the default type ----
SN_COMBO(fsat_add, t_thr, saturate, add, 0, 0, false, saturating_add(a, b))
SN_COMBO(fsat_sub, t_thr, saturate, sub, 0, 0, false, saturating_sub(a, b))
SN_COMBO(fsat_mul, t_thr, saturate, mul, 0, 0, false, saturating_mul(a, b))
SN_COMBO(fsat_div, t_thr, saturate, div, 0, 2, false, saturating_div(a, b))
SN_COMBO(fsat_mod, t_thr, saturate, mod, 0, 2, false, saturating_mod(a, b))
SN_COMBO(fovf_add, t_thr, overflow_tuple, add, 0, 0, false, overflowing_add(a, b))
SN_COMBO(fovf_sub, t_thr, overflow_tuple, sub, 0, 0, false, overflowing_sub(a, b))
SN_COMBO(fovf_mul, t_thr, overflow_tuple, mul, 0, 0, false, overflowing_mul(a, b))
SN_COMBO(fovf_div, t_thr, overflow_tuple, div, 0, 2, false, overflowing_div(a, b))
SN_COMBO(fovf_mod, t_thr, overflow_tuple, mod, 0, 2, false, overflowing_mod(a, b))
SN_COMBO(fchk_add, t_thr, checked, add, 0, 0, false, checked_add(a, b))
SN_COMBO(fchk_sub, t_thr, checked, sub, 0, 0, false, checked_sub(a, b))
SN_COMBO(fchk_mul, t_thr, checked, mul, 0, 0, false, checked_mul(a, b))
SN_COMBO(fchk_div, t_thr, checked, div, 0, 0, false, checked_div(a, b))
SN_COMBO(fchk_mod, t_thr, checked, mod, 0, 0, false, checked_mod(a, b))
SN_COMBO(fstr_add, t_thr, strict, add, 0, 1, false, strict_add(a, b))
SN_COMBO(fstr_sub, t_thr, strict, sub, 0, 1, false, strict_sub(a, b))
SN_COMBO(fstr_mul, t_thr, strict, mul, 0, 1, false, strict_mul(a, b))
SN_COMBO(fstr_div, t_thr, strict, div, 0, 1, false, strict_div(a, b))
SN_COMBO(fstr_mod, t_thr, strict, mod, 0, 1, false, strict_mod(a, b))
#if SN_BITS < 128
SN_COMBO(fwid_add, t_thr, widen, add, 0, 0, false, widening_add(a, b))
SN_COMBO(fwid_mul, t_thr, widen, mul, 0, 0, false, widening_mul(a, b))
#endif
#if SN_SIGNED
SN_COMBO(thr_neg, t_thr, throw_exception, neg, 0, 1, false, -a)
SN_COMBO(sat_neg, t_sat, saturate, neg, 0, 0, false, -a)
SN_COMBO(sty_neg, t_strict, strict, neg, 0, 1, false, -a)
SN_COMBO(fb_neg, t_fb, handler, neg, 1, 0, false, -a)
SN_COMBO(kind_neg, t_kind, handler, neg, 2, 0, false, -a)
#else
SN_COMBO(thr_shl, t_thr, throw_exception, shl, 0, 1, false, a << b)
SN_COMBO(thr_shr, t_thr, throw_exception, shr, 0, 1, false, a >> b)
SN_COMBO(sat_shl, t_sat, saturate, shl, 0, 0, false, a << b)
SN_COMBO(sat_shr, t_sat, saturate, shr, 0, 0, false, a >> b)
SN_COMBO(sty_shl, t_strict, strict, shl, 0, 1, false, a << b)
SN_COMBO(sty_shr, t_strict, strict, shr, 0, 1, false, a >> b)
SN_COMBO(fb_shl, t_fb, handler, shl, 1, 0, false, a << b)
SN_COMBO(fb_shr, t_fb, handler, shr, 1, 0, false, a >> b)
SN_COMBO(kind_shl, t_kind, handler, shl, 2, 0, false, a << b)
SN_COMBO(kind_shr, t_kind, handler, shr, 2, 0, false, a >> b)
SN_COMBO(fsat_shl, t_thr, saturate, shl, 0, 0, false, saturating_shl(a, b))
SN_COMBO(fsat_shr, t_thr, saturate, shr, 0, 0, false, saturating_shr(a, b))
SN_COMBO(fovf_shl, t_thr, overflow_tuple, shl, 0, 0, false, overflowing_shl(a, b))
SN_COMBO(fovf_shr, t_thr, overflow_tuple, shr, 0, 0, false, overflowing_shr(a, b))
SN_COMBO(fchk_shl, t_thr, checked, shl, 0, 0, false, checked_shl(a, b))
SN_COMBO(fchk_shr, t_thr, checked, shr, 0, 0, false, checked_shr(a, b))
SN_COMBO(fstr_shl, t_thr, strict, shl, 0, 1, false, strict_shl(a, b))
SN_COMBO(fstr_shr, t_thr, strict, shr, 0, 1, false, strict_shr(a, b))
#endif

// ---- compound assignment (group 16) ----
#define SN_COMPOUND(NAME, TYPE, POL, OPER, HMODE, RULE, OPSYM)                                                         \
    template <class T>                                                                                                 \
    constexpr T NAME##_fn(T a, const T b)                                                                              \
    {                                                                                                                  \
        a OPSYM b;                                                                                                     \
        return a;                                                                                                      \
    }                                                                                                                  \
    SN_COMBO(NAME, TYPE, POL, OPER, HMODE, RULE, false, NAME##_fn(a, b))

SN_COMPOUND(cthr_add, t_thr, throw_exception, add, 0, 1, +=)
SN_COMPOUND(cthr_sub, t_thr, throw_exception, sub, 0, 1, -=)
SN_COMPOUND(cthr_mul, t_thr, throw_exception, mul, 0, 1, *=)
SN_COMPOUND(cthr_div, t_thr, throw_exception, div, 0, 1, /=)
SN_COMPOUND(cthr_mod, t_thr, throw_exception, mod, 0, 1, %=)
SN_COMPOUND(csat_add, t_sat, saturate, add, 0, 0, +=)
SN_COMPOUND(csat_sub, t_sat, saturate, sub, 0, 0, -=)
SN_COMPOUND(csat_mul, t_sat, saturate, mul, 0, 0, *=)
SN_COMPOUND(csat_div, t_sat, saturate, div, 0, 2, /=)
SN_COMPOUND(csat_mod, t_sat, saturate, mod, 0, 2, %=)
SN_COMPOUND(cfb_add, t_fb, handler, add, 1, 0, +=)
SN_COMPOUND(cfb_sub, t_fb, handler, sub, 1, 0, -=)
SN_COMPOUND(cfb_mul, t_fb, handler, mul, 1, 0, *=)
SN_COMPOUND(cfb_div, t_fb, handler, div, 1, 0, /=)
SN_COMPOUND(cfb_mod, t_fb, handler, mod, 1, 0, %=)
#if !SN_SIGNED
SN_COMPOUND(cthr_shl, t_thr, throw_exception, shl, 0, 1, <<=)
SN_COMPOUND(cthr_shr, t_thr, throw_exception, shr, 0, 1, >>=)
SN_COMPOUND(csat_shl, t_sat, saturate, shl, 0, 0, <<=)
SN_COMPOUND(csat_shr, t_sat, saturate, shr, 0, 0, >>=)
SN_COMPOUND(cfb_shl, t_fb, handler, shl, 1, 0, <<=)
SN_COMPOUND(cfb_shr, t_fb, handler, shr, 1, 0, >>=)
#endif

// ---- generic policy functions (group 17) ----
SN_COMBO(gsat_add, t_thr, saturate, add, 0, 0, false, add<overflow_policy::saturate>(a, b))
SN_COMBO(gsat_sub, t_thr, saturate, sub, 0, 0, false, sub<overflow_policy::saturate>(a, b))
SN_COMBO(gsat_mul, t_thr, saturate, mul, 0, 0, false, mul<overflow_policy::saturate>(a, b))
SN_COMBO(gsat_div, t_thr, saturate, div, 0, 2, false, div<overflow_policy::saturate>(a, b))
SN_COMBO(gsat_mod, t_thr, saturate, mod, 0, 2, false, mod<overflow_policy::saturate>(a, b))
SN_COMBO(govf_add, t_thr, overflow_tuple, add, 0, 0, false, add<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(govf_sub, t_thr, overflow_tuple, sub, 0, 0, false, sub<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(govf_mul, t_thr, overflow_tuple, mul, 0, 0, false, mul<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(govf_div, t_thr, overflow_tuple, div, 0, 2, false, div<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(govf_mod, t_thr, overflow_tuple, mod, 0, 2, false, mod<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(gchk_add, t_thr, checked, add, 0, 0, false, add<overflow_policy::checked>(a, b))
SN_COMBO(gchk_sub, t_thr, checked, sub, 0, 0, false, sub<overflow_policy::checked>(a, b))
SN_COMBO(gchk_mul, t_thr, checked, mul, 0, 0, false, mul<overflow_policy::checked>(a, b))
SN_COMBO(gchk_div, t_thr, checked, div, 0, 0, false, div<overflow_policy::checked>(a, b))
SN_COMBO(gchk_mod, t_thr, checked, mod, 0, 0, false, mod<overflow_policy::checked>(a, b))
SN_COMBO(gstr_add, t_thr, strict, add, 0, 1, false, add<overflow_policy::strict>(a, b))
SN_COMBO(gstr_mul, t_thr, strict, mul, 0, 1, false, mul<overflow_policy::strict>(a, b))
SN_COMBO(gstr_div, t_thr, strict, div, 0, 1, false, div<overflow_policy::strict>(a, b))
#if SN_BITS < 128
SN_COMBO(gwid_add, t_thr, widen, add, 0, 0, false, add<overflow_policy::widen>(a, b))
SN_COMBO(gwid_mul, t_thr, widen, mul, 0, 0, false, mul<overflow_policy::widen>(a, b))
#endif
#if !SN_SIGNED
SN_COMBO(gthr_shl, t_thr, throw_exception, shl, 0, 1, false, shl<overflow_policy::throw_exception>(a, b))
SN_COMBO(gthr_shr, t_thr, throw_exception, shr, 0, 1, false, shr<overflow_policy::throw_exception>(a, b))
SN_COMBO(gsat_shl, t_thr, saturate, shl, 0, 0, false, shl<overflow_policy::saturate>(a, b))
SN_COMBO(gsat_shr, t_thr, saturate, shr, 0, 0, false, shr<overflow_policy::saturate>(a, b))
SN_COMBO(govf_shl, t_thr, overflow_tuple, shl, 0, 0, false, shl<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(govf_shr, t_thr, overflow_tuple, shr, 0, 0, false, shr<overflow_policy::overflow_tuple>(a, b))
SN_COMBO(gchk_shl, t_thr, checked, shl, 0, 0, false, shl<overflow_policy::checked>(a, b))
SN_COMBO(gchk_shr, t_thr, checked, shr, 0, 0, false, shr<overflow_policy::checked>(a, b))
#endif

// ---- call-site policy on operands of another policy form (group 18; C.POLICY.EQUIV.2 and .3) ----
SN_COMBO(xthr_on_sat_add, t_sat, throw_exception, add, 0, 1, false, add<overflow_policy::throw_exception>(a, b))
SN_COMBO(xthr_on_sat_mul, t_sat, throw_exception, mul, 0, 1, false, mul<overflow_policy::throw_exception>(a, b))
SN_COMBO(xthr_on_fb_sub, t_fb, throw_exception, sub, 0, 1, false, sub<overflow_policy::throw_exception>(a, b))
SN_COMBO(xsat_on_fb_add, t_fb, saturate, add, 0, 0, false, saturating_add(a, b))
SN_COMBO(xsat_on_fb_mul, t_fb, saturate, mul, 0, 0, false, saturating_mul(a, b))
SN_COMBO(xsat_on_strict_sub, t_strict, saturate, sub, 0, 0, false, saturating_sub(a, b))
SN_COMBO(xovf_on_sat_add, t_sat, overflow_tuple, add, 0, 0, false, overflowing_add(a, b))
SN_COMBO(xovf_on_sat_mul, t_sat, overflow_tuple, mul, 0, 0, false, overflowing_mul(a, b))
SN_COMBO(xovf_on_fb_sub, t_fb, overflow_tuple, sub, 0, 0, false, overflowing_sub(a, b))
SN_COMBO(xchk_on_sat_mul, t_sat, checked, mul, 0, 0, false, checked_mul(a, b))
SN_COMBO(xchk_on_fb_div, t_fb, checked, div, 0, 0, false, checked_div(a, b))
SN_COMBO(xchk_on_strict_mod, t_strict, checked, mod, 0, 0, false, checked_mod(a, b))
SN_COMBO(xstr_on_sat_add, t_sat, strict, add, 0, 1, false, strict_add(a, b))
SN_COMBO(xsat_on_fb_div, t_fb, saturate, div, 0, 2, false, saturating_div(a, b))

// ---- error inputs must not be constant expressions (per-input probe on a spread sample) ----
#include "oracle/constexpr_probe.hpp"

#ifndef SN_PROBE_K
#  define SN_PROBE_K 160
#endif

// Indices of up to K inputs the constant side skips for this rule, spread evenly over them
template <std::size_t N>
constexpr std::array<std::size_t, SN_PROBE_K + 1> pick_errors(const unsigned char (&cls)[N], const int rule)
{
    std::array<std::size_t, SN_PROBE_K + 1> out {};
    std::size_t total {0};
    for (std::size_t i {0}; i < N; ++i)
    {
        total += skip_ct(rule, cls[i]) ? 1 : 0;
    }
    const std::size_t want {total < SN_PROBE_K ? total : static_cast<std::size_t>(SN_PROBE_K)};
    out[SN_PROBE_K] = want;
    std::size_t seen {0};
    std::size_t got {0};
    for (std::size_t i {0}; i < N && got < want; ++i)
    {
        if (skip_ct(rule, cls[i]))
        {
            // take the error inputs numbered floor(got * total / want)
            if (seen == got * total / want)
            {
                out[got++] = i;
            }
            ++seen;
        }
    }
    return out;
}

template <class C, const auto& In, const auto& Cls>
inline constexpr auto picks {pick_errors(Cls, C::rule)};

template <class C, const auto& In, const auto& Cls, std::size_t J>
constexpr bool error_is_constant()
{
    if constexpr (J >= picks<C, In, Cls>[SN_PROBE_K])
    {
        return false;
    }
    else
    {
        return sn::constant_evaluable<[] {
            constexpr auto i {picks<C, In, Cls>[J]};
            return encode(C::apply(make<typename C::type>(In[i].ah, In[i].al), make<typename C::type>(In[i].bh, In[i].bl)));
        }>;
    }
}

template <class C, const auto& In, const auto& Cls, std::size_t... J>
void probe_impl(std::index_sequence<J...>)
{
    static constexpr std::array<bool, sizeof...(J)> is_const {error_is_constant<C, In, Cls, J>()...};
    const auto want {picks<C, In, Cls>[SN_PROBE_K]};
    long bad {0};
    for (std::size_t j {0}; j < want; ++j)
    {
        if (is_const[j])
        {
            ++bad;
            const auto i {picks<C, In, Cls>[j]};
            if (bad <= 8)
            {
                std::printf("MISMATCH %s [%zu] a=0x%016llx:%016llx b=0x%016llx:%016llx: an error input is a constant expression\n",
                            C::name, i, static_cast<unsigned long long>(In[i].ah), static_cast<unsigned long long>(In[i].al),
                            static_cast<unsigned long long>(In[i].bh), static_cast<unsigned long long>(In[i].bl));
            }
        }
    }
    std::printf("%-28s error_probes=%zu constant=%ld\n", C::name, static_cast<std::size_t>(want), bad);
    g_bad += bad;
    g_cases += static_cast<long>(want);
}

#define SN_PROBE(NAME, IN, CLS) probe_impl<NAME, IN, CLS>(std::make_index_sequence<SN_PROBE_K> {});

// Planted fault for the probe: a form that never errors, checked against the throwing rule
SN_COMBO(plant_probe, t_thr, throw_exception, add, 0, 1, false, checked_add(a, b))

// Planted faults: prove the comparison reports a constant-side and a runtime-side divergence
SN_COMBO(plant_ct, t_thr, checked, add, 0, 0, false, std::is_constant_evaluated() ? checked_sub(a, b) : checked_add(a, b))
SN_COMBO(plant_rt, t_thr, checked, add, 0, 0, false, std::is_constant_evaluated() ? checked_add(a, b) : checked_sub(a, b))

int main()
{
#if SN_GROUP == 99
    SN_RUN(plant_ct, in_bin, cls_add)
    SN_RUN(plant_rt, in_bin, cls_add)
    SN_PROBE(plant_probe, in_bin, cls_add)
#elif SN_GROUP == 16
    SN_RUN(cthr_add, in_bin, cls_add)
    SN_RUN(cthr_sub, in_bin, cls_sub)
    SN_RUN(cthr_mul, in_bin, cls_mul)
    SN_RUN(cthr_div, in_bin, cls_div)
    SN_RUN(cthr_mod, in_bin, cls_mod)
    SN_RUN(csat_add, in_bin, cls_add)
    SN_RUN(csat_sub, in_bin, cls_sub)
    SN_RUN(csat_mul, in_bin, cls_mul)
    SN_RUN(csat_div, in_bin, cls_div)
    SN_RUN(csat_mod, in_bin, cls_mod)
    SN_RUN(cfb_add, in_bin, cls_add)
    SN_RUN(cfb_sub, in_bin, cls_sub)
    SN_RUN(cfb_mul, in_bin, cls_mul)
#ifndef SN_NO_HANDLER_DIV
    SN_RUN(cfb_div, in_bin, cls_div)
#endif
#ifndef SN_NO_HANDLER_DIV
    SN_RUN(cfb_mod, in_bin, cls_mod)
#endif
#  if !SN_SIGNED
    SN_RUN(cthr_shl, in_sh, cls_shl)
    SN_RUN(cthr_shr, in_sh, cls_shr)
    SN_RUN(csat_shl, in_sh, cls_shl)
    SN_RUN(csat_shr, in_sh, cls_shr)
    SN_RUN(cfb_shl, in_sh, cls_shl)
    SN_RUN(cfb_shr, in_sh, cls_shr)
#  endif
#elif SN_GROUP == 17
    SN_RUN(gsat_add, in_bin, cls_add)
    SN_RUN(gsat_sub, in_bin, cls_sub)
    SN_RUN(gsat_mul, in_bin, cls_mul)
    SN_RUN(gsat_div, in_bin, cls_div)
    SN_RUN(gsat_mod, in_bin, cls_mod)
    SN_RUN(govf_add, in_bin, cls_add)
    SN_RUN(govf_sub, in_bin, cls_sub)
    SN_RUN(govf_mul, in_bin, cls_mul)
    SN_RUN(govf_div, in_bin, cls_div)
    SN_RUN(govf_mod, in_bin, cls_mod)
    SN_RUN(gchk_add, in_bin, cls_add)
    SN_RUN(gchk_sub, in_bin, cls_sub)
    SN_RUN(gchk_mul, in_bin, cls_mul)
    SN_RUN(gchk_div, in_bin, cls_div)
    SN_RUN(gchk_mod, in_bin, cls_mod)
    SN_RUN(gstr_add, in_bin, cls_add)
    SN_RUN(gstr_mul, in_bin, cls_mul)
    SN_RUN(gstr_div, in_bin, cls_div)
#  if SN_BITS < 128
    SN_RUN(gwid_add, in_bin, nullptr)
    SN_RUN(gwid_mul, in_bin, nullptr)
#  endif
#  if !SN_SIGNED
    SN_RUN(gthr_shl, in_sh, cls_shl)
    SN_RUN(gthr_shr, in_sh, cls_shr)
    SN_RUN(gsat_shl, in_sh, cls_shl)
    SN_RUN(gsat_shr, in_sh, cls_shr)
    SN_RUN(govf_shl, in_sh, cls_shl)
    SN_RUN(govf_shr, in_sh, cls_shr)
    SN_RUN(gchk_shl, in_sh, cls_shl)
    SN_RUN(gchk_shr, in_sh, cls_shr)
#  endif
#elif SN_GROUP == 18
    SN_RUN(xthr_on_sat_add, in_bin, cls_add)
    SN_RUN(xthr_on_sat_mul, in_bin, cls_mul)
    SN_RUN(xthr_on_fb_sub, in_bin, cls_sub)
    SN_RUN(xsat_on_fb_add, in_bin, cls_add)
    SN_RUN(xsat_on_fb_mul, in_bin, cls_mul)
    SN_RUN(xsat_on_strict_sub, in_bin, cls_sub)
    SN_RUN(xovf_on_sat_add, in_bin, cls_add)
    SN_RUN(xovf_on_sat_mul, in_bin, cls_mul)
    SN_RUN(xovf_on_fb_sub, in_bin, cls_sub)
    SN_RUN(xchk_on_sat_mul, in_bin, cls_mul)
    SN_RUN(xchk_on_fb_div, in_bin, cls_div)
    SN_RUN(xchk_on_strict_mod, in_bin, cls_mod)
    SN_RUN(xstr_on_sat_add, in_bin, cls_add)
    SN_RUN(xsat_on_fb_div, in_bin, cls_div)
    SN_PROBE(xthr_on_sat_add, in_bin, cls_add)
    SN_PROBE(xthr_on_sat_mul, in_bin, cls_mul)
    SN_PROBE(xthr_on_fb_sub, in_bin, cls_sub)
    SN_PROBE(xstr_on_sat_add, in_bin, cls_add)
#elif SN_GROUP == 13
    SN_PROBE(thr_inc, in_un, cls_inc)
    SN_PROBE(thr_dec, in_un, cls_dec)
    SN_PROBE(thr_pinc, in_un, cls_inc)
    SN_PROBE(thr_pdec, in_un, cls_dec)
    SN_PROBE(gen_div, in_bin, cls_div)
    SN_PROBE(gen_mod, in_bin, cls_mod)
    SN_PROBE(sty_inc, in_un, cls_inc)
    SN_PROBE(sty_dec, in_un, cls_dec)
#  if SN_SIGNED
    SN_PROBE(thr_neg, in_un, cls_neg)
    SN_PROBE(sty_neg, in_un, cls_neg)
#  else
    SN_PROBE(thr_shl, in_sh, cls_shl)
    SN_PROBE(thr_shr, in_sh, cls_shr)
    SN_PROBE(sty_shl, in_sh, cls_shl)
    SN_PROBE(sty_shr, in_sh, cls_shr)
    SN_PROBE(fstr_shl, in_sh, cls_shl)
    SN_PROBE(fstr_shr, in_sh, cls_shr)
#  endif
#elif SN_GROUP == 14
    SN_PROBE(sty_add, in_bin, cls_add)
    SN_PROBE(sty_sub, in_bin, cls_sub)
    SN_PROBE(sty_mul, in_bin, cls_mul)
    SN_PROBE(sty_div, in_bin, cls_div)
    SN_PROBE(sty_mod, in_bin, cls_mod)
    SN_PROBE(fstr_add, in_bin, cls_add)
    SN_PROBE(fstr_sub, in_bin, cls_sub)
    SN_PROBE(fstr_mul, in_bin, cls_mul)
    SN_PROBE(fstr_div, in_bin, cls_div)
    SN_PROBE(fstr_mod, in_bin, cls_mod)
#elif SN_GROUP == 15
    SN_PROBE(sat_div, in_bin, cls_div)
    SN_PROBE(sat_mod, in_bin, cls_mod)
    SN_PROBE(fsat_div, in_bin, cls_div)
    SN_PROBE(fsat_mod, in_bin, cls_mod)
    SN_PROBE(fovf_div, in_bin, cls_div)
    SN_PROBE(fovf_mod, in_bin, cls_mod)
    SN_PROBE(thr_add, in_bin, cls_add)
    SN_PROBE(thr_sub, in_bin, cls_sub)
    SN_PROBE(thr_mul, in_bin, cls_mul)
    SN_PROBE(thr_div, in_bin, cls_div)
    SN_PROBE(thr_mod, in_bin, cls_mod)
    SN_PROBE(gen_add, in_bin, cls_add)
    SN_PROBE(gen_sub, in_bin, cls_sub)
    SN_PROBE(gen_mul, in_bin, cls_mul)
#elif SN_GROUP == 1
    SN_RUN(thr_add, in_bin, cls_add)
    SN_RUN(thr_sub, in_bin, cls_sub)
    SN_RUN(thr_mul, in_bin, cls_mul)
    SN_RUN(thr_div, in_bin, cls_div)
    SN_RUN(thr_mod, in_bin, cls_mod)
    SN_RUN(thr_inc, in_un, cls_inc)
    SN_RUN(thr_dec, in_un, cls_dec)
    SN_RUN(thr_pinc, in_un, cls_inc)
    SN_RUN(thr_pdec, in_un, cls_dec)
    SN_RUN(thr_cmp3, in_bin, nullptr)
    SN_RUN(thr_rel, in_bin, nullptr)
#elif SN_GROUP == 2
    SN_RUN(gen_add, in_bin, cls_add)
    SN_RUN(gen_sub, in_bin, cls_sub)
    SN_RUN(gen_mul, in_bin, cls_mul)
    SN_RUN(gen_div, in_bin, cls_div)
    SN_RUN(gen_mod, in_bin, cls_mod)
    SN_RUN(sat_inc, in_un, cls_inc)
    SN_RUN(sat_dec, in_un, cls_dec)
    SN_RUN(sty_inc, in_un, cls_inc)
    SN_RUN(sty_dec, in_un, cls_dec)
    SN_RUN(fb_inc, in_un, cls_inc)
    SN_RUN(fb_dec, in_un, cls_dec)
    SN_RUN(kind_inc, in_un, cls_inc)
    SN_RUN(kind_dec, in_un, cls_dec)
#elif SN_GROUP == 3
    SN_RUN(sat_add, in_bin, cls_add)
    SN_RUN(sat_sub, in_bin, cls_sub)
    SN_RUN(sat_mul, in_bin, cls_mul)
    SN_RUN(sat_div, in_bin, cls_div)
    SN_RUN(sat_mod, in_bin, cls_mod)
#elif SN_GROUP == 4
    SN_RUN(sty_add, in_bin, cls_add)
    SN_RUN(sty_sub, in_bin, cls_sub)
    SN_RUN(sty_mul, in_bin, cls_mul)
    SN_RUN(sty_div, in_bin, cls_div)
    SN_RUN(sty_mod, in_bin, cls_mod)
#elif SN_GROUP == 5
    SN_RUN(fb_add, in_bin, cls_add)
    SN_RUN(fb_sub, in_bin, cls_sub)
    SN_RUN(fb_mul, in_bin, cls_mul)
#ifndef SN_NO_HANDLER_DIV
    SN_RUN(fb_div, in_bin, cls_div)
#endif
#ifndef SN_NO_HANDLER_DIV
    SN_RUN(fb_mod, in_bin, cls_mod)
#endif
#elif SN_GROUP == 6
    SN_RUN(kind_add, in_bin, cls_add)
    SN_RUN(kind_sub, in_bin, cls_sub)
    SN_RUN(kind_mul, in_bin, cls_mul)
#ifndef SN_NO_HANDLER_DIV
    SN_RUN(kind_div, in_bin, cls_div)
#endif
#ifndef SN_NO_HANDLER_DIV
    SN_RUN(kind_mod, in_bin, cls_mod)
#endif
#elif SN_GROUP == 7
    SN_RUN(fsat_add, in_bin, cls_add)
    SN_RUN(fsat_sub, in_bin, cls_sub)
    SN_RUN(fsat_mul, in_bin, cls_mul)
    SN_RUN(fsat_div, in_bin, cls_div)
    SN_RUN(fsat_mod, in_bin, cls_mod)
#elif SN_GROUP == 8
    SN_RUN(fovf_add, in_bin, cls_add)
    SN_RUN(fovf_sub, in_bin, cls_sub)
    SN_RUN(fovf_mul, in_bin, cls_mul)
    SN_RUN(fovf_div, in_bin, cls_div)
    SN_RUN(fovf_mod, in_bin, cls_mod)
#elif SN_GROUP == 9
    SN_RUN(fchk_add, in_bin, cls_add)
    SN_RUN(fchk_sub, in_bin, cls_sub)
    SN_RUN(fchk_mul, in_bin, cls_mul)
    SN_RUN(fchk_div, in_bin, cls_div)
    SN_RUN(fchk_mod, in_bin, cls_mod)
#elif SN_GROUP == 10
    SN_RUN(fstr_add, in_bin, cls_add)
    SN_RUN(fstr_sub, in_bin, cls_sub)
    SN_RUN(fstr_mul, in_bin, cls_mul)
    SN_RUN(fstr_div, in_bin, cls_div)
    SN_RUN(fstr_mod, in_bin, cls_mod)
#  if SN_BITS < 128
    SN_RUN(fwid_add, in_bin, nullptr)
    SN_RUN(fwid_mul, in_bin, nullptr)
#  endif
#elif SN_GROUP == 11
#  if SN_SIGNED
    SN_RUN(thr_neg, in_un, cls_neg)
    SN_RUN(sat_neg, in_un, cls_neg)
    SN_RUN(sty_neg, in_un, cls_neg)
    SN_RUN(fb_neg, in_un, cls_neg)
    SN_RUN(kind_neg, in_un, cls_neg)
#  else
    SN_RUN(thr_shl, in_sh, cls_shl)
    SN_RUN(thr_shr, in_sh, cls_shr)
    SN_RUN(sat_shl, in_sh, cls_shl)
    SN_RUN(sat_shr, in_sh, cls_shr)
    SN_RUN(sty_shl, in_sh, cls_shl)
    SN_RUN(sty_shr, in_sh, cls_shr)
    SN_RUN(fb_shl, in_sh, cls_shl)
    SN_RUN(fb_shr, in_sh, cls_shr)
    SN_RUN(kind_shl, in_sh, cls_shl)
    SN_RUN(kind_shr, in_sh, cls_shr)
#  endif
#elif SN_GROUP == 12
#  if !SN_SIGNED
    SN_RUN(fsat_shl, in_sh, cls_shl)
    SN_RUN(fsat_shr, in_sh, cls_shr)
    SN_RUN(fovf_shl, in_sh, cls_shl)
    SN_RUN(fovf_shr, in_sh, cls_shr)
    SN_RUN(fchk_shl, in_sh, cls_shl)
    SN_RUN(fchk_shr, in_sh, cls_shr)
    SN_RUN(fstr_shl, in_sh, cls_shl)
    SN_RUN(fstr_shr, in_sh, cls_shr)
#  endif
#endif
    std::printf("TOTAL cases=%ld mismatches=%ld\n", g_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}
