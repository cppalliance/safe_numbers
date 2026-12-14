#include <mpfr.h>
#include <cmath>
#include <cstdio>
#include <limits>
int main()
{
    volatile float x {0x1.04c354p+0f};
    volatile float y {0x1.2ccde2p+12f};
    const float r {std::pow(static_cast<float>(x), static_cast<float>(y))};
    const double rd {std::pow(static_cast<double>(x), static_cast<double>(y))};
    std::printf("powf(x, y) = %a\npow((double)x, (double)y) = %a\nFLT_MAX = %a\nmidpoint = %a\n", static_cast<double>(r), rd,
                static_cast<double>(std::numeric_limits<float>::max()), 0x1.ffffffp+127);
    mpfr_t a, b, e;
    mpfr_init2(a, 64); mpfr_init2(b, 64); mpfr_init2(e, 200);
    mpfr_set_d(a, static_cast<double>(x), MPFR_RNDN);
    mpfr_set_d(b, static_cast<double>(y), MPFR_RNDN);
    mpfr_pow(e, a, b, MPFR_RNDN);
    mpfr_printf("exact x^y = %.40Ra\n", e);
    mpfr_t mid; mpfr_init2(mid, 200);
    mpfr_set_d(mid, 0x1.ffffffp+127, MPFR_RNDN);
    mpfr_t rel; mpfr_init2(rel, 200);
    mpfr_sub(rel, mid, e, MPFR_RNDN);
    mpfr_div_2si(rel, rel, 104, MPFR_RNDN); // in ulps of the top binade (ulp = 2^104)
    mpfr_printf("midpoint - exact = %.6Re ulp\n", rel);
    return 0;
}
