// L07-F2 H11: with -ffp-contract=fast, does a classification disagree with the value the library delivered,
// or does the library report an error where its own delivered values are all finite? (C.FLOAT.ENV.1 rule)
#include <boost/safe_numbers/floats.hpp>
#include "oracle/recording_handler.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;
using h64 = basic_f64<sn::recording_handler>;

[[gnu::noinline]] double bare(const double a, const double b, const double c) { return a * b + c; }
[[gnu::noinline]] double sat(const double a, const double b, const double c) { return static_cast<double>(sat_f64 {a} * sat_f64 {b} + sat_f64 {c}); }

struct thr_result { double t; double r; int err; }; // err: 0 none, 1 mul threw, 2 add threw
[[gnu::noinline]] thr_result thr(const double a, const double b, const double c)
{
    thr_result out {0.0, 0.0, 0};
    try
    {
        const f64 t {f64 {a} * f64 {b}};
        out.t = static_cast<double>(t);
        try
        {
            out.r = static_cast<double>(t + f64 {c});
        }
        catch (const std::exception&)
        {
            out.err = 2;
        }
    }
    catch (const std::exception&)
    {
        out.err = 1;
    }
    return out;
}

struct ovf_result { double t; bool f1; double r; bool f2; };
[[gnu::noinline]] ovf_result ovf(const double a, const double b, const double c)
{
    const auto m {overflowing_mul(f64 {a}, f64 {b})};
    const auto s {overflowing_add(m.first, f64 {c})};
    return {static_cast<double>(m.first), m.second, static_cast<double>(s.first), s.second};
}

[[gnu::noinline]] double hnd(const double a, const double b, const double c) { return static_cast<double>(h64 {a} * h64 {b} + h64 {c}); }

int main()
{
    std::mt19937_64 g {20261212};
    long n {};
    long bad {};
    long fused {};
    long thr_fused_value {};
    for (long i {}; i < 4'000'000; ++i)
    {
        // a * b lands within a few ulps of the overflow threshold, c cancels part of it
        const double a {std::ldexp(1.0 + static_cast<double>(g() >> 12) * 0x1p-52, 511 + static_cast<int>(g() % 2))};
        const double target {std::ldexp(2.0 - static_cast<double>(g() % 64) * 0x1p-53, 1023)};
        double b {target / a};
        b = std::nextafter(b, (g() & 1) != 0 ? 1e308 : 0.0);
        if ((g() & 3) == 0) { b = -b; }
        const double scale {static_cast<double>(static_cast<std::int64_t>(g() % 9) - 4)};
        const double c {std::ldexp(scale, 970 + static_cast<int>(g() % 4))};
        ++n;
        const double vb {bare(a, b, c)};
        const double fm {std::fma(a, b, c)};
        volatile double vp {a * b};
        const double unf {vp + c};
        if (vb == fm && fm != unf) { ++fused; }
        // sat: must equal the bare expression built with the same flags
        const double vs {sat(a, b, c)};
        if (!(vs == vb || (vs != vs && vb != vb))) { ++bad; if (bad < 10) { std::printf("VIOLATION: sat %a != bare %a (a=%a b=%a c=%a)\n", vs, vb, a, b, c); } }
        // throwing: no non-finite value delivered without an error; an error only when the value it classified is not finite
        const auto t {thr(a, b, c)};
        if (t.err == 0 && (!std::isfinite(t.t) || !std::isfinite(t.r))) { ++bad; if (bad < 10) { std::printf("VIOLATION: f64 delivered non-finite t=%a r=%a\n", t.t, t.r); } }
        if (t.err == 1 && std::isfinite(vp)) { ++bad; if (bad < 10) { std::printf("VIOLATION: f64 mul threw, product %a finite (a=%a b=%a)\n", static_cast<double>(vp), a, b); } }
        if (t.err == 2 && std::isfinite(unf) && std::isfinite(fm)) { ++bad; if (bad < 10) { std::printf("VIOLATION: f64 add threw, fused %a and unfused %a finite\n", fm, unf); } }
        if (t.err == 0 && t.r == fm && fm != unf) { ++thr_fused_value; }
        // overflowing: each flag must describe the value delivered next to it
        const auto o {ovf(a, b, c)};
        if (o.f1 != !std::isfinite(o.t) || o.f2 != !std::isfinite(o.r)) { ++bad; if (bad < 10) { std::printf("VIOLATION: overflowing flags (%a,%d) (%a,%d)\n", o.t, o.f1, o.r, o.f2); } }
        // handler: called exactly when a value it is handed is not finite; final value finite without a call
        sn::reset_record();
        const double vh {hnd(a, b, c)};
        const int calls {sn::record().calls};
        if (calls == 0 && !std::isfinite(vh)) { ++bad; if (bad < 10) { std::printf("VIOLATION: handler not called, result %a\n", vh); } }
        if (calls > 0 && std::isfinite(sn::last_fallback<double>())) { ++bad; if (bad < 10) { std::printf("VIOLATION: handler called with finite fallback %a\n", sn::last_fallback<double>()); } }
    }
    std::printf("fc: n=%ld bad=%ld bare-fused=%ld f64-delivers-fused=%ld\n", n, bad, fused, thr_fused_value);
    return bad != 0;
}
