// Probe: which float expressions are constant expressions, and what they yield, vs runtime.
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace boost::safe_numbers;

struct fb_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};
struct kind_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind k, const T, const char*) const noexcept -> T
    {
        return static_cast<T>(101 + static_cast<int>(k));
    }
};
using fb64 = basic_f64<fb_handler>;
using k64 = basic_f64<kind_handler>;

constexpr double dmax {std::numeric_limits<double>::max()};
constexpr double dinf {std::numeric_limits<double>::infinity()};
constexpr double dnan {std::numeric_limits<double>::quiet_NaN()};
constexpr double dsnan {std::numeric_limits<double>::signaling_NaN()};
constexpr double dden {std::numeric_limits<double>::denorm_min()};

struct res
{
    bool is_const {false};
    std::uint64_t bits {0};
    bool flag {false};
};

template <class R>
constexpr res enc(const R& r)
{
    res x {};
    x.is_const = true;
    if constexpr (requires { r.second; })
    {
        x.bits = std::bit_cast<std::uint64_t>(static_cast<double>(r.first));
        x.flag = r.second;
    }
    else if constexpr (std::is_same_v<R, bool>)
    {
        x.bits = r ? 1 : 0;
    }
    else
    {
        x.bits = std::bit_cast<std::uint64_t>(static_cast<double>(r));
    }
    return x;
}

template <auto F>
constexpr res ct()
{
    if constexpr (sn::constant_evaluable<F>)
    {
        constexpr res r {enc(F())};
        return r;
    }
    else
    {
        return res {};
    }
}

template <class F>
void rt(const char* name, const res c, F f)
{
    char buf[128];
    try
    {
        const res r {enc(f())};
        std::snprintf(buf, sizeof(buf), "value 0x%016llx flag=%d", static_cast<unsigned long long>(r.bits), r.flag ? 1 : 0);
    }
    catch (const std::overflow_error& e)
    {
        std::snprintf(buf, sizeof(buf), "overflow_error");
    }
    catch (const std::underflow_error& e)
    {
        std::snprintf(buf, sizeof(buf), "underflow_error");
    }
    catch (const std::domain_error& e)
    {
        std::snprintf(buf, sizeof(buf), "domain_error");
    }
    if (c.is_const)
    {
        std::printf("%-52s CT: value 0x%016llx flag=%d | RT: %s\n", name, static_cast<unsigned long long>(c.bits), c.flag ? 1 : 0, buf);
    }
    else
    {
        std::printf("%-52s CT: not constant | RT: %s\n", name, buf);
    }
}

#define P2(NAME, T, A, B, EXPR)                                                                                        \
    {                                                                                                                  \
        constexpr res c {ct<[] { const T a {A}; const T b {B}; return EXPR; }>()};                                     \
        rt(NAME, c, [] { const T a {sn::opaque(A)}; const T b {sn::opaque(B)}; return EXPR; });                        \
    }

int main()
{
    P2("f64 max+max", f64, dmax, dmax, a + b)
    P2("sat_f64 max+max", sat_f64, dmax, dmax, a + b)
    P2("overflowing_add(f64 max,max)", f64, dmax, dmax, overflowing_add(a, b))
    P2("fb64 max+max", fb64, dmax, dmax, a + b)
    P2("k64 max+max", k64, dmax, dmax, a + b)
    P2("sat_f64 max*2", sat_f64, dmax, 2.0, a * b)
    P2("overflowing_mul(f64 max,2)", f64, dmax, 2.0, overflowing_mul(a, b))
    P2("k64 max*-2", k64, dmax, -2.0, a * b)
    P2("sat_f64 1/0", sat_f64, 1.0, 0.0, a / b)
    P2("overflowing_div(f64 1,0)", f64, 1.0, 0.0, overflowing_div(a, b))
    P2("k64 1/0", k64, 1.0, 0.0, a / b)
    P2("k64 0/0", k64, 0.0, 0.0, a / b)
    P2("sat_f64 0/0", sat_f64, 0.0, 0.0, a / b)
    P2("sat_f64 inf+1", sat_f64, dinf, 1.0, a + b)
    P2("overflowing_add(f64 inf,1)", f64, dinf, 1.0, overflowing_add(a, b))
    P2("k64 inf+1", k64, dinf, 1.0, a + b)
    P2("k64 inf-inf", k64, dinf, dinf, a - b)
    P2("sat_f64 inf-inf", sat_f64, dinf, dinf, a - b)
    P2("k64 inf*0", k64, dinf, 0.0, a * b)
    P2("sat_f64 nan+1", sat_f64, dnan, 1.0, a + b)
    P2("overflowing_add(f64 nan,1)", f64, dnan, 1.0, overflowing_add(a, b))
    P2("k64 nan+1", k64, dnan, 1.0, a + b)
    P2("k64 snan+1", k64, dsnan, 1.0, a + b)
    P2("k64 1+snan", k64, 1.0, dsnan, a + b)
    P2("fb64 snan+1", fb64, dsnan, 1.0, a + b)
    P2("sat_f64 snan+1", sat_f64, dsnan, 1.0, a + b)
    P2("k64 snan*inf", k64, dsnan, dinf, a * b)
    P2("k64 inf/inf", k64, dinf, dinf, a / b)
    P2("k64 inf/0", k64, dinf, 0.0, a / b)
    P2("k64 1/den", k64, 1.0, dden, a / b)
    P2("k64 max/den", k64, dmax, dden, a / b)
    P2("f64 den*den", f64, dden, dden, a * b)
    P2("f64 den/2", f64, dden, 2.0, a / b)
    P2("f64 nan==nan", f64, dnan, dnan, a == b)
    P2("f64 nan<1", f64, dnan, 1.0, a < b)
    P2("f64 snan==snan", f64, dsnan, dsnan, a == b)
    P2("f64 +0==-0", f64, 0.0, -0.0, a == b)
    P2("f64 1+2", f64, 1.0, 2.0, a + b)
    return 0;
}
