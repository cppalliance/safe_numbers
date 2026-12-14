// L07-F2 H4: do the never-throwing predicates raise FE_INVALID for a quiet NaN where the std:: twin does not?
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/opaque.hpp"
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

static int g_diff {};

template <class L, class S>
void cmp(const char* name, L&& lib, S&& bare)
{
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile auto r1 {lib()};
    const int f1 {std::fetestexcept(FE_INVALID)};
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile auto r2 {bare()};
    const int f2 {std::fetestexcept(FE_INVALID)};
    (void)r1; (void)r2;
    if (f1 != f2)
    {
        ++g_diff;
        std::printf("DIFF: %-28s library FE_INVALID=%d, std FE_INVALID=%d\n", name, f1 != 0, f2 != 0);
    }
}

template <class F, class T>
void run(const char* tn)
{
    std::printf("-- %s\n", tn);
    const F q {sn::opaque(std::numeric_limits<F>::quiet_NaN())};
    const F one {sn::opaque(F {1})};
    const T tq {q};
    const T t1 {one};
    cmp("isnan(qNaN)", [&] { return isnan(tq); }, [&] { return std::isnan(q); });
    cmp("isinf(qNaN)", [&] { return isinf(tq); }, [&] { return std::isinf(q); });
    cmp("isfinite(qNaN)", [&] { return isfinite(tq); }, [&] { return std::isfinite(q); });
    cmp("isnormal(qNaN)", [&] { return isnormal(tq); }, [&] { return std::isnormal(q); });
    cmp("signbit(qNaN)", [&] { return signbit(tq); }, [&] { return std::signbit(q); });
    cmp("fpclassify(qNaN)", [&] { return fpclassify(tq); }, [&] { return std::fpclassify(q); });
    cmp("isgreater(qNaN, 1)", [&] { return isgreater(tq, t1); }, [&] { return std::isgreater(q, one); });
    cmp("isgreater(1, qNaN)", [&] { return isgreater(t1, tq); }, [&] { return std::isgreater(one, q); });
    cmp("isgreaterequal(qNaN, 1)", [&] { return isgreaterequal(tq, t1); }, [&] { return std::isgreaterequal(q, one); });
    cmp("isless(qNaN, 1)", [&] { return isless(tq, t1); }, [&] { return std::isless(q, one); });
    cmp("isless(1, qNaN)", [&] { return isless(t1, tq); }, [&] { return std::isless(one, q); });
    cmp("islessequal(qNaN, 1)", [&] { return islessequal(tq, t1); }, [&] { return std::islessequal(q, one); });
    cmp("islessgreater(qNaN, 1)", [&] { return islessgreater(tq, t1); }, [&] { return std::islessgreater(q, one); });
    cmp("isunordered(qNaN, 1)", [&] { return isunordered(tq, t1); }, [&] { return std::isunordered(q, one); });
    cmp("operator==(qNaN, 1)", [&] { return tq == t1; }, [&] { return q == one; });
    cmp("operator<(qNaN, 1)", [&] { return tq < t1; }, [&] { return q < one; });
    cmp("operator<=>(qNaN, 1)", [&] { return (tq <=> t1) == std::partial_ordering::unordered; },
        [&] { return (q <=> one) == std::partial_ordering::unordered; });
    // value operations that the docs promise do not throw: is a flag raised that the bare op does not raise?
    cmp("overflowing_add(qNaN, 1)", [&] { return overflowing_add(tq, t1).second; }, [&] { volatile F s {q + one}; return s != s; });
    cmp("overflowing_mul(1, 1)", [&] { return overflowing_mul(t1, t1).second; }, [&] { volatile F s {one * one}; return s != s; });
    cmp("fmax(qNaN, 1)", [&] { return static_cast<F>(fmax(tq, t1)); }, [&] { return std::fmax(q, one); });
    cmp("fmin(1, qNaN)", [&] { return static_cast<F>(fmin(t1, tq)); }, [&] { return std::fmin(one, q); });
}

int main()
{
    run<float, f32>("f32");
    run<double, f64>("f64");
    std::printf("diffs=%d\n", g_diff);
    return 0;
}
