// H7: bounded_float invariants: never NaN, always inside [Min, Max]; arithmetic matches the native IEEE
// operation plus the documented classification; strong guarantee of compound assignment; conversions.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace boost::safe_numbers;

static long long g_cases {};
static long long g_bad {};

enum class kind { value, overflow, underflow, domain, none };
static const char* kname(kind k)
{
    switch (k)
    {
        case kind::value: return "value";
        case kind::overflow: return "overflow_error";
        case kind::underflow: return "underflow_error";
        case kind::domain: return "domain_error";
        default: return "other";
    }
}

template <class F>
struct outcome
{
    kind k {kind::none};
    F v {};
};

template <class F>
bool same_bits(const F a, const F b)
{
    return std::memcmp(&a, &b, sizeof(F)) == 0;
}

template <class F, class Fn>
outcome<F> observe(Fn&& fn)
{
    outcome<F> o {};
    try
    {
        o.v = fn();
        o.k = kind::value;
    }
    catch (const std::overflow_error&) { o.k = kind::overflow; }
    catch (const std::underflow_error&) { o.k = kind::underflow; }
    catch (const std::domain_error&) { o.k = kind::domain; }
    catch (...) { o.k = kind::none; }
    return o;
}

template <class F>
outcome<F> expect(const char op, const F a, const F b, const F lo, const F hi)
{
    volatile F va {a};
    volatile F vb {b};
    F r {};
    switch (op)
    {
        case '+': r = va + vb; break;
        case '-': r = va - vb; break;
        case '*': r = va * vb; break;
        default: r = va / vb; break;
    }
    if (std::isfinite(r))
    {
        if (r < lo || r > hi)
        {
            return {kind::domain, F {}};
        }
        return {kind::value, r};
    }
    if (std::isnan(r))
    {
        return {kind::domain, F {}};
    }
    if (op == '/' && b == F {0} && std::isfinite(a))
    {
        return {kind::domain, F {}};
    }
    // an infinite result: overflow or underflow first (C.FLOAT.THROW.1); it never reaches the range check
    return {r > 0 ? kind::overflow : kind::underflow, F {}};
}

template <class B, class F>
F raw(const B& b)
{
    return static_cast<F>(b);
}

template <class B, class F>
void sweep(const std::string& type, const F lo, const F hi)
{
    const F inf {std::numeric_limits<F>::infinity()};
    std::vector<F> cand {F {0}, -F {0}, std::numeric_limits<F>::denorm_min(), -std::numeric_limits<F>::denorm_min(),
                         (std::numeric_limits<F>::min)(), -(std::numeric_limits<F>::min)(), F {1}, F {-1}, F {0.5}, F {-0.5}, F {2}, F {3},
                         (std::numeric_limits<F>::max)(), std::numeric_limits<F>::lowest(), inf, -inf, lo, hi,
                         std::nextafter(lo, inf), std::nextafter(hi, -inf), std::nextafter(lo, -inf), std::nextafter(hi, inf),
                         std::sqrt((std::numeric_limits<F>::max)()), F {1e-30}, F {1e30}, F {0.1}, F {1} / F {3},
                         std::numeric_limits<F>::epsilon(), (std::numeric_limits<F>::max)() / 2};
    std::mt19937_64 gen {7};
    std::uniform_real_distribution<double> ud {-2.0, 2.0};
    for (int i {}; i < 40; ++i)
    {
        cand.push_back(static_cast<F>(ud(gen)));
    }

    // construction: NaNs must throw, out-of-range must throw
    for (const F nanv : {std::numeric_limits<F>::quiet_NaN(), -std::numeric_limits<F>::quiet_NaN(), std::numeric_limits<F>::signaling_NaN()})
    {
        ++g_cases;
        const auto o {observe<F>([&] { return raw<B, F>(B {sn::opaque(nanv)}); })};
        if (o.k != kind::domain)
        {
            ++g_bad;
            std::printf("VIOLATION: %s constructed from NaN: %s\n", type.c_str(), kname(o.k));
        }
    }

    std::vector<F> vals {};
    for (const F c : cand)
    {
        ++g_cases;
        const bool in_dom {c >= lo && c <= hi};
        const auto o {observe<F>([&] { return raw<B, F>(B {sn::opaque(c)}); })};
        if (in_dom ? !(o.k == kind::value && same_bits(o.v, c)) : o.k != kind::domain)
        {
            ++g_bad;
            std::printf("VIOLATION: %s constructed from %a (in domain %d): %s %a\n", type.c_str(), static_cast<double>(c), static_cast<int>(in_dom), kname(o.k), static_cast<double>(o.v));
        }
        if (in_dom)
        {
            vals.push_back(c);
        }
    }

    const auto before {g_bad};
    for (const F a : vals)
    {
        for (const F b : vals)
        {
            const B x {sn::opaque(a)};
            const B y {sn::opaque(b)};
            for (const char op : {'+', '-', '*', '/'})
            {
                ++g_cases;
                const auto e {expect<F>(op, a, b, lo, hi)};
                const auto o {observe<F>([&]
                {
                    switch (op)
                    {
                        case '+': return raw<B, F>(x + y);
                        case '-': return raw<B, F>(x - y);
                        case '*': return raw<B, F>(x * y);
                        default: return raw<B, F>(x / y);
                    }
                })};
                auto z {x};
                const auto oc {observe<F>([&]
                {
                    switch (op)
                    {
                        case '+': z += y; break;
                        case '-': z -= y; break;
                        case '*': z *= y; break;
                        default: z /= y; break;
                    }
                    return raw<B, F>(z);
                })};
                const F after {raw<B, F>(z)};
                const F want_after {e.k == kind::value ? e.v : a};
                const bool ok {e.k == o.k && (e.k != kind::value || same_bits(e.v, o.v)) && oc.k == e.k && same_bits(after, want_after) &&
                               !std::isnan(after) && after >= lo && after <= hi};
                if (!ok)
                {
                    ++g_bad;
                    if (g_bad - before <= 12)
                    {
                        std::printf("VIOLATION: %s: %a %c %a: expected %s %a; operator %s %a; compound %s, object after %a\n", type.c_str(),
                                    static_cast<double>(a), op, static_cast<double>(b), kname(e.k), static_cast<double>(e.v), kname(o.k),
                                    static_cast<double>(o.v), kname(oc.k), static_cast<double>(after));
                    }
                }
            }
        }
    }
    std::printf("%-44s values=%zu mismatches=%lld\n", type.c_str(), vals.size(), g_bad - before);
}

