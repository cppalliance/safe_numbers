// cmath wrapper differential against std:: on runtime operands (C.CMATH.VALUE.1/2, TYPES.2).
#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/floats.hpp>
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;

static long long cases {0};
static int violations {0};

template <class F> using U = std::conditional_t<sizeof(F) == 4, std::uint32_t, std::uint64_t>;

enum class out { value, overflow, underflow, domain, other };

template <class F>
struct obs
{
    out o;
    F v;
};

template <class F>
out expect_of(const F r)
{
    const auto b {std::bit_cast<U<F>>(r)};
    const U<F> expmask {sizeof(F) == 4 ? static_cast<U<F>>(0x7f800000U) : static_cast<U<F>>(0x7ff0000000000000ULL)};
    const U<F> fracmask {sizeof(F) == 4 ? static_cast<U<F>>(0x007fffffU) : static_cast<U<F>>(0x000fffffffffffffULL)};
    if ((b & expmask) != expmask) { return out::value; }
    if ((b & fracmask) != 0) { return out::domain; }
    return (b >> (sizeof(F) * 8 - 1)) != 0 ? out::underflow : out::overflow;
}

template <class F, class Call>
obs<F> observe(Call c)
{
    try
    {
        return {out::value, static_cast<F>(c())};
    }
    catch (const std::overflow_error&) { return {out::overflow, F {}}; }
    catch (const std::underflow_error&) { return {out::underflow, F {}}; }
    catch (const std::domain_error&) { return {out::domain, F {}}; }
    catch (...) { return {out::other, F {}}; }
}

static const char* nm(out o)
{
    switch (o) { case out::value: return "value"; case out::overflow: return "overflow_error"; case out::underflow: return "underflow_error"; case out::domain: return "domain_error"; default: return "other"; }
}

template <class F>
void judge(const char* fn, const char* ty, const F ref, const obs<F> got, const double a, const double b, const double c)
{
    ++cases;
    const auto e {expect_of(ref)};
    bool bad {e != got.o};
    if (!bad && e == out::value)
    {
        bad = std::bit_cast<U<F>>(ref) != std::bit_cast<U<F>>(got.v);
    }
    if (bad)
    {
        if (++violations <= 60)
        {
            std::printf("VIOLATION: %s<%s>(%a, %a, %a): std gives %a (%s), wrapper %s %a\n", fn, ty, a, b, c,
                        static_cast<double>(ref), nm(e), nm(got.o), static_cast<double>(got.v));
        }
    }
}

template <class F>
std::vector<F> inputs(const std::size_t nrandom, const unsigned seed)
{
    std::vector<F> v;
    for (const auto b : sn::edges::float_edges<F>) { v.push_back(std::bit_cast<F>(b)); }
    for (const double d : {0.5, -0.5, 1.5, -1.5, 2.5, -2.5, 3.0, -3.0, 0.75, 10.0, 100.0, 170.0, 171.7, 172.0, 34.0, 35.1, 88.7, 88.8, 89.0, 709.7, 709.8, 710.0, -745.0, -746.0, -103.0, -104.0, 1e-5, 1e5, 3.141592653589793, 1.5707963267948966, -1.0000001, 1.0000001, 0.9999999, 1e10, 1e19, 1e-20, 127.5, 128.0, 1023.5, 1024.0, -1074.5, -149.5, 4503599627370496.5, 9007199254740993.0, -0.1, 0.1})
    {
        v.push_back(static_cast<F>(d));
    }
    std::mt19937_64 g {seed};
    for (std::size_t i {0}; i < nrandom; ++i)
    {
        v.push_back(std::bit_cast<F>(static_cast<U<F>>(g())));
    }
    // moderate magnitudes, where most functions return finite values
    std::uniform_real_distribution<double> d {-800.0, 800.0};
    for (std::size_t i {0}; i < nrandom; ++i)
    {
        v.push_back(static_cast<F>(d(g)));
    }
    return v;
}

