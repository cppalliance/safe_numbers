// bounded_float: construction, arithmetic, compound assignment, comparison and conversion against
// a bit-level range oracle and the bare operation; numeric_limits and hash of the float types.
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/edge_values.hpp"
#include "oracle/float_oracle.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;
namespace fp = sn::fp;

static long long cases {0};
static int violations {0};

#define FAIL(...) do { if (++violations <= 60) { std::printf("VIOLATION: " __VA_ARGS__); std::printf("\n"); } } while (0)

enum class out { value, overflow, underflow, domain, other };
static const char* nm(out o)
{
    switch (o) { case out::value: return "value"; case out::overflow: return "overflow_error"; case out::underflow: return "underflow_error"; case out::domain: return "domain_error"; default: return "other"; }
}

template <class F, class Call>
std::pair<out, F> observe(Call c)
{
    try { return {out::value, static_cast<F>(c())}; }
    catch (const std::overflow_error&) { return {out::overflow, F {}}; }
    catch (const std::underflow_error&) { return {out::underflow, F {}}; }
    catch (const std::domain_error&) { return {out::domain, F {}}; }
    catch (...) { return {out::other, F {}}; }
}

// total order key on bit patterns (non-NaN), with -0 == +0 handled by the caller
template <class F>
bool in_range(const F v, const F lo, const F hi)
{
    using U = fp::bits_t<F>;
    if (fp::is_nan<F>(std::bit_cast<U>(v))) { return false; }
    const auto key {[](const F x) -> long double { return static_cast<long double>(x); }};  // exact on this host for float/double compare
    (void)key;
    // compare through integers: sign-magnitude to two's complement style key; zeros equal
    const auto k {[](const F x) {
        const U b {std::bit_cast<U>(x)};
        const U s {U {1} << (sizeof(U) * 8 - 1)};
        const U mag {static_cast<U>(b & ~s)};
        // signed key: negative values map to -mag, positive to +mag; both zeros to 0
        return (b & s) != 0 ? -static_cast<__int128>(mag) : static_cast<__int128>(mag);
    }};
    return k(v) >= k(lo) && k(v) <= k(hi);
}

template <class F>
std::vector<F> values(const F lo, const F hi, const std::size_t nrandom)
{
    using U = fp::bits_t<F>;
    std::vector<F> v;
    for (const auto b : sn::edges::float_edges<F>) { v.push_back(std::bit_cast<F>(b)); }
    for (const F x : {lo, hi})
    {
        v.push_back(x);
        v.push_back(std::nextafter(x, std::numeric_limits<F>::infinity()));
        v.push_back(std::nextafter(x, -std::numeric_limits<F>::infinity()));
        v.push_back(-x);
        v.push_back(x / 2);
        v.push_back(x / 3);
        v.push_back(x * F {0.75});
    }
    for (const double d : {0.0, -0.0, 0.5, -0.5, 0.25, 0.1, 0.3, 1.0, -1.0, 2.0, 3.0, 1e-3, 1e3, 1e-30, 1e30})
    {
        v.push_back(static_cast<F>(d));
    }
    std::mt19937_64 g {42};
    for (std::size_t i {0}; i < nrandom; ++i)
    {
        v.push_back(std::bit_cast<F>(static_cast<U>(g())));
    }
    std::uniform_real_distribution<double> d {0.0, 1.0};
    for (std::size_t i {0}; i < nrandom; ++i)
    {
        const double t {d(g)};
        const F x {static_cast<F>(static_cast<double>(lo) * (1.0 - t) + static_cast<double>(hi) * t)};
        v.push_back(x);
    }
    return v;
}

