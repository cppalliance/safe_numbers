// L07-F2-01: isinf, isfinite and isnormal raise the IEEE invalid-operation exception (FE_INVALID)
// for a NaN argument where std::isinf, std::isfinite and std::isnormal, called the same way on the
// same value, raise nothing.
//
// Every predicate runs in its own noinline function on a runtime argument. The floating-point
// environment is the default one: the program only clears and reads the status flags.
// The pragma tells a compiler that honors it (Clang) that the flags are read. GCC ignores it;
// GCC keeps the flags of comparisons under its default -ftrapping-math.

#pragma STDC FENV_ACCESS ON

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace boost::safe_numbers;

template <class T> [[gnu::noinline]] bool lib_isnan(const T x) { return isnan(x); }
template <class T> [[gnu::noinline]] bool lib_isinf(const T x) { return isinf(x); }
template <class T> [[gnu::noinline]] bool lib_isfinite(const T x) { return isfinite(x); }
template <class T> [[gnu::noinline]] bool lib_isnormal(const T x) { return isnormal(x); }
template <class T> [[gnu::noinline]] int lib_fpclassify(const T x) { return fpclassify(x); }

template <class F> [[gnu::noinline]] bool std_isnan(const F x) { return std::isnan(x); }
template <class F> [[gnu::noinline]] bool std_isinf(const F x) { return std::isinf(x); }
template <class F> [[gnu::noinline]] bool std_isfinite(const F x) { return std::isfinite(x); }
template <class F> [[gnu::noinline]] bool std_isnormal(const F x) { return std::isnormal(x); }
template <class F> [[gnu::noinline]] int std_fpclassify(const F x) { return std::fpclassify(x); }

template <class T> [[gnu::noinline]] bool lib_overflowing_add_flag(const T x, const T y) { return overflowing_add(x, y).second; }
template <class F> [[gnu::noinline]] bool bare_add_is_nan(const F x, const F y)
{
    volatile F r {x + y};
    const F v {r};
    return std::isnan(v);
}

static int g_violations {};

// Runs both calls from a clear flag state and compares the value and the FE_INVALID flag.
template <class L, class S>
void compare(const char* type, const char* call, L&& lib, S&& bare)
{
    std::feclearexcept(FE_ALL_EXCEPT);
    const int lib_value {static_cast<int>(lib())};
    const bool lib_invalid {std::fetestexcept(FE_INVALID) != 0};
    std::feclearexcept(FE_ALL_EXCEPT);
    const int std_value {static_cast<int>(bare())};
    const bool std_invalid {std::fetestexcept(FE_INVALID) != 0};
    std::feclearexcept(FE_ALL_EXCEPT);

    if (lib_value != std_value || lib_invalid != std_invalid)
    {
        ++g_violations;
        std::printf("VIOLATION: %s %s: library returns %d and FE_INVALID is %s; std:: returns %d and FE_INVALID is %s\n",
                    type, call, lib_value, lib_invalid ? "raised" : "clear", std_value, std_invalid ? "raised" : "clear");
    }
}

template <class F, class T>
void run(const char* type)
{
    // The signaling NaN is built from its bit pattern (payload 1)
    using bits_type = std::conditional_t<sizeof(F) == 4, std::uint32_t, std::uint64_t>;
    const bits_type snan_bits {sizeof(F) == 4 ? static_cast<bits_type>(0x7f800001U) : static_cast<bits_type>(0x7ff0000000000001ULL)};
    const F values[] {sn::opaque(std::numeric_limits<F>::quiet_NaN()), sn::opaque(-std::numeric_limits<F>::quiet_NaN()),
                      sn::opaque(F {1}), sn::opaque(std::numeric_limits<F>::infinity()),
                      sn::opaque(std::numeric_limits<F>::denorm_min()), sn::opaque(F {0}),
                      std::bit_cast<F>(sn::opaque(snan_bits))};
    const char* names[] {"(qNaN)", "(-qNaN)", "(1)", "(inf)", "(denorm_min)", "(0)", "(sNaN)"};
    char call[64];

    for (int i {}; i < 7; ++i)
    {
        const F x {values[i]};
        const T tx {x};
        std::snprintf(call, sizeof(call), "isinf%s", names[i]);
        compare(type, call, [&] { return lib_isinf(tx); }, [&] { return std_isinf(x); });
        std::snprintf(call, sizeof(call), "isfinite%s", names[i]);
        compare(type, call, [&] { return lib_isfinite(tx); }, [&] { return std_isfinite(x); });
        std::snprintf(call, sizeof(call), "isnormal%s", names[i]);
        compare(type, call, [&] { return lib_isnormal(tx); }, [&] { return std_isnormal(x); });
        if (i == 6)
        {
            // isnan and fpclassify are controls for the quiet NaN rows only: the std:: twins of these two
            // differ between compilers and optimization levels for a signaling NaN
            continue;
        }
        std::snprintf(call, sizeof(call), "isnan%s", names[i]);
        compare(type, call, [&] { return lib_isnan(tx); }, [&] { return std_isnan(x); });
        std::snprintf(call, sizeof(call), "fpclassify%s", names[i]);
        compare(type, call, [&] { return lib_fpclassify(tx); }, [&] { return std_fpclassify(x); });
    }
}

