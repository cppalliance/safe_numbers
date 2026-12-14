// Frontier values from frontier.cpp (MPFR): largest argument whose correctly rounded result is finite.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
template <class F, class B, class Fn>
void check(const char* name, const F frontier, Fn&& fn)
{
    B b; std::memcpy(&b, &frontier, sizeof(F));
    int diffs {};
    for (int k {-3000}; k <= 3000; ++k)
    {
        B bb {b + static_cast<B>(k)};
        F x; std::memcpy(&x, &bb, sizeof(F));
        volatile F vx {x};
        const F r {fn(vx)};
        const bool want_finite {k <= 0};
        if (std::isfinite(r) != want_finite)
        {
            ++diffs;
            if (diffs <= 4) { std::printf("  %s(%a) [frontier%+d ulp]: runtime %a, correctly rounded is %s\n", name, (double)x, k, (double)r, want_finite ? "finite" : "infinite"); }
        }
    }
    std::printf("%s: %d differences\n", name, diffs);
}
int main()
{
    check<double, std::uint64_t>("exp", 0x1.62e42fefa39efp+9, [](double x) { return std::exp(x); });
    check<double, std::uint64_t>("exp2", 0x1.fffffffffffffp+9, [](double x) { return std::exp2(x); });
    check<double, std::uint64_t>("expm1", 0x1.62e42fefa39efp+9, [](double x) { return std::expm1(x); });
    check<double, std::uint64_t>("sinh", 0x1.633ce8fb9f87dp+9, [](double x) { return std::sinh(x); });
    check<double, std::uint64_t>("cosh", 0x1.633ce8fb9f87dp+9, [](double x) { return std::cosh(x); });
    check<double, std::uint64_t>("tgamma", 0x1.573fae561f647p+7, [](double x) { return std::tgamma(x); });
    check<float, std::uint32_t>("expf", 0x1.62e42ep+6f, [](float x) { return std::exp(x); });
    check<float, std::uint32_t>("exp2f", 0x1.fffffep+6f, [](float x) { return std::exp2(x); });
    check<float, std::uint32_t>("expm1f", 0x1.62e42ep+6f, [](float x) { return std::expm1(x); });
    check<float, std::uint32_t>("sinhf", 0x1.65a9f8p+6f, [](float x) { return std::sinh(x); });
    check<float, std::uint32_t>("coshf", 0x1.65a9f8p+6f, [](float x) { return std::cosh(x); });
    check<float, std::uint32_t>("tgammaf", 0x1.18521ep+5f, [](float x) { return std::tgamma(x); });
}