#define UNARY(fn) \
    for (const auto x : un) { const auto xo {sn::opaque(x)}; \
        judge<F>(#fn, ty, std::fn(xo), observe<F>([&] { return fn(T {xo}); }), xo, 0, 0); }

#define BINARY(fn) \
    for (const auto x : bi) { for (const auto y : bi) { const auto xo {sn::opaque(x)}; const auto yo {sn::opaque(y)}; \
        judge<F>(#fn, ty, std::fn(xo, yo), observe<F>([&] { return fn(T {xo}, T {yo}); }), xo, yo, 0); } }

template <class T>
void run(const char* ty, const std::size_t nu, const std::size_t nb)
{
    using F = typename T::basis_type;
    const auto un {inputs<F>(nu, 11)};
    const auto bi {inputs<F>(nb, 23)};

    UNARY(sin) UNARY(cos) UNARY(tan) UNARY(asin) UNARY(acos) UNARY(atan)
    UNARY(sinh) UNARY(cosh) UNARY(tanh) UNARY(asinh) UNARY(acosh) UNARY(atanh)
    UNARY(exp) UNARY(exp2) UNARY(expm1) UNARY(log) UNARY(log2) UNARY(log10) UNARY(log1p) UNARY(logb)
    UNARY(sqrt) UNARY(cbrt) UNARY(erf) UNARY(erfc) UNARY(tgamma) UNARY(lgamma)
    UNARY(floor) UNARY(ceil) UNARY(trunc) UNARY(round) UNARY(nearbyint) UNARY(rint) UNARY(abs) UNARY(fabs)

    BINARY(atan2) BINARY(pow) BINARY(hypot) BINARY(fmod) BINARY(remainder) BINARY(fdim) BINARY(fmin) BINARY(fmax)
    BINARY(copysign) BINARY(nextafter)

    const int exps[] {0, 1, -1, 2, 52, -52, 127, 128, -126, -149, -150, 1023, 1024, 1074, -1074, -1075, 2000, -2000, 2147483647, -2147483647 - 1};
    for (const auto x : un)
    {
        for (const auto e : exps)
        {
            const auto xo {sn::opaque(x)};
            const auto eo {sn::opaque(e)};
            judge<F>("ldexp", ty, std::ldexp(xo, eo), observe<F>([&] { return ldexp(T {xo}, eo); }), xo, eo, 0);
            judge<F>("scalbn", ty, std::scalbn(xo, eo), observe<F>([&] { return scalbn(T {xo}, eo); }), xo, eo, 0);
            const long lo {eo};
            judge<F>("scalbln", ty, std::scalbln(xo, lo), observe<F>([&] { return scalbln(T {xo}, lo); }), xo, eo, 0);
        }
    }
    const auto tri {inputs<F>(0, 5)};
    for (const auto x : tri) { for (const auto y : tri) { for (const auto z : tri)
    {
        const auto xo {sn::opaque(x)}; const auto yo {sn::opaque(y)}; const auto zo {sn::opaque(z)};
        judge<F>("fma", ty, std::fma(xo, yo, zo), observe<F>([&] { return fma(T {xo}, T {yo}, T {zo}); }), xo, yo, zo);
    } } }
}

int main(int argc, char** argv)
{
    const std::size_t nu {argc > 1 ? std::stoul(argv[1]) : 3000};
    const std::size_t nb {argc > 2 ? std::stoul(argv[2]) : 60};
    run<f32>("f32", nu, nb);
    run<f64>("f64", nu, nb);
    run<sat_f32>("sat_f32", nu / 10, nb / 4);
    run<sat_f64>("sat_f64", nu / 10, nb / 4);
    run<basic_f32<sn::recording_handler>>("h_f32", nu / 10, nb / 4);
    run<basic_f64<sn::recording_handler>>("h_f64", nu / 10, nb / 4);
    std::printf("cases %lld violations %d handler calls %d\n", cases, violations, sn::record().calls);
    return violations == 0 ? 0 : 1;
}
