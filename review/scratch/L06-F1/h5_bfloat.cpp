// H5: bounded_float conversions and value channels.
// known = double basis -> float basis (L06-F3-04); anything else is fresh.
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/functional.hpp>
#include "oracle/opaque.hpp"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <format>
#include <limits>
#include <sstream>
#include <string>
#include <typeinfo>
#include <vector>

using namespace boost::safe_numbers;

static long cases {}, known {}, fresh {};

template <class F>
static std::vector<F> values()
{
    std::vector<F> v;
    const F base[] {F(0), F(1), F(2), F(0.5), F(0.1), F(0.25), F(1.5), F(3), F(10), F(100), F(1e-3), F(1e10), F(1e30),
                    std::numeric_limits<F>::min(), std::numeric_limits<F>::denorm_min(), std::numeric_limits<F>::max(),
                    std::numeric_limits<F>::epsilon(), std::numeric_limits<F>::infinity(), F(0.1f), F(16777217.0), F(3.4028234663852886e38),
                    F(3.4028235677973366e38), F(1e-46), F(1.401298464324817e-45), F(0.30000000000000004), F(0.3f), F(0.7f), F(0.7)};
    for (const F b : base)
    {
        for (const F s : {F(1), F(-1)})
        {
            const F x {s * b};
            v.push_back(x);
            v.push_back(std::nextafter(x, std::numeric_limits<F>::infinity()));
            v.push_back(std::nextafter(x, -std::numeric_limits<F>::infinity()));
        }
    }
    return v;
}

template <class F>
static std::string show(const F x)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%a", static_cast<double>(x));
    return buf;
}

template <class F>
static bool same(const F a, const F b) { return std::memcmp(&a, &b, sizeof(F)) == 0; }

template <class From, class To>
static void pair()
{
    using FU = typename From::basis_type::basis_type;
    using TU = typename To::basis_type::basis_type;
    const FU flo {static_cast<FU>(std::numeric_limits<From>::min())}, fhi {static_cast<FU>(std::numeric_limits<From>::max())};
    const TU tlo {static_cast<TU>(std::numeric_limits<To>::min())}, thi {static_cast<TU>(std::numeric_limits<To>::max())};
    const bool narrowing {sizeof(TU) < sizeof(FU)};
    for (const FU z : values<FU>())
    {
        if (!(z >= flo && z <= fhi)) { continue; }
        ++cases;
        const From x {sn::opaque(From {z})};
        // expectation in extended precision: the source value itself against the target bounds
        const long double zl {z};
        const bool in {zl >= static_cast<long double>(tlo) && zl <= static_cast<long double>(thi)};
        const TU conv {static_cast<TU>(z)};
        const bool exact {static_cast<long double>(conv) == zl};
        std::string got;
        try
        {
            const To y {static_cast<To>(x)};
            const TU r {static_cast<TU>(y)};
            if (in && same(r, conv) && (exact || narrowing)) { continue; }
            got = "value " + show(r);
        }
        catch (const std::domain_error&)
        {
            if (!in) { continue; }
            got = "std::domain_error";
        }
        catch (const std::overflow_error&)
        {
            if (narrowing && std::isinf(conv) && !std::isinf(z)) { continue; }
            got = "std::overflow_error";
        }
        catch (const std::exception& e) { got = std::string {"other: "} + e.what(); }
        if (narrowing) { ++known; }
        else
        {
            ++fresh;
            if (fresh < 30) { std::printf("VIOLATION: %s -> %s value %s: got %s, want %s\n", typeid(From).name(), typeid(To).name(), show(z).c_str(), got.c_str(), in ? "same value" : "std::domain_error"); }
        }
    }
}

