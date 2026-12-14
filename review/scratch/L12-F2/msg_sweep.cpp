// Runtime exception type and what() / handler message for every integer type against
// C.UINT.TABLE.1 / C.SINT.TABLE.1 (closes the gap noted in hunts/L05-F2.md: 32 to 128 bit messages).
#include <boost/safe_numbers.hpp>
#include "oracle/int_oracle.hpp"
#include "oracle/adapt.hpp"
#include "oracle/observe.hpp"
#include "oracle/recording_handler.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <string>

using namespace boost::safe_numbers;
namespace so = sn::oracle;

static long long g_cases {};
static long long g_err_cases {};
static int g_bad {};

static void report(const char* form, const so::int_type t, const so::op o, const so::big& a, const so::big& b, const std::string& e)
{
    if (!e.empty())
    {
        ++g_bad;
        if (g_bad <= 60)
        {
            std::printf("VIOLATION: %s%d %s op=%d a=%s b=%s: %s\n", t.is_signed ? "i" : "u", t.bits, form,
                        static_cast<int>(o), a.str().c_str(), b.str().c_str(), e.c_str());
        }
    }
}

template <class T, class F>
static void one(const char* form, const so::policy p, const so::op o, const so::big& a, const so::big& b, F&& f)
{
    constexpr auto t {so::int_type_of<T>()};
    const auto x {so::expect(t, p, o, a, b)};
    if (x.form == so::outcome::unsupported || x.form == so::outcome::ill_formed || x.form == so::outcome::exits)
    {
        return;
    }
    ++g_cases;
    so::observation ob {};
    if (p == so::policy::handler)
    {
        ob = so::observe_handler<typename T::basis_type>(f);
    }
    else
    {
        ob = so::observe(f);
    }
    if (x.form == so::outcome::throws || x.form == so::outcome::handler)
    {
        ++g_err_cases;
    }
    report(form, t, o, a, b, so::check(x, ob));
    report(form, t, o, a, b, so::check_message(t, o, x, ob));
}

