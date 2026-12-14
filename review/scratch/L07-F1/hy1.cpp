// hypot(max, y) near the overflow frontier: runtime libm vs the exact answer (cpp_int).
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/opaque.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

using big = boost::multiprecision::cpp_int;

template <class F>
big to_big(const F x)   // integer-valued, positive
{
    const double d {static_cast<double>(x)};
    const auto bits {std::bit_cast<std::uint64_t>(d)};
    const int e {static_cast<int>((bits >> 52) & 0x7ff) - 1075};
    big m {(bits & ((1ULL << 52) - 1)) | (1ULL << 52)};
    return e >= 0 ? big {m << e} : big {m >> -e};
}

template <class F, class U>
void run(const char* name, const int emax, const int prec)
{
    const F mx {std::numeric_limits<F>::max()};
    const big M {(big {1} << emax) - (big {1} << (emax - prec - 1))};  // midpoint between max and 2^emax
    const big mxz {to_big(mx)};
    const big need {M * M - mxz * mxz};   // y^2 >= need  <=>  exact result >= midpoint (rounds to inf, tie goes to even = inf)
    // smallest F with y*y >= need: scan from sqrt estimate
    const big r {sqrt(need)};
    F y {static_cast<F>(r.convert_to<double>())};
    while (to_big(y) * to_big(y) >= need) { y = std::nextafter(y, F {0}); }
    while (to_big(y) * to_big(y) < need) { y = std::nextafter(y, mx); }
    const U yc {std::bit_cast<U>(y)};
    std::printf("%s: exact frontier y_c = %a (bits 0x%llx): hypot(max, y) is finite iff y < y_c\n", name, static_cast<double>(y), static_cast<unsigned long long>(yc));
    long long wrong_inf {0}, wrong_fin {0};
    long long first_wi {0}, first_wf {0};
    const long long span {4000000};
    for (long long k {-span}; k <= span; ++k)
    {
        const F yy {std::bit_cast<F>(static_cast<U>(yc + k))};
        const F h {std::hypot(sn::opaque(mx), sn::opaque(yy))};
        const bool fin {std::isfinite(h)};
        const bool want_fin {k < 0};
        if (fin && !want_fin) { if (wrong_fin++ == 0) { first_wf = k; } }
        if (!fin && want_fin) { if (wrong_inf++ == 0) { first_wi = k; } }
    }
    std::printf("%s: over y_c + [-%lld, %lld]: libm inf where exact is finite: %lld (first k=%lld); libm finite where exact is inf: %lld (first k=%lld)\n",
                name, span, span, wrong_inf, first_wi, wrong_fin, first_wf);
}

int main()
{
    run<double, std::uint64_t>("f64", 1024, 53);
    run<float, std::uint32_t>("f32", 128, 24);
    return 0;
}
