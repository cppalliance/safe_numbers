// L07-F2 H9: unqualified calls of the cmath wrappers are ambiguous or a hard error next to "using namespace std"
// or after <math.h>, although the same calls compile without them.
#include <math.h>
#include <stdlib.h>
#include <cmath>
#include <cstdlib>
#include <boost/safe_numbers/cmath.hpp>
#include <complex>
#include <valarray>
#include <cstdio>

using namespace std;
using namespace boost::safe_numbers;

template <class T, class U>
int run()
{
    const T a {U {0.5}};
    const T b {U {2}};
    U s {};
    const auto add {[&](const T v) { s += static_cast<U>(v); }};
    add(sin(a)); add(cos(a)); add(tan(a)); add(asin(a)); add(acos(a)); add(atan(a)); add(atan2(a, b));
    add(sinh(a)); add(cosh(a)); add(tanh(a)); add(asinh(a)); add(acosh(b)); add(atanh(a));
    add(exp(a)); add(exp2(a)); add(expm1(a)); add(log(a)); add(log2(a)); add(log10(a)); add(log1p(a)); add(logb(a));
    add(sqrt(a)); add(cbrt(a)); add(pow(a, b)); add(hypot(a, b));
    add(erf(a)); add(erfc(a)); add(tgamma(a)); add(lgamma(a));
    add(floor(a)); add(ceil(a)); add(trunc(a)); add(round(a)); add(nearbyint(a)); add(rint(a));
    add(abs(a)); add(fabs(a));
    add(fmod(a, b)); add(remainder(a, b)); add(fdim(a, b)); add(fmin(a, b)); add(fmax(a, b)); add(copysign(a, b));
    add(nextafter(a, b)); add(fma(a, b, a)); add(ldexp(a, 2)); add(scalbn(a, 2)); add(scalbln(a, 2L));
    int n {};
    n += isnan(a) + isinf(a) + isfinite(a) + isnormal(a) + signbit(a) + fpclassify(a);
    n += isgreater(a, b) + isgreaterequal(a, b) + isless(a, b) + islessequal(a, b) + islessgreater(a, b) + isunordered(a, b);
    n += static_cast<int>(static_cast<std::int64_t>(lround(a) + llround(a) + lrint(a) + llrint(a)));
    n += static_cast<int>(static_cast<std::int32_t>(ilogb(a)));
    return n + static_cast<int>(s);
}

int main()
{
    printf("%d\n", run<f32, float>() + run<f64, double>() + run<sat_f32, float>() + run<sat_f64, double>());
    return 0;
}