constexpr double dinf {std::numeric_limits<double>::infinity()};
constexpr float finf {std::numeric_limits<float>::infinity()};

int main()
{
    sweep<bounded_float<-1.0, 1.0>, double>("bounded_float<-1.0, 1.0>", -1.0, 1.0);
    sweep<bounded_float<0.0, 1.0>, double>("bounded_float<0.0, 1.0>", 0.0, 1.0);
    sweep<bounded_float<-0.0, 1.0>, double>("bounded_float<-0.0, 1.0>", -0.0, 1.0);
    sweep<bounded_float<0.0, dinf>, double>("bounded_float<0.0, inf>", 0.0, dinf);
    sweep<bounded_float<-dinf, dinf>, double>("bounded_float<-inf, inf>", -dinf, dinf);
    sweep<bounded_float<-dinf, 0.0>, double>("bounded_float<-inf, 0.0>", -dinf, 0.0);
    sweep<bounded_float<std::numeric_limits<double>::lowest(), (std::numeric_limits<double>::max)()>, double>("bounded_float<-DBL_MAX, DBL_MAX>", std::numeric_limits<double>::lowest(), (std::numeric_limits<double>::max)());
    sweep<bounded_float<(std::numeric_limits<double>::min)(), 2.0>, double>("bounded_float<DBL_MIN, 2.0>", (std::numeric_limits<double>::min)(), 2.0);
    sweep<bounded_float<-1.0f, 1.0f>, float>("bounded_float<-1.0f, 1.0f>", -1.0f, 1.0f);
    sweep<bounded_float<0.0f, finf>, float>("bounded_float<0.0f, inf>", 0.0f, finf);
    sweep<bounded_float<-finf, finf>, float>("bounded_float<-inf, inf> (float)", -finf, finf);
    sweep<bounded_float<1.0f, 2.0f>, float>("bounded_float<1.0f, 2.0f>", 1.0f, 2.0f);
    std::printf("cases=%lld bad=%lld\n", g_cases, g_bad);

    // conversions
    using src = bounded_float<0.0, 1e300>;
    using src2 = bounded_float<-1e300, 1e300>;
    const auto conv = [](const char* what, auto&& fn)
    {
        try
        {
            const double r {fn()};
            std::printf("%-70s -> %a (%g)\n", what, r, r);
        }
        catch (const std::exception& e)
        {
            std::printf("%-70s threw %s\n", what, e.what());
        }
    };
    conv("float(bounded_float<0,1e300>{1e200})", [] { return static_cast<double>(static_cast<float>(src {sn::opaque(1e200)})); });
    conv("bounded_float<0f,inf>(bounded_float<0,1e300>{1e200})", [] { return static_cast<double>(static_cast<float>(static_cast<bounded_float<0.0f, finf>>(src {sn::opaque(1e200)}))); });
    conv("bounded_float<0f,1f>(bounded_float<0,1e300>{1e200})", [] { return static_cast<double>(static_cast<float>(static_cast<bounded_float<0.0f, 1.0f>>(src {sn::opaque(1e200)}))); });
    conv("bounded_float<-inf,0f>(bounded_float<-1e300,1e300>{-1e200})", [] { return static_cast<double>(static_cast<float>(static_cast<bounded_float<-finf, 0.0f>>(src2 {sn::opaque(-1e200)}))); });
    conv("bounded_float<0f,1f>(bounded_float<0,1e300>{1e-200})", [] { return static_cast<double>(static_cast<float>(static_cast<bounded_float<0.0f, 1.0f>>(src {sn::opaque(1e-200)}))); });
    conv("bounded_float<0f,1f>(bounded_float<0,1e300>{0.1})", [] { return static_cast<double>(static_cast<float>(static_cast<bounded_float<0.0f, 1.0f>>(src {sn::opaque(0.1)}))); });
    conv("bounded_float<0,1>(bounded_float<0,1e300>{1.0000000000000002})", [] { return static_cast<double>(static_cast<bounded_float<0.0, 1.0>>(src {sn::opaque(1.0000000000000002)})); });
    conv("bounded_float<0f,1f>(bounded_float<0,1e300>{1.0000000000000002})", [] { return static_cast<double>(static_cast<float>(static_cast<bounded_float<0.0f, 1.0f>>(src {sn::opaque(1.0000000000000002)}))); });
    return g_bad != 0 ? 1 : 0;
}
