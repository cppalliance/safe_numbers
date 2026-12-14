// signaling NaN arguments: classification predicates vs std twins, FE_INVALID
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
using namespace boost::safe_numbers;
#define P(name) \
    [[gnu::noinline]] int lib_##name(const f64& x) { return static_cast<int>(name(x)); } \
    [[gnu::noinline]] int std_##name(const double& x) { return static_cast<int>(std::name(x)); }
P(isnan) P(isinf) P(isfinite) P(isnormal) P(signbit) P(fpclassify)
int main()
{
    const std::uint64_t bits {0x7ff0000000000001ULL};
    f64 s {};
    double d {};
    std::memcpy(&s, &bits, 8);
    std::memcpy(&d, &bits, 8);
#define T(name) { std::feclearexcept(FE_ALL_EXCEPT); const int a {lib_##name(s)}; const int fa {std::fetestexcept(FE_INVALID) != 0}; \
                  std::feclearexcept(FE_ALL_EXCEPT); const int b {std_##name(d)}; const int fb {std::fetestexcept(FE_INVALID) != 0}; \
                  std::printf("%-10s(sNaN): library %d FE_INVALID=%d; std %d FE_INVALID=%d\n", #name, a, fa, b, fb); }
    T(isnan) T(isinf) T(isfinite) T(isnormal) T(signbit) T(fpclassify)
    return 0;
}
