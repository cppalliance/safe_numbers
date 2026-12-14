// L07-F2 H4b: FE_INVALID raised by the classification and comparison predicates for quiet NaN arguments.
// One noinline function per predicate; operands arrive as runtime arguments.
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/opaque.hpp"
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

#define UNARY(name)                                                                  \
    template <class T> [[gnu::noinline]] int lib_##name(const T x) { return static_cast<int>(name(x)); } \
    template <class F> [[gnu::noinline]] int std_##name(const F x) { return static_cast<int>(std::name(x)); }
#define BINARY(name)                                                                 \
    template <class T> [[gnu::noinline]] int lib_##name(const T x, const T y) { return static_cast<int>(name(x, y)); } \
    template <class F> [[gnu::noinline]] int std_##name(const F x, const F y) { return static_cast<int>(std::name(x, y)); }

UNARY(isnan) UNARY(isinf) UNARY(isfinite) UNARY(isnormal) UNARY(signbit) UNARY(fpclassify)
BINARY(isgreater) BINARY(isgreaterequal) BINARY(isless) BINARY(islessequal) BINARY(islessgreater) BINARY(isunordered)

static int g_diff {};

template <class L, class S>
void cmp(const char* name, const char* args, L&& lib, S&& bare)
{
    std::feclearexcept(FE_ALL_EXCEPT);
    const int r1 {lib()};
    const int f1 {std::fetestexcept(FE_INVALID) != 0};
    std::feclearexcept(FE_ALL_EXCEPT);
    const int r2 {bare()};
    const int f2 {std::fetestexcept(FE_INVALID) != 0};
    if (f1 != f2 || r1 != r2)
    {
        ++g_diff;
        std::printf("DIFF: %s%s: library returns %d FE_INVALID=%d; std:: returns %d FE_INVALID=%d\n", name, args, r1, f1, r2, f2);
    }
}

template <class F, class T>
void run(const char* tn)
{
    std::printf("-- %s\n", tn);
    const F q {sn::opaque(std::numeric_limits<F>::quiet_NaN())};
    const F nq {sn::opaque(-std::numeric_limits<F>::quiet_NaN())};
    const F one {sn::opaque(F {1})};
    const F inf {sn::opaque(std::numeric_limits<F>::infinity())};
    const F vals[] {q, nq, one, inf};
    const char* names[] {"qNaN", "-qNaN", "1", "inf"};
    char buf[64];
    for (int i {}; i < 4; ++i)
    {
        const F x {vals[i]};
        const T tx {x};
        std::snprintf(buf, sizeof(buf), "(%s)", names[i]);
        cmp("isnan", buf, [&] { return lib_isnan(tx); }, [&] { return std_isnan(x); });
        cmp("isinf", buf, [&] { return lib_isinf(tx); }, [&] { return std_isinf(x); });
        cmp("isfinite", buf, [&] { return lib_isfinite(tx); }, [&] { return std_isfinite(x); });
        cmp("isnormal", buf, [&] { return lib_isnormal(tx); }, [&] { return std_isnormal(x); });
        cmp("signbit", buf, [&] { return lib_signbit(tx); }, [&] { return std_signbit(x); });
        cmp("fpclassify", buf, [&] { return lib_fpclassify(tx); }, [&] { return std_fpclassify(x); });
        for (int j {}; j < 4; ++j)
        {
            const F y {vals[j]};
            const T ty {y};
            std::snprintf(buf, sizeof(buf), "(%s, %s)", names[i], names[j]);
            cmp("isgreater", buf, [&] { return lib_isgreater(tx, ty); }, [&] { return std_isgreater(x, y); });
            cmp("isgreaterequal", buf, [&] { return lib_isgreaterequal(tx, ty); }, [&] { return std_isgreaterequal(x, y); });
            cmp("isless", buf, [&] { return lib_isless(tx, ty); }, [&] { return std_isless(x, y); });
            cmp("islessequal", buf, [&] { return lib_islessequal(tx, ty); }, [&] { return std_islessequal(x, y); });
            cmp("islessgreater", buf, [&] { return lib_islessgreater(tx, ty); }, [&] { return std_islessgreater(x, y); });
            cmp("isunordered", buf, [&] { return lib_isunordered(tx, ty); }, [&] { return std_isunordered(x, y); });
        }
    }
}

int main()
{
    run<float, f32>("f32");
    run<double, f64>("f64");
    std::printf("diffs=%d\n", g_diff);
    return 0;
}