template <auto Min, auto Max>
void run(const char* name, const std::size_t nrandom)
{
    using B = bounded_float<Min, Max>;
    using S = typename B::basis_type;
    using F = typename S::basis_type;
    using U = fp::bits_t<F>;
    const F lo {Min};
    const F hi {Max};
    const auto vals {values<F>(lo, hi, nrandom)};

    std::vector<F> dom;
    for (const F x : vals)
    {
        ++cases;
        const F xo {sn::opaque(x)};
        const bool ok {in_range(x, lo, hi)};
        const auto [o1, v1] {observe<F>([&] { return B {S {xo}}; })};
        const auto [o2, v2] {observe<F>([&] { return B {xo}; })};
        const out want {ok ? out::value : out::domain};
        if (o1 != want || o2 != want) { FAIL("%s ctor(%a): %s / %s, expected %s", name, static_cast<double>(x), nm(o1), nm(o2), nm(want)); continue; }
        if (ok)
        {
            if (std::bit_cast<U>(v1) != std::bit_cast<U>(x) || std::bit_cast<U>(v2) != std::bit_cast<U>(x)) { FAIL("%s ctor(%a) stored %a", name, static_cast<double>(x), static_cast<double>(v1)); }
            dom.push_back(x);
            // conversions out
            const B b {S {xo}};
            const F back {static_cast<F>(b)};
            const F viaS {static_cast<F>(b.to_basis())};
            if (std::bit_cast<U>(back) != std::bit_cast<U>(x) || std::bit_cast<U>(viaS) != std::bit_cast<U>(x)) { FAIL("%s conversion of %a gives %a", name, static_cast<double>(x), static_cast<double>(back)); }
            if constexpr (sizeof(F) == 4)
            {
                const double w {static_cast<double>(b)};
                if (std::bit_cast<std::uint64_t>(w) != std::bit_cast<std::uint64_t>(static_cast<double>(x))) { FAIL("%s widening of %a gives %a", name, static_cast<double>(x), w); }
            }
            else
            {
                const float nar {static_cast<float>(sn::opaque(x))};
                const auto [oc, vc] {observe<float>([&] { return static_cast<float>(b); })};
                const bool becomes_inf {std::isinf(nar) && !std::isinf(x)};
                if (becomes_inf ? oc != out::overflow : (oc != out::value || std::bit_cast<std::uint32_t>(vc) != std::bit_cast<std::uint32_t>(nar)))
                {
                    FAIL("%s narrowing of %a: %s %a, bare gives %a", name, x, nm(oc), static_cast<double>(vc), static_cast<double>(nar));
                }
            }
        }
    }

    // arithmetic on every pair of domain values (capped)
    const std::size_t cap {dom.size() > 420 ? 420 : dom.size()};
    for (std::size_t i {0}; i < cap; ++i)
    {
        for (std::size_t j {0}; j < cap; ++j)
        {
            const F x {dom[i]};
            const F y {dom[j]};
            const B a {S {sn::opaque(x)}};
            const B b {S {sn::opaque(y)}};
            for (const auto op : {fp::fop::add, fp::fop::sub, fp::fop::mul, fp::fop::div})
            {
                ++cases;
                const auto e {fp::evaluate<F>(op, std::bit_cast<U>(x), std::bit_cast<U>(y))};
                const F r {e.r};
                const U rbits {fp::bits_of(r)};
                out want {out::value};
                switch (e.cat)
                {
                    case fp::category::no_error: want = in_range(r, lo, hi) ? out::value : out::domain; break;
                    case fp::category::overflow: want = out::overflow; break;
                    case fp::category::underflow: want = out::underflow; break;
                    default: want = out::domain; break;
                }
                const auto [o, v] {observe<F>([&] { return op == fp::fop::add ? a + b : op == fp::fop::sub ? a - b : op == fp::fop::mul ? a * b : a / b; })};
                if (o != want || (o == out::value && std::bit_cast<U>(v) != rbits))
                {
                    FAIL("%s %a %s %a: %s %a, expected %s %a", name, static_cast<double>(x), fp::to_string(op), static_cast<double>(y), nm(o), static_cast<double>(v), nm(want), static_cast<double>(r));
                }
                // compound form: same outcome, and the left operand is unchanged when it throws
                B c {a};
                const auto [o2, v2] {observe<F>([&] { switch (op) { case fp::fop::add: c += b; break; case fp::fop::sub: c -= b; break; case fp::fop::mul: c *= b; break; default: c /= b; break; } return c; })};
                const F after {static_cast<F>(c)};
                if (o2 != want || (o2 == out::value && std::bit_cast<U>(v2) != rbits) || (o2 != out::value && std::bit_cast<U>(after) != std::bit_cast<U>(x)))
                {
                    FAIL("%s compound %a %s= %a: %s, left operand now %a", name, static_cast<double>(x), fp::to_string(op), static_cast<double>(y), nm(o2), static_cast<double>(after));
                }
            }
            // comparisons
            ++cases;
            const bool eq {a == b}, lt {a < b}, le {a <= b}, gt {a > b}, ge {a >= b}, ne {a != b};
            const auto o3 {a <=> b};
            const bool beq {x == y}, blt {x < y}, bgt {x > y};
            if (eq != beq || ne != !beq || lt != blt || gt != bgt || le != (blt || beq) || ge != (bgt || beq) ||
                o3 != (blt ? std::partial_ordering::less : bgt ? std::partial_ordering::greater : std::partial_ordering::equivalent))
            {
                FAIL("%s compare %a ? %a", name, static_cast<double>(x), static_cast<double>(y));
            }
        }
    }

    // numeric_limits
    using L = std::numeric_limits<B>;
    if (std::bit_cast<U>(static_cast<F>(L::min())) != std::bit_cast<U>(lo) || std::bit_cast<U>(static_cast<F>(L::max())) != std::bit_cast<U>(hi) ||
        std::bit_cast<U>(static_cast<F>(L::lowest())) != std::bit_cast<U>(lo))
    {
        FAIL("%s numeric_limits min/max/lowest", name);
    }
    std::printf("%s: %zu values in domain of %zu, cases so far %lld, violations %d\n", name, dom.size(), vals.size(), cases, violations);
}

