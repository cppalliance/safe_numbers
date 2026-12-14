#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/opaque.hpp"
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <limits>
using namespace boost::safe_numbers;

[[gnu::noinline]] bool lib_gt(const f64& a, const f64& b) { return isgreater(a, b); }
[[gnu::noinline]] bool lib_lt(const f64& a, const f64& b) { return isless(a, b); }
[[gnu::noinline]] bool lib_ge(const f64& a, const f64& b) { return isgreaterequal(a, b); }
[[gnu::noinline]] bool lib_le(const f64& a, const f64& b) { return islessequal(a, b); }
[[gnu::noinline]] bool lib_lg(const f64& a, const f64& b) { return islessgreater(a, b); }
[[gnu::noinline]] bool std_gt(const double& a, const double& b) { return std::isgreater(a, b); }
[[gnu::noinline]] bool lib_gt_v(f64 a, f64 b) { return isgreater(a, b); }
[[gnu::noinline]] int lib_sel(f64 a, f64 b) { return isgreater(a, b) ? 7 : 9; }
[[gnu::noinline]] int lib_clampish(f64 a, f64 b) { if (isless(a, b)) { return 1; } if (isgreater(a, b)) { return 2; } return 3; }

int main()
{
    const f64 q {sn::opaque(std::numeric_limits<double>::quiet_NaN())};
    const f64 one {sn::opaque(1.0)};
    const double dq {static_cast<double>(q)}, d1 {1.0};
#define T(expr) std::feclearexcept(FE_ALL_EXCEPT); { volatile int r = expr; (void)r; } std::printf("%-28s FE_INVALID=%d\n", #expr, std::fetestexcept(FE_INVALID) != 0);
    T(lib_gt(one, q)) T(lib_gt(q, one)) T(lib_gt(q, q))
    T(lib_lt(one, q)) T(lib_lt(q, one))
    T(lib_ge(one, q)) T(lib_ge(q, one))
    T(lib_le(one, q)) T(lib_le(q, one))
    T(lib_lg(one, q)) T(lib_lg(q, one))
    T(std_gt(d1, dq)) T(std_gt(dq, d1))
    T(lib_gt_v(one, q)) T(lib_gt_v(q, one))
    T(lib_sel(one, q)) T(lib_sel(q, one))
    T(lib_clampish(one, q)) T(lib_clampish(q, one))
    return 0;
}
