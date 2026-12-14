// L04-F1 SIMD differential (array backend on this host): simd::vec lanes in constant evaluation vs
// runtime vs the scalar cpp_int oracle, for the forms that never throw.
// Build: -DSN_FAM=u64 -DSN_BITS=64 -DSN_SIGNED=0 -DSN_INPUTS='"inc/inputs_u64.inc"'

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <type_traits>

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

using t_thr = SN_FAM;
using t_sat = SN_CAT(sat_, SN_FAM);
using basis_t = t_thr::basis_type;

constexpr int lanes {4};
using vec_thr = simd::vec<t_thr, lanes>;
using vec_sat = simd::vec<t_sat, lanes>;

struct enc
{
    bool flag {false};
    std::uint64_t lo {0};
    std::uint64_t hi {0};

    constexpr bool operator==(const enc&) const = default;
};

constexpr void put(enc& e, const basis_t b)
{
    if constexpr (std::is_signed_v<basis_t>)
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

// Hides the value from the optimizer at runtime; plain in constant evaluation
constexpr basis_t load(const std::uint64_t lo)
{
    const auto v {static_cast<basis_t>(lo)};
    return std::is_constant_evaluated() ? v : sn::opaque(v);
}

// form: 0 overflowing_*, 1 saturating_* on the default vector, 2 operator on the sat_ vector
// op: 0 add, 1 sub, 2 mul
template <std::size_t N>
constexpr auto fill(const raw2 (&in)[N], const int form, const int op)
{
    std::array<enc, N> out {};
    for (std::size_t i {0}; i + lanes <= N; i += lanes)
    {
        const vec_thr a {[&](const auto k) { return t_thr {load(in[i + static_cast<std::size_t>(k)].al)}; }};
        const vec_thr b {[&](const auto k) { return t_thr {load(in[i + static_cast<std::size_t>(k)].bl)}; }};
        if (form == 0)
        {
            const auto r {op == 0 ? simd::overflowing_add(a, b) : (op == 1 ? simd::overflowing_sub(a, b) : simd::overflowing_mul(a, b))};
            for (int k {0}; k < lanes; ++k)
            {
                auto& e {out[i + static_cast<std::size_t>(k)]};
                put(e, static_cast<basis_t>(r.first[k]));
                e.flag = r.second[k];
            }
        }
        else if (form == 1)
        {
            const auto r {op == 0 ? simd::saturating_add(a, b) : (op == 1 ? simd::saturating_sub(a, b) : simd::saturating_mul(a, b))};
            for (int k {0}; k < lanes; ++k)
            {
                put(out[i + static_cast<std::size_t>(k)], static_cast<basis_t>(r[k]));
            }
        }
        else
        {
            const vec_sat sa {[&](const auto k) { return t_sat {load(in[i + static_cast<std::size_t>(k)].al)}; }};
            const vec_sat sb {[&](const auto k) { return t_sat {load(in[i + static_cast<std::size_t>(k)].bl)}; }};
            const auto r {op == 0 ? sa + sb : (op == 1 ? sa - sb : sa * sb)};
            for (int k {0}; k < lanes; ++k)
            {
                put(out[i + static_cast<std::size_t>(k)], static_cast<basis_t>(r[k]));
            }
        }
    }
    return out;
}

static big to_big(const std::uint64_t lo)
{
    return so::to_z(static_cast<basis_t>(lo));
}

static void words(const big& v, std::uint64_t& hi, std::uint64_t& lo)
{
    const big u {v < 0 ? big {v + (big {1} << 128)} : v};
    lo = static_cast<std::uint64_t>(u & big {UINT64_MAX});
    hi = static_cast<std::uint64_t>((u >> 64) & big {UINT64_MAX});
}

static long g_bad {0};
static long g_cases {0};

template <std::size_t N>
void compare(const raw2 (&in)[N], const std::array<enc, N>& ct, const int form, const int op)
{
    static const char* const forms[] {"simd::overflowing", "simd::saturating", "sat vec operator"};
    static const char* const ops[] {"add", "sub", "mul"};
    const auto rt {fill(in, form, op)};
    const so::int_type t {SN_BITS, SN_SIGNED != 0};
    const so::op oo {op == 0 ? so::op::add : (op == 1 ? so::op::sub : so::op::mul)};
    long bad {0};
    for (std::size_t i {0}; i + lanes <= N; ++i)
    {
        if (i >= (N / lanes) * lanes)
        {
            break;
        }
        const auto x {so::expect(t, form == 0 ? so::policy::overflow_tuple : so::policy::saturate, oo, to_big(in[i].al), to_big(in[i].bl))};
        enc ex {};
        words(x.value, ex.hi, ex.lo);
        ex.flag = x.flag;
        ++g_cases;
        if (!(ct[i] == ex) || !(rt[i] == ex))
        {
            ++bad;
            if (bad <= 6)
            {
                std::printf("MISMATCH %s_%s lane %zu a=0x%llx b=0x%llx: expected 0x%llx:%llx flag=%d, constant 0x%llx:%llx flag=%d, runtime 0x%llx:%llx flag=%d\n",
                            forms[form], ops[op], i % lanes, static_cast<unsigned long long>(in[i].al),
                            static_cast<unsigned long long>(in[i].bl), static_cast<unsigned long long>(ex.hi),
                            static_cast<unsigned long long>(ex.lo), ex.flag ? 1 : 0, static_cast<unsigned long long>(ct[i].hi),
                            static_cast<unsigned long long>(ct[i].lo), ct[i].flag ? 1 : 0, static_cast<unsigned long long>(rt[i].hi),
                            static_cast<unsigned long long>(rt[i].lo), rt[i].flag ? 1 : 0);
            }
        }
    }
    std::printf("%s_%s mismatches=%ld\n", forms[form], ops[op], bad);
    g_bad += bad;
}

template <int Form, int Op>
void run()
{
    static constexpr auto tab {fill(in_bin, Form, Op)};
    compare(in_bin, tab, Form, Op);
}

int main()
{
    run<0, 0>();
    run<0, 1>();
    run<0, 2>();
    run<1, 0>();
    run<1, 1>();
    run<1, 2>();
    run<2, 0>();
    run<2, 1>();
    run<2, 2>();
    std::printf("TOTAL cases=%ld mismatches=%ld\n", g_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}