// Enables the trap for the invalid-operation exception. Returns false where that is not possible.
// This is outside the default environment and is used for the NOTE lines only.
static bool enable_invalid_trap()
{
#if defined(__APPLE__) && defined(__aarch64__)
    std::fenv_t env;
    if (std::fegetenv(&env) != 0)
    {
        return false;
    }
    env.__fpcr |= __fpcr_trap_invalid;
    return std::fesetenv(&env) == 0;
#elif defined(__GLIBC__)
    return feenableexcept(FE_INVALID) != -1;
#else
    return false;
#endif
}

// Runs f in a child process with the invalid trap enabled and prints how the child ended.
template <class L>
void trap_note(const char* call, L&& f)
{
    const auto r {sn::run_in_child([&f] {
        if (!enable_invalid_trap())
        {
            std::exit(99);
        }
        volatile bool v {f()};
        (void)v;
    })};
    if (r.how == sn::child_end::signaled)
    {
        std::printf("NOTE: with the invalid trap enabled, %s ends the process with signal %d\n", call, r.sig);
    }
    else if (r.how == sn::child_end::returned)
    {
        std::printf("NOTE: with the invalid trap enabled, %s returns\n", call);
    }
    else
    {
        std::printf("NOTE: the invalid trap can not be enabled on this target (%s not run)\n", call);
    }
}

int main()
{
    run<float, f32>("f32");
    run<double, f64>("f64");
    run<float, sat_f32>("sat_f32");
    run<double, sat_f64>("sat_f64");

    const double q {sn::opaque(std::numeric_limits<double>::quiet_NaN())};

    // Same comparison inside overflowing_add (not counted: no doc sentence covers its status flags)
    {
        const double one {sn::opaque(1.0)};
        std::feclearexcept(FE_ALL_EXCEPT);
        const bool lib_flag {lib_overflowing_add_flag(f64 {q}, f64 {one})};
        const bool lib_invalid {std::fetestexcept(FE_INVALID) != 0};
        std::feclearexcept(FE_ALL_EXCEPT);
        const bool bare_nan {bare_add_is_nan(q, one)};
        const bool bare_invalid {std::fetestexcept(FE_INVALID) != 0};
        std::feclearexcept(FE_ALL_EXCEPT);
        std::printf("NOTE: overflowing_add(f64 qNaN, f64 1): flag %d, FE_INVALID %s; bare qNaN + 1: NaN %d, FE_INVALID %s\n",
                    lib_flag, lib_invalid ? "raised" : "clear", bare_nan, bare_invalid ? "raised" : "clear");
    }

    trap_note("std::isfinite(double qNaN)", [q] { return std_isfinite(q); });
    trap_note("isfinite(f64 qNaN)", [q] { return lib_isfinite(f64 {q}); });
    trap_note("isinf(f64 qNaN)", [q] { return lib_isinf(f64 {q}); });
    trap_note("isnormal(f64 qNaN)", [q] { return lib_isnormal(f64 {q}); });

    if (g_violations != 0)
    {
        std::printf("%d violations\n", g_violations);
        return 1;
    }
    std::printf("contract holds: no predicate raises FE_INVALID where the std:: predicate does not\n");
    return 0;
}
