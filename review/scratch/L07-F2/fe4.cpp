// L07-F2 H4c: any floating-point status flag raised by a cmath value wrapper that the std:: twin does not raise
// (finite results only; a non-finite result throws). Also the nearbyint promise (cmath.adoc:170).
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/opaque.hpp"
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
constexpr int all_flags {FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW | FE_INEXACT};
static long g_cases {};
static long g_diff {};

#define U1(fn) \
    template <class T, class F> [[gnu::noinline]] void u_##fn(const F x) \
    { \
        std::feclearexcept(FE_ALL_EXCEPT); \
        volatile F s {std::fn(x)}; \
        const int fs {std::fetestexcept(all_flags)}; \
        const F sv {s}; \
        if (!std::isfinite(sv)) { return; } \
        std::feclearexcept(FE_ALL_EXCEPT); \
        int fl {-1}; \
        try { volatile F l {static_cast<F>(fn(T {x}))}; fl = std::fetestexcept(all_flags); (void)l; } catch (...) { } \
        ++g_cases; \
        if (fl != -1 && (fl & ~fs) != 0) { ++g_diff; if (g_diff <= 30) { std::printf("DIFF: %s(%a): library flags 0x%x, std flags 0x%x\n", #fn, static_cast<double>(x), fl, fs); } } \
    }
#define U2(fn) \
    template <class T, class F> [[gnu::noinline]] void b_##fn(const F x, const F y) \
    { \
        std::feclearexcept(FE_ALL_EXCEPT); \
        volatile F s {std::fn(x, y)}; \
        const int fs {std::fetestexcept(all_flags)}; \
        const F sv {s}; \
        if (!std::isfinite(sv)) { return; } \
        std::feclearexcept(FE_ALL_EXCEPT); \
        int fl {-1}; \
        try { volatile F l {static_cast<F>(fn(T {x}, T {y}))}; fl = std::fetestexcept(all_flags); (void)l; } catch (...) { } \
        ++g_cases; \
        if (fl != -1 && (fl & ~fs) != 0) { ++g_diff; if (g_diff <= 30) { std::printf("DIFF: %s(%a, %a): library flags 0x%x, std flags 0x%x\n", #fn, static_cast<double>(x), static_cast<double>(y), fl, fs); } } \
    }

#define UNARY_LIST(X) X(sin) X(cos) X(tan) X(asin) X(acos) X(atan) X(sinh) X(cosh) X(tanh) X(asinh) X(acosh) X(atanh) X(exp) X(exp2) \
    X(expm1) X(log) X(log2) X(log10) X(log1p) X(logb) X(sqrt) X(cbrt) X(erf) X(erfc) X(tgamma) X(lgamma) X(floor) X(ceil) X(trunc) \
    X(round) X(nearbyint) X(rint) X(abs) X(fabs)
#define BINARY_LIST(X) X(atan2) X(pow) X(hypot) X(fmod) X(remainder) X(fdim) X(fmin) X(fmax) X(copysign) X(nextafter)

UNARY_LIST(U1)
BINARY_LIST(U2)

template <class T, class F>
void run()
{
    const F q {std::numeric_limits<F>::quiet_NaN()};
    const F vals[] {F {0}, -F {0}, F {0.5}, F {-0.5}, F {1}, F {-1}, F {2.5}, F {-2.5}, F {3}, F {1e10}, F {-1e10}, F {1e-10},
                    std::numeric_limits<F>::min(), std::numeric_limits<F>::denorm_min(), std::numeric_limits<F>::max(),
                    std::numeric_limits<F>::lowest(), std::numeric_limits<F>::epsilon(), F {100.25}, F {0.99999},
                    std::numeric_limits<F>::infinity(), -std::numeric_limits<F>::infinity(), q};
    for (const F x : vals)
    {
        const F ox {sn::opaque(x)};
#define CALL1(fn) u_##fn<T, F>(ox);
        UNARY_LIST(CALL1)
        for (const F y : vals)
        {
            const F oy {sn::opaque(y)};
#define CALL2(fn) b_##fn<T, F>(ox, oy);
            BINARY_LIST(CALL2)
        }
    }
}

int main()
{
    run<f32, float>();
    run<f64, double>();
    std::printf("fe4: cases=%ld diffs=%ld\n", g_cases, g_diff);
    return 0;
}