template <class T>
static void channels()
{
    using U = typename T::basis_type::basis_type;
    const U lo {static_cast<U>(std::numeric_limits<T>::min())}, hi {static_cast<U>(std::numeric_limits<T>::max())};
    for (const U z : values<U>())
    {
        if (!(z >= lo && z <= hi)) { continue; }
        ++cases;
        const T x {sn::opaque(T {z})};
        const auto bad {[&](const char* what, const std::string& got, const std::string& want)
        {
            ++fresh;
            if (fresh < 30) { std::printf("VIOLATION: %s %s value %s got [%s] want [%s]\n", typeid(T).name(), what, show(z).c_str(), got.c_str(), want.c_str()); }
        }};
        if (!same(static_cast<U>(x), z)) { bad("identity", show(static_cast<U>(x)), show(z)); }
        if (!same(static_cast<U>(x.to_basis()), z)) { bad("to_basis", "", ""); }
        // to double is exact, to float is the rounded value
        if (!same(static_cast<double>(x), static_cast<double>(z))) { bad("to double", show(static_cast<double>(x)), show(static_cast<double>(z))); }
        {
            const float f {static_cast<float>(z)};
            std::string got;
            bool ok {};
            try { const float r {static_cast<float>(x)}; ok = same(r, f) && !(std::isinf(f) && !std::isinf(z)); got = show(r); }
            catch (const std::overflow_error&) { ok = std::isinf(f) && !std::isinf(z); got = "overflow_error"; }
            if (!ok) { bad("to float", got, show(f)); }
        }
        // text
        char buf[128];
        const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), x)};
        char ref[128];
        const auto rr {boost::charconv::to_chars(ref, ref + sizeof(ref), z)};
        if (std::string {buf, r.ptr} != std::string {ref, rr.ptr}) { bad("to_chars", std::string {buf, r.ptr}, std::string {ref, rr.ptr}); }
        if (!std::isinf(z))
        {
            T y {lo};
            const auto fr {boost::charconv::from_chars(buf, r.ptr, y)};
            if (fr.ec != std::errc {} || !same(static_cast<U>(y), z)) { bad("from_chars round trip", show(static_cast<U>(y)), show(z)); }
        }
        std::ostringstream os, os2;
        os << std::setprecision(17) << x;
        os2 << std::setprecision(17) << z;
        if (os.str() != os2.str()) { bad("operator<<", os.str(), os2.str()); }
        if (std::format("{}", x) != std::format("{}", z)) { bad("std::format", std::format("{}", x), std::format("{}", z)); }
        if (std::format("{:.3e}", x) != std::format("{:.3e}", z)) { bad("std::format e", std::format("{:.3e}", x), std::format("{:.3e}", z)); }
        if (std::hash<T> {}(x) != std::hash<U> {}(z)) { bad("std::hash", "", ""); }
    }
}

template <class... Ts>
struct list {};
template <class From, class... Ts>
static void row(list<Ts...>) { (pair<From, Ts>(), ...); }
template <class... Ts>
static void matrix(list<Ts...> l) { (row<Ts>(l), ...); (channels<Ts>(), ...); }

int main()
{
    constexpr double dinf {std::numeric_limits<double>::infinity()};
    constexpr float finf {std::numeric_limits<float>::infinity()};
    matrix(list<
        bounded_float<0.0, 1.0>, bounded_float<-1.0, 1.0>, bounded_float<0.0, 0.1>, bounded_float<0.1, 0.3>, bounded_float<-0.0, 1.0>,
        bounded_float<-DBL_MAX, DBL_MAX>, bounded_float<-dinf, dinf>, bounded_float<0.0, dinf>, bounded_float<1e30, 1e300>,
        bounded_float<-1e-320, 1e-320>, bounded_float<0.0, 16777217.0>, bounded_float<-3.5e38, 3.5e38>,
        bounded_float<0.0f, 1.0f>, bounded_float<-1.0f, 1.0f>, bounded_float<0.0f, 0.1f>, bounded_float<0.1f, 0.3f>, bounded_float<-0.0f, 1.0f>,
        bounded_float<-FLT_MAX, FLT_MAX>, bounded_float<-finf, finf>, bounded_float<0.0f, finf>, bounded_float<1e30f, 3e38f>,
        bounded_float<-1e-40f, 1e-40f>, bounded_float<0.0f, 16777216.0f>>{});
    std::printf("cases=%ld known(L06-F3-04, double basis to float basis)=%ld fresh=%ld\n", cases, known, fresh);
    return fresh ? 1 : 0;
}