template <class T>
void limits_and_hash(const char* name)
{
    using F = typename T::basis_type;
    using U = fp::bits_t<F>;
    using L = std::numeric_limits<T>;
    using R = std::numeric_limits<F>;
    static_assert(L::is_specialized == R::is_specialized && L::is_signed == R::is_signed && L::is_integer == R::is_integer && L::is_exact == R::is_exact);
    static_assert(L::has_infinity == R::has_infinity && L::has_quiet_NaN == R::has_quiet_NaN && L::has_signaling_NaN == R::has_signaling_NaN);
    static_assert(L::round_style == R::round_style && L::is_iec559 == R::is_iec559 && L::is_bounded == R::is_bounded && L::is_modulo == R::is_modulo);
    static_assert(L::digits == R::digits && L::digits10 == R::digits10 && L::max_digits10 == R::max_digits10 && L::radix == R::radix);
    static_assert(L::min_exponent == R::min_exponent && L::min_exponent10 == R::min_exponent10 && L::max_exponent == R::max_exponent && L::max_exponent10 == R::max_exponent10);
    static_assert(L::traps == R::traps && L::tinyness_before == R::tinyness_before);
    const auto same {[&](const T a, const F b, const char* what) {
        ++cases;
        if (std::bit_cast<U>(static_cast<F>(a)) != std::bit_cast<U>(b)) { FAIL("%s numeric_limits::%s differs: %a vs %a", name, what, static_cast<double>(static_cast<F>(a)), static_cast<double>(b)); }
    }};
    same(L::min(), R::min(), "min"); same(L::max(), R::max(), "max"); same(L::lowest(), R::lowest(), "lowest");
    same(L::epsilon(), R::epsilon(), "epsilon"); same(L::round_error(), R::round_error(), "round_error");
    same(L::infinity(), R::infinity(), "infinity"); same(L::quiet_NaN(), R::quiet_NaN(), "quiet_NaN");
    same(L::signaling_NaN(), R::signaling_NaN(), "signaling_NaN"); same(L::denorm_min(), R::denorm_min(), "denorm_min");
    for (const auto b : sn::edges::float_edges<F>)
    {
        ++cases;
        const F x {std::bit_cast<F>(b)};
        if (std::hash<T> {}(T {sn::opaque(x)}) != std::hash<F> {}(sn::opaque(x))) { FAIL("%s hash of bits 0x%llx", name, static_cast<unsigned long long>(b)); }
    }
    if (std::hash<T> {}(T {sn::opaque(F {0})}) != std::hash<T> {}(T {sn::opaque(-F {0})})) { FAIL("%s hash(+0) != hash(-0) although they compare equal", name); }
}

int main(int argc, char** argv)
{
    const std::size_t n {argc > 1 ? std::stoul(argv[1]) : 300};
    limits_and_hash<f32>("f32");
    limits_and_hash<f64>("f64");
    limits_and_hash<sat_f32>("sat_f32");
    limits_and_hash<sat_f64>("sat_f64");
    limits_and_hash<basic_f32<sn::recording_handler>>("h_f32");
    limits_and_hash<basic_f64<sn::recording_handler>>("h_f64");
    run<-1.0f, 1.0f>("bf<-1f,1f>", n);
    run<0.0f, 1.0f>("bf<0f,1f>", n);
    run<0.5f, 100.0f>("bf<.5f,100f>", n);
    run<-0.0f, 1.0f>("bf<-0f,1f>", n);
    run<-10.0f, -0.0f>("bf<-10f,-0f>", n);
    run<1e-40f, 1.0f>("bf<1e-40f,1f>", n);
    run<std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max()>("bf<lowest,max>f", n);
    run<-1.0, 1.0>("bf<-1,1>", n);
    run<0.0, 1e300>("bf<0,1e300>", n);
    run<-1e-320, 1e-320>("bf<-1e-320,1e-320>", n);
    run<std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max()>("bf<lowest,max>d", n);
    run<1.0, 0x1.0000000000001p0>("bf<1,1+ulp>", n);
    std::printf("cases %lld violations %d\n", cases, violations);
    return violations == 0 ? 0 : 1;
}
