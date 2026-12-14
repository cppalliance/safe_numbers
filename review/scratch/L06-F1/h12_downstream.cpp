// H12: arithmetic on wider and narrower safe types downstream of a bounded value (C.BOUNDED.ASSUME.1).
// The conversion out of the bounded type gives the optimizer [Min, Max]; every downstream check that this fact
// does not make impossible must still fire. Oracle: sn::oracle::expect (cpp_int) on the converted values.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using big = so::big;

static long cases {}, failures {};

static void report(const char* b, const char* w, const char* op, const long a, const long c, const std::string& err)
{
    ++failures;
    if (failures < 40) { std::printf("VIOLATION: %s -> %s: %ld %s %ld: %s\n", b, w, a, op, c, err.c_str()); }
}

// W is a safe type; B a bounded type whose whole domain fits W (so the conversion itself never throws)
// values of [lo, hi]: all of them for narrow domains, else both ends (24 wide) and every 7th value
static std::vector<long> band(const long lo, const long hi)
{
    std::vector<long> v;
    for (long a {lo}; a <= hi; ++a)
    {
        if (hi - lo <= 64 || a - lo < 24 || hi - a < 24 || (a - lo) % 7 == 0) { v.push_back(a); }
    }
    return v;
}

template <class B, class W, bool visible>
[[gnu::noinline]] static void downstream(const char* bname, const char* wname, const long lo, const long hi)
{
    using BU = typename B::basis_type::basis_type;
    using WU = typename W::basis_type;
    constexpr auto t {so::int_type_of<W>()};
    constexpr bool sgn {std::numeric_limits<WU>::is_signed};
    const std::vector<long> vals {band(lo, hi)};
    for (const long a : vals)
    {
        for (const long c : vals)
        {
            const B x {visible ? B {static_cast<BU>(a)} : sn::opaque(B {static_cast<BU>(a)})};
            const B y {visible ? B {static_cast<BU>(c)} : sn::opaque(B {static_cast<BU>(c)})};
            const auto run {[&](const so::op o, const char* name, auto&& f)
            {
                ++cases;
                const auto want {so::expect(t, so::policy::throw_exception, o, big {a}, big {c})};
                if (want.form == so::outcome::unsupported || want.form == so::outcome::ill_formed) { return; }
                const auto err {so::check(want, so::observe(f))};
                if (!err.empty()) { report(bname, wname, name, a, c, err); }
            }};
            run(so::op::add, "+", [&] { return static_cast<W>(x) + static_cast<W>(y); });
            run(so::op::sub, "-", [&] { return static_cast<W>(x) - static_cast<W>(y); });
            run(so::op::mul, "*", [&] { return static_cast<W>(x) * static_cast<W>(y); });
            run(so::op::div, "/", [&] { return static_cast<W>(x) / static_cast<W>(y); });
            run(so::op::mod, "%", [&] { return static_cast<W>(x) % static_cast<W>(y); });
            if constexpr (!sgn)
            {
                run(so::op::shl, "<<", [&] { return static_cast<W>(x) << static_cast<W>(y); });
                run(so::op::shr, ">>", [&] { return static_cast<W>(x) >> static_cast<W>(y); });
            }
            // a chain: (x * y + x) * y, exact value or the first error
            {
                ++cases;
                const big m {big {a} * c};
                const big s {m + a};
                const big r {s * c};
                const big tmax {sgn ? big {(big {1} << (t.bits - 1)) - 1} : big {(big {1} << t.bits) - 1}};
                const big tmin {sgn ? big {-(big {1} << (t.bits - 1))} : big {0}};
                const bool ok {m >= tmin && m <= tmax && s >= tmin && s <= tmax && r >= tmin && r <= tmax};
                const auto ob {so::observe([&] { return (static_cast<W>(x) * static_cast<W>(y) + static_cast<W>(x)) * static_cast<W>(y); })};
                if (ok ? (ob.form != so::seen::value || ob.value != r) : (ob.form != so::seen::threw))
                {
                    report(bname, wname, "chain", a, c, ok ? "wrong value or spurious throw" : "missing error: got value " + ob.value.str());
                }
            }
            // named policy forms on the converted values
            {
                ++cases;
                const big r {big {a} * c};
                const big tmax {sgn ? big {(big {1} << (t.bits - 1)) - 1} : big {(big {1} << t.bits) - 1}};
                const big tmin {sgn ? big {-(big {1} << (t.bits - 1))} : big {0}};
                const auto ch {checked_mul(static_cast<W>(x), static_cast<W>(y))};
                const bool fits {r >= tmin && r <= tmax};
                if (fits != ch.has_value() || (fits && so::to_z(*ch) != r)) { report(bname, wname, "checked_mul", a, c, "wrong"); }
                const auto sat {saturating_mul(static_cast<W>(x), static_cast<W>(y))};
                const big want {r > tmax ? tmax : (r < tmin ? tmin : r)};
                if (so::to_z(sat) != want) { report(bname, wname, "saturating_mul", a, c, "got " + so::to_z(sat).str() + " want " + want.str()); }
                const big s {big {a} + c};
                const auto cha {checked_add(static_cast<W>(x), static_cast<W>(y))};
                const bool fits2 {s >= tmin && s <= tmax};
                if (fits2 != cha.has_value() || (fits2 && so::to_z(*cha) != s)) { report(bname, wname, "checked_add", a, c, "wrong"); }
                const big d {big {a} - c};
                const auto chs {checked_sub(static_cast<W>(x), static_cast<W>(y))};
                const bool fits3 {d >= tmin && d <= tmax};
                if (fits3 != chs.has_value() || (fits3 && so::to_z(*chs) != d)) { report(bname, wname, "checked_sub", a, c, "wrong"); }
            }
        }
    }
}

