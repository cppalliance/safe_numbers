// L04-F1 float differential: constant evaluation (per-input probe) vs runtime over the float edge set.
// Build: -DSN_F=double|float. Reports, per (form, op, a, b):
//   F1  constant evaluation yields a value that differs from runtime (non-NaN bits, flag or handler kind)
//   F1  constant evaluation yields a value where runtime throws
//   F2  constant evaluation fails where runtime returns a value (counted per form, listed once per class)

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <utility>

using namespace boost::safe_numbers;

using F = SN_F;
using bits_t = std::conditional_t<std::is_same_v<F, float>, std::uint32_t, std::uint64_t>;

struct fb_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};
struct kind_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind k, const T, const char*) const noexcept -> T
    {
        return static_cast<T>(101 + static_cast<int>(k));
    }
};

template <class H>
using basic_t = std::conditional_t<std::is_same_v<F, float>, basic_f32<H>, basic_f64<H>>;
using t_thr = basic_t<throwing>;
using t_sat = basic_t<saturating>;
using t_fb = basic_t<fb_handler>;
using t_kind = basic_t<kind_handler>;

// form: 0 value, 1 pair, 4 error (not constant, or exception)
struct enc
{
    std::uint8_t form {4};
    bool flag {false};
    bits_t bits {0};
};

template <class R>
constexpr enc encode(const R& r)
{
    enc e {};
    if constexpr (requires { r.second; })
    {
        e.form = 1;
        e.bits = std::bit_cast<bits_t>(static_cast<F>(r.first));
        e.flag = r.second;
    }
    else if constexpr (std::is_same_v<R, bool>)
    {
        e.form = 0;
        e.bits = r ? 1 : 0;
    }
    else if constexpr (std::is_integral_v<R>)
    {
        e.form = 0;
        e.bits = static_cast<bits_t>(r);
    }
    else
    {
        e.form = 0;
        e.bits = std::bit_cast<bits_t>(static_cast<F>(r));
    }
    return e;
}

constexpr auto& edges {sn::edges::float_edges<F>};
constexpr std::size_t n_edges {std::size(edges)};

template <class C, std::size_t I, std::size_t J>
constexpr enc constant_side()
{
    using T = typename C::type;
    if constexpr (sn::constant_evaluable<[] {
                      return C::apply(T {std::bit_cast<F>(edges[I])}, T {std::bit_cast<F>(edges[J])});
                  }>)
    {
        constexpr enc e {encode(C::apply(T {std::bit_cast<F>(edges[I])}, T {std::bit_cast<F>(edges[J])}))};
        return e;
    }
    else
    {
        return enc {};
    }
}

template <class C>
enc runtime_side(const bits_t a, const bits_t b)
{
    using T = typename C::type;
    try
    {
        return encode(C::apply(T {std::bit_cast<F>(sn::opaque(a))}, T {std::bit_cast<F>(sn::opaque(b))}));
    }
    catch (...)
    {
        return enc {};
    }
}

constexpr bool is_nan_bits(const bits_t b)
{
    constexpr bits_t sign {bits_t {1} << (sizeof(bits_t) * 8 - 1)};
    constexpr bits_t inf {std::bit_cast<bits_t>(std::numeric_limits<F>::infinity())};
    return static_cast<bits_t>(b & ~sign) > inf;
}

static long g_f1 {0};
static long g_f2 {0};
static long g_cases {0};

template <class C, std::size_t... K>
void compare(std::index_sequence<K...>)
{
    static constexpr std::array<enc, sizeof...(K)> ct {constant_side<C, K / n_edges, K % n_edges>()...};
    long f1 {0};
    long f2 {0};
    long agree_err {0};
    for (std::size_t k {0}; k < sizeof...(K); ++k)
    {
        const bits_t a {edges[k / n_edges]};
        const bits_t b {edges[k % n_edges]};
        const enc rt {runtime_side<C>(a, b)};
        const enc c {ct[k]};
        ++g_cases;
        if (c.form == 4 && rt.form == 4)
        {
            ++agree_err;
            continue;
        }
        if (c.form == 4)
        {
            ++f2;
            if (f2 <= 3)
            {
                std::printf("F2 %s a=0x%llx b=0x%llx: not constant; runtime value 0x%llx flag=%d\n", C::name,
                            static_cast<unsigned long long>(a), static_cast<unsigned long long>(b),
                            static_cast<unsigned long long>(rt.bits), rt.flag ? 1 : 0);
            }
            continue;
        }
        const bool value_ok {c.bits == rt.bits || (C::is_float_value && is_nan_bits(c.bits) && is_nan_bits(rt.bits))};
        if (rt.form == 4 || c.form != rt.form || !value_ok || c.flag != rt.flag)
        {
            ++f1;
            if (f1 <= 6)
            {
                std::printf("F1 %s a=0x%llx b=0x%llx: constant form=%d 0x%llx flag=%d; runtime form=%d 0x%llx flag=%d\n", C::name,
                            static_cast<unsigned long long>(a), static_cast<unsigned long long>(b), static_cast<int>(c.form),
                            static_cast<unsigned long long>(c.bits), c.flag ? 1 : 0, static_cast<int>(rt.form),
                            static_cast<unsigned long long>(rt.bits), rt.flag ? 1 : 0);
            }
        }
    }
    std::printf("%-16s cases=%zu both_error=%ld F1=%ld F2=%ld\n", C::name, sizeof...(K), agree_err, f1, f2);
    g_f1 += f1;
    g_f2 += f2;
}

