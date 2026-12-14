// L07-F2 H12b: pow near the overflow threshold: for many x, the two y next to log(threshold)/log(x).
// Reports every (x, y) where the platform pow is infinite and the correctly rounded result is finite, or the reverse.
#include <mpfr.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <limits>
#include <random>

template <class F> struct fmt;
template <> struct fmt<double> { static constexpr int prec {53}; static constexpr int emax {1024}; static constexpr int emin {-1073}; };
template <> struct fmt<float> { static constexpr int prec {24}; static constexpr int emax {128}; static constexpr int emin {-148}; };

template <class F>
long run(const long count, const std::uint64_t seed, const char* name)
{
    mpfr_set_emax(fmt<F>::emax);
    mpfr_set_emin(fmt<F>::emin);
    mpfr_t mx, my, mr, lt, lx, q, hi;
    mpfr_init2(mx, 64); mpfr_init2(my, 64); mpfr_init2(mr, fmt<F>::prec);
    mpfr_init2(lt, 200); mpfr_init2(lx, 200); mpfr_init2(q, 200); mpfr_init2(hi, 400);
    // log of the rounding threshold 2^emax - 2^(emax - prec - 1)
    {
        mpfr_set_emax(mpfr_get_emax_max());
        mpfr_t t; mpfr_init2(t, 400);
        mpfr_set_ui_2exp(t, 1, fmt<F>::emax, MPFR_RNDN);
        mpfr_t u; mpfr_init2(u, 400);
        mpfr_set_ui_2exp(u, 1, fmt<F>::emax - fmt<F>::prec - 1, MPFR_RNDN);
        mpfr_sub(t, t, u, MPFR_RNDN);
        mpfr_log(lt, t, MPFR_RNDN);
        mpfr_clear(t); mpfr_clear(u);
    }
    std::mt19937_64 g {seed};
    long diffs {};
    long near {};
    long spurious {};
    for (long i {}; i < count; ++i)
    {
        // x in a spread of ranges: (1, 2), (2, 2^20), and (0.5, 1) with negative y
        F x;
        const auto sel {g() % 4};
        const double u {static_cast<double>(g() >> 11) * 0x1p-53};
        if (sel == 0) { x = static_cast<F>(1.0 + u); }
        else if (sel == 1) { x = static_cast<F>(std::ldexp(1.0 + u, 1 + static_cast<int>(g() % 20))); }
        else if (sel == 2) { x = static_cast<F>(0.5 + u * 0.5); }
        else { x = static_cast<F>(1.0 + std::ldexp(u, -static_cast<int>(g() % 20))); }
        if (x == F {1} || x <= F {0}) { continue; }
        mpfr_set_emax(mpfr_get_emax_max());
        mpfr_set_emin(mpfr_get_emin_min());
        mpfr_set_d(mx, static_cast<double>(x), MPFR_RNDN);
        mpfr_log(lx, mx, MPFR_RNDN);
        mpfr_div(q, lt, lx, MPFR_RNDN);
        const F y0 {static_cast<F>(mpfr_get_d(q, MPFR_RNDN))};
        const F ys[] {std::nextafter(y0, F {0}), y0, std::nextafter(y0, y0 * F {2})};
        for (const F y : ys)
        {
            if (!std::isfinite(y)) { continue; }
            mpfr_set_emax(fmt<F>::emax);
            mpfr_set_emin(fmt<F>::emin);
            mpfr_set_d(my, static_cast<double>(y), MPFR_RNDN);
            mpfr_clear_flags();
            mpfr_pow(mr, mx, my, MPFR_RNDN);
            const bool ok_finite {mpfr_number_p(mr) != 0};
            volatile F vx {x};
            volatile F vy {y};
            const F r {std::pow(static_cast<F>(vx), static_cast<F>(vy))};
            const bool rt_finite {std::isfinite(r)};
            if (ok_finite && mpfr_get_d(mr, MPFR_RNDN) == static_cast<double>(std::numeric_limits<F>::max())) { ++near; }
            if (ok_finite != rt_finite)
            {
                ++diffs;
                if (ok_finite)
                {
                    ++spurious;
                    std::printf("  SPURIOUS %s(%a, %a): runtime %a, correctly rounded result is finite\n", name, static_cast<double>(x), static_cast<double>(y),
                                static_cast<double>(r));
                }
            }
        }
    }
    std::printf("%s: %ld x values, %ld pairs whose correctly rounded result is max, %ld differences, %ld of them runtime infinite where the correct result is finite\n", name, count, near, diffs, spurious);
    return diffs;
}

int main(int argc, char** argv)
{
    const long n {argc > 1 ? std::atol(argv[1]) : 1000000};
    const std::uint64_t seed {argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 2};
    if (argc > 3) { run<double>(n, seed, "pow"); }
    run<float>(n, seed, "powf");
    return 0;
}