// narrowing conversion out of a bounded type whose domain only partly fits the target
template <class B, class N, bool visible>
[[gnu::noinline]] static void narrowing(const char* bname, const char* nname, const long lo, const long hi)
{
    using BU = typename B::basis_type::basis_type;
    using NU = typename N::basis_type;
    for (long a {lo}; a <= hi; ++a)
    {
        ++cases;
        const B x {visible ? B {static_cast<BU>(a)} : sn::opaque(B {static_cast<BU>(a)})};
        const bool fits {a >= static_cast<long>(std::numeric_limits<NU>::min()) && a <= static_cast<long>(std::numeric_limits<NU>::max())};
        bool threw {};
        long got {};
        try { got = static_cast<long>(static_cast<NU>(static_cast<N>(x))); }
        catch (const std::domain_error&) { threw = true; }
        if (fits ? (threw || got != a) : !threw) { report(bname, nname, "narrow", a, 0, threw ? "spurious throw" : "wrong value " + std::to_string(got)); }
        // and to the builtin
        threw = false;
        try { got = static_cast<long>(static_cast<NU>(x)); }
        catch (const std::domain_error&) { threw = true; }
        if (fits ? (threw || got != a) : !threw) { report(bname, nname, "narrow builtin", a, 0, threw ? "spurious throw" : "wrong value " + std::to_string(got)); }
    }
}

#define DOWN(B, W, lo, hi) downstream<B, W, false>(#B, #W, lo, hi); downstream<B, W, true>(#B, #W, lo, hi)
#define NARROW(B, N, lo, hi) narrowing<B, N, false>(#B, #N, lo, hi); narrowing<B, N, true>(#B, #N, lo, hi)

int main()
{
    using b1_31 = bounded_uint<1U, 31U>;
    using b0_15 = bounded_uint<0U, 15U>;
    using b0_255 = bounded_uint<0U, 255U>;
    using b200_255 = bounded_uint<200U, 255U>;
    using b250_300 = bounded_uint<250U, 300U>;
    using b65500_65600 = bounded_uint<65500U, 65600U>;
    using s8_7 = bounded_int<-8, 7>;
    using s128_127 = bounded_int<-128, 127>;
    using s1_31 = bounded_int<1, 31>;
    using sneg = bounded_int<-100, -1>;
    using s120_140 = bounded_int<120, 140>;
    using s32760_32780 = bounded_int<32760, 32780>;
    using sm130_m120 = bounded_int<-130, -120>;
    DOWN(b1_31, u8, 1, 31); DOWN(b1_31, u16, 1, 31); DOWN(b1_31, u32, 1, 31); DOWN(b1_31, u64, 1, 31);
    DOWN(b0_15, u8, 0, 15); DOWN(b0_15, u32, 0, 15);
    DOWN(b0_255, u8, 0, 255); DOWN(b0_255, u16, 0, 255); DOWN(b0_255, u32, 0, 255);
    DOWN(b200_255, u8, 200, 255); DOWN(b200_255, u16, 200, 255); DOWN(b200_255, u32, 200, 255); DOWN(b200_255, u64, 200, 255);
    DOWN(b250_300, u16, 250, 300); DOWN(b250_300, u32, 250, 300);
    DOWN(b65500_65600, u32, 65500, 65600); DOWN(b65500_65600, u64, 65500, 65600);
    DOWN(s8_7, i8, -8, 7); DOWN(s8_7, i16, -8, 7); DOWN(s8_7, i32, -8, 7); DOWN(s8_7, i64, -8, 7);
    DOWN(s128_127, i8, -128, 127); DOWN(s128_127, i16, -128, 127); DOWN(s128_127, i32, -128, 127);
    DOWN(s1_31, i8, 1, 31); DOWN(s1_31, i32, 1, 31);
    DOWN(sneg, i8, -100, -1); DOWN(sneg, i16, -100, -1); DOWN(sneg, i64, -100, -1);
    DOWN(s120_140, i16, 120, 140); DOWN(s120_140, i32, 120, 140);
    DOWN(s32760_32780, i32, 32760, 32780); DOWN(s32760_32780, i64, 32760, 32780);
    DOWN(sm130_m120, i16, -130, -120);
    NARROW(b250_300, u8, 250, 300);
    NARROW(b65500_65600, u16, 65500, 65600);
    NARROW(b65500_65600, u8, 65500, 65600);
    NARROW(s120_140, i8, 120, 140);
    NARROW(sm130_m120, i8, -130, -120);
    NARROW(s32760_32780, i16, 32760, 32780);
    NARROW(s32760_32780, i8, 32760, 32780);
    std::printf("cases=%ld failures=%ld\n", cases, failures);
    return failures ? 1 : 0;
}
