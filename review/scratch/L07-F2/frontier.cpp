// L07-F2 H12: at the overflow frontier of a cmath function, does the platform function return an infinity
// where the correctly rounded result is finite (the wrapper then throws at runtime, while GCC's constant
// evaluation, which rounds correctly, returns a value)? Reference: MPFR. No library header is needed here.
#include <mpfr.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

template <class F> struct fmt;
template <> struct fmt<double> { using bits = std::uint64_t; static constexpr int prec {53}; static constexpr int emax {1024}; static constexpr int emin {-1073}; };
template <> struct fmt<float> { using bits = std::uint32_t; static constexpr int prec {24}; static constexpr int emax {128}; static constexpr int emin {-148}; };

template <class F> F from_bits(typename fmt<F>::bits b) { F f; std::memcpy(&f, &b, sizeof(F)); return f; }
template <class F> typename fmt<F>::bits to_bits(F f) { typename fmt<F>::bits b; std::memcpy(&b, &f, sizeof(F)); return b; }

using mp_fn = int (*)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);

// true when the correctly rounded result of fn(x) in format F is finite
template <class F>
bool correct_finite(mp_fn fn, const F x)
{
    mpfr_set_emax(fmt<F>::emax);
    mpfr_set_emin(fmt<F>::emin);
    mpfr_t a, r;
    mpfr_init2(a, 64);
    mpfr_init2(r, fmt<F>::prec);
    mpfr_set_d(a, static_cast<double>(x), MPFR_RNDN);
    mpfr_clear_flags();
    fn(r, a, MPFR_RNDN);
    const bool finite {mpfr_number_p(r) != 0};
    mpfr_clear(a);
    mpfr_clear(r);
    return finite;
}

template <class F, class Std>
void unary(const char* name, mp_fn fn, Std&& stdfn, const F lo, const F hi)
{
    // lo: finite result, hi: overflow. Bisect on the bit patterns (positive values: monotone).
    auto a {to_bits(lo)};
    auto b {to_bits(hi)};
    while (b - a > 1)
    {
        const auto m {a + (b - a) / 2};
        if (correct_finite<F>(fn, from_bits<F>(m))) { a = m; } else { b = m; }
    }
    int diffs {};
    for (int k {-2000}; k <= 2000; ++k)
    {
        const F x {from_bits<F>(a + static_cast<typename fmt<F>::bits>(k))};
        volatile F vx {x};
        const F r {stdfn(vx)};
        const bool rt_finite {std::isfinite(r)};
        const bool ok_finite {correct_finite<F>(fn, x)};
        if (rt_finite != ok_finite)
        {
            ++diffs;
            std::printf("  %s%s(%a): runtime %a, correctly rounded result is %s (frontier%+d ulp)\n", name, sizeof(F) == 4 ? "f" : "",
                        static_cast<double>(x), static_cast<double>(r), ok_finite ? "finite" : "infinite", k);
        }
    }
    std::printf("%s%s: frontier x=%a, differences within 2000 ulps: %d\n", name, sizeof(F) == 4 ? "f" : "", static_cast<double>(from_bits<F>(a)), diffs);
}

int main()
{
    unary<double>("exp", mpfr_exp, [](double x) { return std::exp(x); }, 700.0, 720.0);
    unary<double>("exp2", mpfr_exp2, [](double x) { return std::exp2(x); }, 1000.0, 1100.0);
    unary<double>("expm1", mpfr_expm1, [](double x) { return std::expm1(x); }, 700.0, 720.0);
    unary<double>("sinh", mpfr_sinh, [](double x) { return std::sinh(x); }, 700.0, 720.0);
    unary<double>("cosh", mpfr_cosh, [](double x) { return std::cosh(x); }, 700.0, 720.0);
    unary<double>("tgamma", mpfr_gamma, [](double x) { return std::tgamma(x); }, 170.0, 173.0);
    unary<float>("exp", mpfr_exp, [](float x) { return std::exp(x); }, 80.0f, 90.0f);
    unary<float>("exp2", mpfr_exp2, [](float x) { return std::exp2(x); }, 120.0f, 130.0f);
    unary<float>("expm1", mpfr_expm1, [](float x) { return std::expm1(x); }, 80.0f, 90.0f);
    unary<float>("sinh", mpfr_sinh, [](float x) { return std::sinh(x); }, 80.0f, 95.0f);
    unary<float>("cosh", mpfr_cosh, [](float x) { return std::cosh(x); }, 80.0f, 95.0f);
    unary<float>("tgamma", mpfr_gamma, [](float x) { return std::tgamma(x); }, 30.0f, 40.0f);
    return 0;
}
