// Finds, at runtime, the largest argument with a finite libm result for functions that overflow,
// and prints the neighbours as hex-float literals for the constant-evaluation probe.
#include <bit>
#include <cmath>
#include <cstdint>
#include <type_traits>
#include <cstdio>
#include <limits>
#include "oracle/opaque.hpp"

template <class F, class Fn>
F threshold(Fn fn, const F lo_v, const F hi_v)
{
    // fn(lo) finite, fn(hi) not finite; bisect on the bit patterns of positive values
    using U = std::conditional_t<std::is_same_v<F, float>, std::uint32_t, std::uint64_t>;
    U lo {std::bit_cast<U>(lo_v)};
    U hi {std::bit_cast<U>(hi_v)};
    while (hi - lo > 1)
    {
        const U mid {static_cast<U>(lo + (hi - lo) / 2)};
        if (std::isfinite(fn(sn::opaque(std::bit_cast<F>(mid)))))
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }
    return std::bit_cast<F>(lo);
}

template <class F>
void emit(const char* name, const F t)
{
    F x {t};
    for (int i {0}; i < 3; ++i)
    {
        x = std::nextafter(x, -std::numeric_limits<F>::infinity());
    }
    std::printf("// %s threshold %a\n", name, static_cast<double>(t));
    for (int i {0}; i < 7; ++i)
    {
        std::printf("F(%a),\n", static_cast<double>(x));
        x = std::nextafter(x, std::numeric_limits<F>::infinity());
    }
}

template <class F>
void all()
{
    emit<F>("exp", threshold<F>([](F x) { return std::exp(x); }, F(1), F(2000)));
    emit<F>("exp2", threshold<F>([](F x) { return std::exp2(x); }, F(1), F(2000)));
    emit<F>("expm1", threshold<F>([](F x) { return std::expm1(x); }, F(1), F(2000)));
    emit<F>("sinh", threshold<F>([](F x) { return std::sinh(x); }, F(1), F(2000)));
    emit<F>("cosh", threshold<F>([](F x) { return std::cosh(x); }, F(1), F(2000)));
    emit<F>("tgamma", threshold<F>([](F x) { return std::tgamma(x); }, F(2), F(500)));
    emit<F>("lgamma", threshold<F>([](F x) { return std::lgamma(x); }, F(2), std::numeric_limits<F>::max()));
    emit<F>("-sinh", -threshold<F>([](F x) { return std::sinh(-x); }, F(1), F(2000)));
    emit<F>("hypot(x,x)", threshold<F>([](F x) { return std::hypot(x, x); }, F(1), std::numeric_limits<F>::max()));
    emit<F>("pow(x,2)", threshold<F>([](F x) { return std::pow(x, F(2)); }, F(1), std::numeric_limits<F>::max()));
    emit<F>("pow(x,3)", threshold<F>([](F x) { return std::pow(x, F(3)); }, F(1), std::numeric_limits<F>::max()));
    emit<F>("pow(10,x)", threshold<F>([](F x) { return std::pow(F(10), x); }, F(1), F(5000)));
    emit<F>("pow(3,x)", threshold<F>([](F x) { return std::pow(F(3), x); }, F(1), F(5000)));
    emit<F>("pow(x,1.5)", threshold<F>([](F x) { return std::pow(x, F(1.5)); }, F(1), std::numeric_limits<F>::max()));
}

int main(int argc, char**)
{
    if (argc > 1)
    {
        all<float>();
    }
    else
    {
        all<double>();
    }
    return 0;
}