template <class T, class S, class H>
static void sweep()
{
    constexpr auto t {so::int_type_of<T>()};
    const auto edges {sn::edges::int_edges_z(t.bits, t.is_signed)};
    constexpr auto TE {so::policy::throw_exception};
    for (const auto& za : edges)
    {
        const T a {sn::opaque(so::from_z<T>(za))};
        const S sa {sn::opaque(so::from_z<S>(za))};
        const H ha {sn::opaque(so::from_z<H>(za))};
        // unary forms
        one<T>("++x", TE, so::op::inc, za, 0, [&] { auto v {a}; return ++v; });
        one<T>("x++ (stored)", TE, so::op::inc, za, 0, [&] { auto v {a}; v++; return v; });
        one<T>("--x", TE, so::op::dec, za, 0, [&] { auto v {a}; return --v; });
        one<T>("x-- (stored)", TE, so::op::dec, za, 0, [&] { auto v {a}; v--; return v; });
        one<H>("h ++x", so::policy::handler, so::op::inc, za, 0, [&] { auto v {ha}; return ++v; });
        one<H>("h --x", so::policy::handler, so::op::dec, za, 0, [&] { auto v {ha}; return --v; });
        if constexpr (std::numeric_limits<typename T::basis_type>::is_signed)
        {
            one<T>("-x", TE, so::op::neg, za, 0, [&] { return -a; });
            one<H>("h -x", so::policy::handler, so::op::neg, za, 0, [&] { return -ha; });
        }
        for (const auto& zb : edges)
        {
            const T b {sn::opaque(so::from_z<T>(zb))};
            const S sb {sn::opaque(so::from_z<S>(zb))};
            const H hb {sn::opaque(so::from_z<H>(zb))};
            one<T>("a + b", TE, so::op::add, za, zb, [&] { return a + b; });
            one<T>("a - b", TE, so::op::sub, za, zb, [&] { return a - b; });
            one<T>("a * b", TE, so::op::mul, za, zb, [&] { return a * b; });
            one<T>("a / b", TE, so::op::div, za, zb, [&] { return a / b; });
            one<T>("a % b", TE, so::op::mod, za, zb, [&] { return a % b; });
            one<T>("a += b", TE, so::op::add, za, zb, [&] { auto v {a}; v += b; return v; });
            one<T>("a -= b", TE, so::op::sub, za, zb, [&] { auto v {a}; v -= b; return v; });
            one<T>("a *= b", TE, so::op::mul, za, zb, [&] { auto v {a}; v *= b; return v; });
            one<T>("a /= b", TE, so::op::div, za, zb, [&] { auto v {a}; v /= b; return v; });
            one<T>("a %= b", TE, so::op::mod, za, zb, [&] { auto v {a}; v %= b; return v; });
            one<T>("add<throw>(sat, sat)", TE, so::op::add, za, zb, [&] { return add<overflow_policy::throw_exception>(sa, sb); });
            one<T>("sub<throw>(sat, sat)", TE, so::op::sub, za, zb, [&] { return sub<overflow_policy::throw_exception>(sa, sb); });
            one<T>("mul<throw>(sat, sat)", TE, so::op::mul, za, zb, [&] { return mul<overflow_policy::throw_exception>(sa, sb); });
            one<T>("div<throw>(sat, sat)", TE, so::op::div, za, zb, [&] { return div<overflow_policy::throw_exception>(sa, sb); });
            one<T>("mod<throw>(sat, sat)", TE, so::op::mod, za, zb, [&] { return mod<overflow_policy::throw_exception>(sa, sb); });
            one<T>("add<throw>(h, h)", TE, so::op::add, za, zb, [&] { return add<overflow_policy::throw_exception>(ha, hb); });
            one<T>("mul<throw>(h, h)", TE, so::op::mul, za, zb, [&] { return mul<overflow_policy::throw_exception>(ha, hb); });
            one<T>("div<throw>(h, h)", TE, so::op::div, za, zb, [&] { return div<overflow_policy::throw_exception>(ha, hb); });
            one<S>("sat / sat", so::policy::saturate, so::op::div, za, zb, [&] { return sa / sb; });
            one<S>("sat % sat", so::policy::saturate, so::op::mod, za, zb, [&] { return sa % sb; });
            one<S>("saturating_div", so::policy::saturate, so::op::div, za, zb, [&] { return saturating_div(a, b); });
            one<S>("saturating_mod", so::policy::saturate, so::op::mod, za, zb, [&] { return saturating_mod(a, b); });
            one<T>("overflowing_div", so::policy::overflow_tuple, so::op::div, za, zb, [&] { return overflowing_div(a, b); });
            one<T>("overflowing_mod", so::policy::overflow_tuple, so::op::mod, za, zb, [&] { return overflowing_mod(a, b); });
            one<H>("h + h", so::policy::handler, so::op::add, za, zb, [&] { return ha + hb; });
            one<H>("h - h", so::policy::handler, so::op::sub, za, zb, [&] { return ha - hb; });
            one<H>("h * h", so::policy::handler, so::op::mul, za, zb, [&] { return ha * hb; });
            one<H>("h / h", so::policy::handler, so::op::div, za, zb, [&] { return ha / hb; });
            one<H>("h % h", so::policy::handler, so::op::mod, za, zb, [&] { return ha % hb; });
            one<H>("h += h", so::policy::handler, so::op::add, za, zb, [&] { auto v {ha}; v += hb; return v; });
            one<H>("h %= h", so::policy::handler, so::op::mod, za, zb, [&] { auto v {ha}; v %= hb; return v; });
            if constexpr (!std::numeric_limits<typename T::basis_type>::is_signed)
            {
                one<T>("a << b", TE, so::op::shl, za, zb, [&] { return a << b; });
                one<T>("a >> b", TE, so::op::shr, za, zb, [&] { return a >> b; });
                one<T>("a <<= b", TE, so::op::shl, za, zb, [&] { auto v {a}; v <<= b; return v; });
                one<T>("a >>= b", TE, so::op::shr, za, zb, [&] { auto v {a}; v >>= b; return v; });
                one<T>("shl<throw>(sat, sat)", TE, so::op::shl, za, zb, [&] { return shl<overflow_policy::throw_exception>(sa, sb); });
                one<T>("shr<throw>(sat, sat)", TE, so::op::shr, za, zb, [&] { return shr<overflow_policy::throw_exception>(sa, sb); });
                one<H>("h << h", so::policy::handler, so::op::shl, za, zb, [&] { return ha << hb; });
                one<H>("h >> h", so::policy::handler, so::op::shr, za, zb, [&] { return ha >> hb; });
            }
        }
    }
}

int main(int argc, char** argv)
{
    const std::string which {argc > 1 ? argv[1] : "all"};
    using rh = sn::recording_handler;
#define RUN(T) if (which == "all" || which == #T) { sweep<T, sat_##T, basic_##T<rh>>(); std::printf(#T ": cases=%lld error cases=%lld bad=%d\n", g_cases, g_err_cases, g_bad); }
    RUN(u8) RUN(u16) RUN(u32) RUN(u64) RUN(u128)
    RUN(i8) RUN(i16) RUN(i32) RUN(i64) RUN(i128)
    std::printf("total cases=%lld error cases=%lld bad=%d\n", g_cases, g_err_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}
