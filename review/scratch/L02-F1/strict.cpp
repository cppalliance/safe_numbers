// L02-F1: the strict forms of the 128-bit types on error inputs must exit(EXIT_FAILURE) and print
// nothing (C.POLICY.STRICT.1). A returned value would be a silent wrong result.

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/opaque.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using so::op;

namespace
{

int g_cases {0};
int g_violations {0};

template <class F>
void must_exit(const char* what, const big& a, const big& b, F&& f)
{
    ++g_cases;
    const auto r {sn::run_in_child(f)};
    if (r.how != sn::child_end::exited || r.code != EXIT_FAILURE || !r.out.empty())
    {
        ++g_violations;
        std::printf("VIOLATION: %s a=%s b=%s: expected exit(EXIT_FAILURE) with no output; observed %s out=\"%s\"\n",
                    what, a.str().c_str(), b.str().c_str(), r.describe().c_str(), r.out.c_str());
    }
}

template <class X, class T>
void binary(const char* tn, const big& a, const big& b)
{
    constexpr auto t {so::int_type_of<T>()};
    const auto xa {sn::opaque(so::from_z<X>(a))};
    const auto xb {sn::opaque(so::from_z<X>(b))};
    const auto ta {sn::opaque(so::from_z<T>(a))};
    const auto tb {sn::opaque(so::from_z<T>(b))};
    const std::string n {tn};
    if (so::exact(op::add, t, a, b).e != so::err::none)
    {
        must_exit((n + " strict +").c_str(), a, b, [&] { const auto r {xa + xb}; std::printf("%d", r == xa ? 1 : 2); });
        must_exit((n + " strict_add").c_str(), a, b, [&] { const auto r {strict_add(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
        must_exit((n + " strict +=").c_str(), a, b, [&] { auto y {xa}; y += xb; std::printf("%d", y == xa ? 1 : 2); });
    }
    if (so::exact(op::sub, t, a, b).e != so::err::none)
    {
        must_exit((n + " strict -").c_str(), a, b, [&] { const auto r {xa - xb}; std::printf("%d", r == xa ? 1 : 2); });
        must_exit((n + " strict_sub").c_str(), a, b, [&] { const auto r {strict_sub(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
    }
    if (so::exact(op::mul, t, a, b).e != so::err::none)
    {
        must_exit((n + " strict *").c_str(), a, b, [&] { const auto r {xa * xb}; std::printf("%d", r == xa ? 1 : 2); });
        must_exit((n + " strict_mul").c_str(), a, b, [&] { const auto r {strict_mul(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
        must_exit((n + " mul<strict>").c_str(), a, b, [&] { const auto r {mul<overflow_policy::strict>(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
    }
    if (so::exact(op::div, t, a, b).e != so::err::none)
    {
        must_exit((n + " strict /").c_str(), a, b, [&] { const auto r {xa / xb}; std::printf("%d", r == xa ? 1 : 2); });
        must_exit((n + " strict_div").c_str(), a, b, [&] { const auto r {strict_div(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
        must_exit((n + " strict %").c_str(), a, b, [&] { const auto r {xa % xb}; std::printf("%d", r == xa ? 1 : 2); });
        must_exit((n + " strict_mod").c_str(), a, b, [&] { const auto r {strict_mod(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
    }
    if constexpr (!t.is_signed)
    {
        if (so::exact(op::shl, t, a, b).e != so::err::none)
        {
            must_exit((n + " strict <<").c_str(), a, b, [&] { const auto r {xa << xb}; std::printf("%d", r == xa ? 1 : 2); });
            must_exit((n + " strict_shl").c_str(), a, b, [&] { const auto r {strict_shl(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
        }
        if (so::exact(op::shr, t, a, b).e != so::err::none)
        {
            must_exit((n + " strict >>").c_str(), a, b, [&] { const auto r {xa >> xb}; std::printf("%d", r == xa ? 1 : 2); });
            must_exit((n + " strict_shr").c_str(), a, b, [&] { const auto r {strict_shr(ta, tb)}; std::printf("%d", r == ta ? 1 : 2); });
        }
    }
}

} // namespace

int main()
{
    const big one {1};
    const big umax {(one << 128) - 1};
    const big imax {(one << 127) - 1};
    const big imin {-(one << 127)};
    const std::vector<big> uv {big {0}, big {1}, big {2}, big {127}, big {128}, big {(one << 64) - 1}, big {one << 64},
                               big {(one << 64) + 1}, big {one << 127}, big {umax - 1}, big {umax}, big {one << 100}};
    for (const auto& a : uv)
    {
        for (const auto& b : uv)
        {
            binary<strict_u128, u128>("u128", a, b);
        }
    }
    const std::vector<big> iv {big {0}, big {1}, big {-1}, big {2}, big {-2}, big {(one << 64)}, big {-(one << 64)},
                               big {(one << 63)}, big {-(one << 63)}, big {imax}, big {imax - 1}, big {imin}, big {imin + 1},
                               big {(one << 126)}, big {-(one << 126)}};
    for (const auto& a : iv)
    {
        for (const auto& b : iv)
        {
            binary<strict_i128, i128>("i128", a, b);
        }
    }
    // Unary forms at the extremes.
    must_exit("strict_u128 ++ at MAX", umax, 0, [&] { auto y {sn::opaque(so::from_z<strict_u128>(umax))}; ++y; std::printf("x"); });
    must_exit("strict_u128 ++(int) at MAX", umax, 0, [&] { auto y {sn::opaque(so::from_z<strict_u128>(umax))}; y++; std::printf("x"); });
    must_exit("strict_u128 -- at 0", 0, 0, [&] { auto y {sn::opaque(so::from_z<strict_u128>(big {0}))}; --y; std::printf("x"); });
    must_exit("strict_u128 --(int) at 0", 0, 0, [&] { auto y {sn::opaque(so::from_z<strict_u128>(big {0}))}; y--; std::printf("x"); });
    must_exit("strict_i128 ++ at MAX", imax, 0, [&] { auto y {sn::opaque(so::from_z<strict_i128>(imax))}; ++y; std::printf("x"); });
    must_exit("strict_i128 ++(int) at MAX", imax, 0, [&] { auto y {sn::opaque(so::from_z<strict_i128>(imax))}; y++; std::printf("x"); });
    must_exit("strict_i128 -- at MIN", imin, 0, [&] { auto y {sn::opaque(so::from_z<strict_i128>(imin))}; --y; std::printf("x"); });
    must_exit("strict_i128 --(int) at MIN", imin, 0, [&] { auto y {sn::opaque(so::from_z<strict_i128>(imin))}; y--; std::printf("x"); });
    must_exit("strict_i128 unary minus at MIN", imin, 0, [&] { const auto y {sn::opaque(so::from_z<strict_i128>(imin))}; const auto z {-y}; std::printf("%d", z == y ? 1 : 2); });
    std::printf("strict: cases=%d violations=%d\n", g_cases, g_violations);
    return g_violations != 0 ? 1 : 0;
}
