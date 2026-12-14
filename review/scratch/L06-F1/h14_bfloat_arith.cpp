// H14: bounded_float arithmetic on a wider value set than the L06-F3 sweep. Oracle: bare IEEE operation
// (sn::fp::evaluate), C.FLOAT.CLASSIFY.1 category, then the range test.
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/float_oracle.hpp"
#include "oracle/opaque.hpp"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <typeinfo>
#include <vector>

using namespace boost::safe_numbers;
namespace fp = sn::fp;

static long cases {}, failures {};

template <class F>
static std::vector<F> values(const F lo, const F hi)
{
    std::vector<F> v;
    const F inf {std::numeric_limits<F>::infinity()};
    const F base[] {F(0), F(1), F(2), F(0.5), F(0.1), F(0.25), F(1.5), F(3), F(10), F(1e-3), F(1e10), F(1e30), F(0.3), F(0.7),
                    std::numeric_limits<F>::min(), std::numeric_limits<F>::denorm_min(), std::numeric_limits<F>::max(),
                    std::numeric_limits<F>::epsilon(), inf, std::sqrt(std::numeric_limits<F>::max()), std::sqrt(std::numeric_limits<F>::min()),
                    std::numeric_limits<F>::max() / 2, lo, hi, (lo + hi) / 2, hi - lo, std::sqrt(std::fabs(hi)), std::sqrt(std::fabs(lo)), hi / 2, lo / 2};
    for (const F b : base)
    {
        if (b != b) { continue; }
        for (const F s : {F(1), F(-1)})
        {
            const F x {s * b};
            for (const F c : {x, std::nextafter(x, inf), std::nextafter(x, -inf)})
            {
                if (c >= lo && c <= hi) { v.push_back(c); }
            }
        }
    }
    return v;
}

template <class T>
static void sweep()
{
    using U = typename T::basis_type::basis_type;
    const U lo {static_cast<U>(std::numeric_limits<T>::min())}, hi {static_cast<U>(std::numeric_limits<T>::max())};
    const std::vector<U> vals {values<U>(lo, hi)};
    for (const U a : vals)
    {
        for (const U b : vals)
        {
            const T x {sn::opaque(T {a})}, y {sn::opaque(T {b})};
            for (const fp::fop o : {fp::fop::add, fp::fop::sub, fp::fop::mul, fp::fop::div})
            {
                for (int compound {}; compound < 2; ++compound)
                {
                    ++cases;
                    const auto e {fp::evaluate<U>(o, fp::bits_of(a), fp::bits_of(b))};
                    std::string want {};
                    if (e.cat != fp::category::no_error) { want = fp::expected_exception(e.cat); }
                    else if (!(e.r >= lo && e.r <= hi)) { want = "std::domain_error"; }
                    std::string got {};
                    U r {};
                    T z {x};
                    try
                    {
                        if (compound)
                        {
                            switch (o) { case fp::fop::add: z += y; break; case fp::fop::sub: z -= y; break; case fp::fop::mul: z *= y; break; default: z /= y; break; }
                            r = static_cast<U>(z);
                        }
                        else
                        {
                            switch (o) { case fp::fop::add: r = static_cast<U>(x + y); break; case fp::fop::sub: r = static_cast<U>(x - y); break; case fp::fop::mul: r = static_cast<U>(x * y); break; default: r = static_cast<U>(x / y); break; }
                        }
                    }
                    catch (const std::overflow_error&) { got = "std::overflow_error"; }
                    catch (const std::underflow_error&) { got = "std::underflow_error"; }
                    catch (const std::domain_error&) { got = "std::domain_error"; }
                    bool ok {got == want};
                    if (ok && want.empty()) { ok = std::memcmp(&r, &e.r, sizeof(U)) == 0; }
                    if (ok && !want.empty() && compound) { const U now {static_cast<U>(z)}; ok = std::memcmp(&now, &a, sizeof(U)) == 0; }
                    if (!ok)
                    {
                        ++failures;
                        if (failures < 30) { std::printf("VIOLATION: %s: %a %s %a%s: got %s %a, want %s %a\n", typeid(T).name(), static_cast<double>(a), fp::to_string(o), static_cast<double>(b), compound ? " (compound)" : "", got.c_str(), static_cast<double>(r), want.c_str(), static_cast<double>(e.r)); }
                    }
                }
            }
        }
    }
}

template <class... Ts>
static void all() { (sweep<Ts>(), ...); }

int main()
{
    constexpr double dinf {std::numeric_limits<double>::infinity()};
    constexpr float finf {std::numeric_limits<float>::infinity()};
    all<bounded_float<0.0, 1.0>, bounded_float<-1.0, 1.0>, bounded_float<0.0, 0.1>, bounded_float<0.1, 0.3>, bounded_float<-0.0, 1.0>,
        bounded_float<-DBL_MAX, DBL_MAX>, bounded_float<-dinf, dinf>, bounded_float<0.0, dinf>, bounded_float<-dinf, 0.0>, bounded_float<1e30, 1e300>,
        bounded_float<-1e-320, 1e-320>, bounded_float<0.0, 16777217.0>, bounded_float<-3.5e38, 3.5e38>, bounded_float<1.0, 2.0>, bounded_float<-2.5, -0.5>,
        bounded_float<0.0f, 1.0f>, bounded_float<-1.0f, 1.0f>, bounded_float<0.0f, 0.1f>, bounded_float<0.1f, 0.3f>, bounded_float<-0.0f, 1.0f>,
        bounded_float<-FLT_MAX, FLT_MAX>, bounded_float<-finf, finf>, bounded_float<0.0f, finf>, bounded_float<1e30f, 3e38f>,
        bounded_float<-1e-40f, 1e-40f>, bounded_float<0.0f, 16777216.0f>, bounded_float<1.0f, 2.0f>, bounded_float<-2.5f, -0.5f>>();
    std::printf("cases=%ld failures=%ld\n", cases, failures);
    return failures ? 1 : 0;
}
