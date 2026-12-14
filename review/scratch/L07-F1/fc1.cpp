// FP contraction probe (build with -ffp-contract=fast): a*b+c through the library types.
// Looks for a delivered non-finite value with no error, or an overflowing_* flag that
// disagrees with the value it comes with (C.FLOAT.ENV.1 rule).
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class T> [[gnu::noinline]] T muladd(const T a, const T b, const T c) { return a * b + c; }
[[gnu::noinline]] double bare(const double a, const double b, const double c) { return a * b + c; }
[[gnu::noinline]] std::pair<f64, bool> ovf(const f64 a, const f64 b, const f64 c)
{
    const auto [p, f1] {overflowing_mul(a, b)};
    const auto [s, f2] {overflowing_add(p, c)};
    return {s, f1 || f2};
}
[[gnu::noinline]] double unfused(const double a, const double b, const double c)
{
    volatile double p {a * b};
    return p + c;
}

int main()
{
    std::mt19937_64 g {3};
    std::uniform_real_distribution<double> m {1.0, 2.0};
    long long n {0}, silent {0}, flagbad {0}, eq_fused {0}, eq_unfused {0}, sat_ne_bare {0}, threw_but_bare_finite {0};
    for (long long i {0}; i < 3000000; ++i)
    {
        // products near the overflow frontier, c cancels most of it
        const int ea {static_cast<int>(g() % 40) + 500};
        const double a {std::ldexp(m(g), ea) * ((g() & 1) ? 1 : -1)};
        const double b {std::ldexp(m(g), 1023 - ea + static_cast<int>(g() % 3) - 1) * ((g() & 1) ? 1 : -1)};
        const double c {std::ldexp(m(g), 1023 - static_cast<int>(g() % 3)) * ((g() & 1) ? 1 : -1)};
        const double ao {sn::opaque(a)}, bo {sn::opaque(b)}, co {sn::opaque(c)};
        ++n;
        const double fb {bare(ao, bo, co)};
        const double uf {unfused(ao, bo, co)};
        bool threw {false};
        double lv {};
        try { lv = static_cast<double>(muladd(f64 {ao}, f64 {bo}, f64 {co})); }
        catch (const std::exception&) { threw = true; }
        if (!threw)
        {
            if (!std::isfinite(lv)) { ++silent; if (silent <= 5) { std::printf("VIOLATION: f64 %a*%a+%a delivered %a with no error\n", a, b, c, lv); } }
            if (std::bit_cast<std::uint64_t>(lv) == std::bit_cast<std::uint64_t>(fb)) { ++eq_fused; }
            if (std::bit_cast<std::uint64_t>(lv) == std::bit_cast<std::uint64_t>(uf)) { ++eq_unfused; }
        }
        else if (std::isfinite(fb)) { ++threw_but_bare_finite; }
        const double sv {static_cast<double>(muladd(sat_f64 {ao}, sat_f64 {bo}, sat_f64 {co}))};
        if (std::bit_cast<std::uint64_t>(sv) != std::bit_cast<std::uint64_t>(fb) && !(std::isnan(sv) && std::isnan(fb))) { ++sat_ne_bare; }
        const auto [ov, fl] {ovf(f64 {ao}, f64 {bo}, f64 {co})};
        const double ovd {static_cast<double>(ov)};
        if (!std::isfinite(ovd) && !fl) { ++flagbad; if (flagbad <= 5) { std::printf("VIOLATION: overflowing chain %a*%a+%a: value %a flag false\n", a, b, c, ovd); } }
    }
    std::printf("n=%lld silent_nonfinite=%lld flag_false_on_nonfinite=%lld | no-throw results: ==bare(same flags) %lld, ==unfused %lld | sat != bare %lld | library threw where bare a*b+c is finite %lld\n",
                n, silent, flagbad, eq_fused, eq_unfused, sat_ne_bare, threw_but_bare_finite);
    return silent + flagbad == 0 ? 0 : 1;
}
