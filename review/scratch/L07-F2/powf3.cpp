#include <mpfr.h>
#include <cmath>
#include <cstdio>
int main()
{
    const float xs[] {0x1.04c354p+0f, 0x1.04d6d8p+0f, 0x1.08c4fep+0f, 0x1.0bc9a2p+0f, 0x1.18a02ap+0f, 0x1.0006eap+0f};
    const float ys[] {0x1.2ccde2p+12f, 0x1.281beap+12f, 0x1.4943bep+11f, 0x1.ecb888p+10f, 0x1.e30202p+9f, 0x1.9aa72cp+19f};
    for (int i {}; i < 6; ++i)
    {
        volatile float x {xs[i]};
        volatile float y {ys[i]};
        const float r {std::pow(static_cast<float>(x), static_cast<float>(y))};
        mpfr_t a, b, e, mid, rel;
        mpfr_init2(a, 64); mpfr_init2(b, 64); mpfr_init2(e, 300); mpfr_init2(mid, 300); mpfr_init2(rel, 300);
        mpfr_set_d(a, static_cast<double>(x), MPFR_RNDN);
        mpfr_set_d(b, static_cast<double>(y), MPFR_RNDN);
        mpfr_pow(e, a, b, MPFR_RNDN);
        mpfr_set_d(mid, 0x1.ffffffp+127, MPFR_RNDN);
        mpfr_sub(rel, e, mid, MPFR_RNDN);
        mpfr_div_2si(rel, rel, 104, MPFR_RNDN);
        mpfr_printf("powf(%a, %a) = %a; exact = %.20Ra; exact - midpoint = %.4Re ulp\n", static_cast<double>(x), static_cast<double>(y),
                    static_cast<double>(r), e, rel);
    }
}