#define SN_COMBO(NAME, TYPE, ISFLOAT, EXPR)                                                                            \
    struct NAME                                                                                                        \
    {                                                                                                                  \
        using type = TYPE;                                                                                             \
        static constexpr const char* name {#NAME};                                                                     \
        static constexpr bool is_float_value {ISFLOAT};                                                                \
        static constexpr auto apply(const TYPE a, const TYPE b)                                                        \
        {                                                                                                              \
            return EXPR;                                                                                               \
        }                                                                                                              \
    };

constexpr int cmp_code(const std::partial_ordering o)
{
    return o == std::partial_ordering::less ? 1 : (o == std::partial_ordering::greater ? 2 : (o == std::partial_ordering::equivalent ? 3 : 4));
}

SN_COMBO(thr_add, t_thr, true, a + b)
SN_COMBO(thr_sub, t_thr, true, a - b)
SN_COMBO(thr_mul, t_thr, true, a * b)
SN_COMBO(thr_div, t_thr, true, a / b)
SN_COMBO(sat_add, t_sat, true, a + b)
SN_COMBO(sat_sub, t_sat, true, a - b)
SN_COMBO(sat_mul, t_sat, true, a * b)
SN_COMBO(sat_div, t_sat, true, a / b)
SN_COMBO(ovf_add, t_thr, true, overflowing_add(a, b))
SN_COMBO(ovf_sub, t_thr, true, overflowing_sub(a, b))
SN_COMBO(ovf_mul, t_thr, true, overflowing_mul(a, b))
SN_COMBO(ovf_div, t_thr, true, overflowing_div(a, b))
SN_COMBO(fb_add, t_fb, true, a + b)
SN_COMBO(fb_sub, t_fb, true, a - b)
SN_COMBO(fb_mul, t_fb, true, a * b)
SN_COMBO(fb_div, t_fb, true, a / b)
SN_COMBO(kind_add, t_kind, true, a + b)
SN_COMBO(kind_sub, t_kind, true, a - b)
SN_COMBO(kind_mul, t_kind, true, a * b)
SN_COMBO(kind_div, t_kind, true, a / b)
SN_COMBO(cmp_3way, t_thr, false, cmp_code(a <=> b))
SN_COMBO(cmp_eq, t_thr, false, a == b)
SN_COMBO(cmp_lt, t_thr, false, a < b)
SN_COMBO(cmp_le, t_thr, false, a <= b)
SN_COMBO(cmp_ne, t_thr, false, a != b)

#define SN_RUN(NAME) compare<NAME>(std::make_index_sequence<n_edges * n_edges> {});

int main()
{
    SN_RUN(thr_add)
    SN_RUN(thr_sub)
    SN_RUN(thr_mul)
    SN_RUN(thr_div)
    SN_RUN(sat_add)
    SN_RUN(sat_sub)
    SN_RUN(sat_mul)
    SN_RUN(sat_div)
    SN_RUN(ovf_add)
    SN_RUN(ovf_sub)
    SN_RUN(ovf_mul)
    SN_RUN(ovf_div)
    SN_RUN(fb_add)
    SN_RUN(fb_sub)
    SN_RUN(fb_mul)
    SN_RUN(fb_div)
    SN_RUN(kind_add)
    SN_RUN(kind_sub)
    SN_RUN(kind_mul)
    SN_RUN(kind_div)
    SN_RUN(cmp_3way)
    SN_RUN(cmp_eq)
    SN_RUN(cmp_lt)
    SN_RUN(cmp_le)
    SN_RUN(cmp_ne)
    std::printf("TOTAL cases=%ld F1=%ld F2=%ld\n", g_cases, g_f1, g_f2);
    return g_f1 == 0 ? 0 : 1;
}
