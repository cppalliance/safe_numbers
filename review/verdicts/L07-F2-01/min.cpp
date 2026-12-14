// L07-F2-01 minimized (validator): isinf, isfinite and isnormal on a quiet NaN raise the IEEE
// invalid flag; std::isinf, std::isfinite and std::isnormal on the same value do not.
// No harness headers. -DMIN_FENV_ACCESS adds the pragma (Clang honors it, GCC ignores it).
// Exit 1: a library predicate raised the flag where its std:: twin left it clear. Exit 0: none did.

#ifdef MIN_FENV_ACCESS
#  pragma STDC FENV_ACCESS ON
#endif

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

using boost::safe_numbers::f64;

[[gnu::noinline]] bool lib_isinf(const f64 x) { return boost::safe_numbers::isinf(x); }
[[gnu::noinline]] bool lib_isfinite(const f64 x) { return boost::safe_numbers::isfinite(x); }
[[gnu::noinline]] bool lib_isnormal(const f64 x) { return boost::safe_numbers::isnormal(x); }
[[gnu::noinline]] bool lib_isnan(const f64 x) { return boost::safe_numbers::isnan(x); }

[[gnu::noinline]] bool std_isinf(const double x) { return std::isinf(x); }
[[gnu::noinline]] bool std_isfinite(const double x) { return std::isfinite(x); }
[[gnu::noinline]] bool std_isnormal(const double x) { return std::isnormal(x); }

// Reads the invalid-operation status bit from the register itself, not through <cfenv>
[[gnu::noinline]] bool raw_invalid()
{
#if defined(__aarch64__)
    std::uint64_t fpsr {};
    __asm__ volatile("mrs %0, fpsr" : "=r"(fpsr));
    return (fpsr & 1U) != 0U;
#elif defined(__x86_64__)
    std::uint32_t mxcsr {};
    __asm__ volatile("stmxcsr %0" : "=m"(mxcsr));
    return (mxcsr & 1U) != 0U;
#else
    return std::fetestexcept(FE_INVALID) != 0;
#endif
}

volatile std::uint64_t g_bits {};

[[gnu::noinline]] double runtime_double(const std::uint64_t bits)
{
    g_bits = bits;
    const std::uint64_t b {g_bits};
    double d {};
    std::memcpy(&d, &b, sizeof(d));
    return d;
}

struct probe_result
{
    bool value;
    bool fenv_invalid;
    bool raw;
};

template <class F>
probe_result probe(F&& f)
{
    std::feclearexcept(FE_ALL_EXCEPT);
    const bool v {f()};
    const bool raw {raw_invalid()};
    const bool fe {std::fetestexcept(FE_INVALID) != 0};
    std::feclearexcept(FE_ALL_EXCEPT);
    return probe_result {v, fe, raw};
}

int g_fail {};
int g_bad_test {};

// expect is the literal value both predicates must return
template <class L, class S>
void check(const char* what, const bool expect, L&& lib, S&& bare)
{
    const auto l {probe(lib)};
    const auto s {probe(bare)};
    std::printf("%-18s lib: value %d FE_INVALID %d raw %d | std: value %d FE_INVALID %d raw %d\n",
                what, l.value, l.fenv_invalid, l.raw, s.value, s.fenv_invalid, s.raw);
    if (l.value != expect || s.value != expect || l.fenv_invalid != l.raw || s.fenv_invalid != s.raw)
    {
        ++g_bad_test;
        std::printf("TEST-PROBLEM: %s: wrong returned value or fenv/raw mismatch\n", what);
    }
    if (l.raw && !s.raw)
    {
        ++g_fail;
        std::printf("VIOLATION: %s raises the invalid flag; the std:: predicate does not\n", what);
    }
}

int main()
{
    // 0x7ff8000000000000 is the default quiet NaN of binary64
    const double q {runtime_double(UINT64_C(0x7ff8000000000000))};
    const double one {runtime_double(UINT64_C(0x3ff0000000000000))};
    const double inf {runtime_double(UINT64_C(0x7ff0000000000000))};

    check("isinf(qNaN)", false, [&] { return lib_isinf(f64 {q}); }, [&] { return std_isinf(q); });
    check("isfinite(qNaN)", false, [&] { return lib_isfinite(f64 {q}); }, [&] { return std_isfinite(q); });
    check("isnormal(qNaN)", false, [&] { return lib_isnormal(f64 {q}); }, [&] { return std_isnormal(q); });

    // Controls: no flag is expected from either side
    const int before {g_fail};
    check("isnan(qNaN)", true, [&] { return lib_isnan(f64 {q}); }, [&] { return std::isnan(q); });
    check("isinf(1.0)", false, [&] { return lib_isinf(f64 {one}); }, [&] { return std_isinf(one); });
    check("isinf(inf)", true, [&] { return lib_isinf(f64 {inf}); }, [&] { return std_isinf(inf); });
    check("isfinite(1.0)", true, [&] { return lib_isfinite(f64 {one}); }, [&] { return std_isfinite(one); });
    check("isnormal(1.0)", true, [&] { return lib_isnormal(f64 {one}); }, [&] { return std_isnormal(one); });
    if (g_fail != before)
    {
        ++g_bad_test;
        std::printf("TEST-PROBLEM: a control row differs\n");
    }

    if (g_bad_test != 0)
    {
        return 2;
    }
    return g_fail != 0 ? 1 : 0;
}
