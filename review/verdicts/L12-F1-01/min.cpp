// Validator minimization of L12-F1-01 (C.FLOAT.ZERO.1). No harness headers.
//
// With denormals-are-zero set for inputs only (aarch64 FPCR.FIZ, x86 MXCSR.DAZ; results are
// not flushed), 1 / denorm_min is +inf. The divisor is not a true zero (bits 0x1), so the
// contract expects std::overflow_error ("Overflow detected in fN division") and handler kind
// overflow; -1 / denorm_min expects std::underflow_error and kind underflow.
//
// Returns 0 when the contract holds, 1 on a violation, 2 when no DAZ-only mode is available.

#include <boost/safe_numbers/floats.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace bsn = boost::safe_numbers;

#if defined(__aarch64__)
static std::uint64_t get_ctl()
{
    std::uint64_t v {};
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return v;
}
static void set_ctl(const std::uint64_t v)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(v));
}
static const std::uint64_t daz_bit {std::uint64_t {1} << 0};  // FPCR.FIZ (FEAT_AFP)
static const std::uint64_t ftz_bit {std::uint64_t {1} << 24}; // FPCR.FZ
#elif defined(__x86_64__) || defined(__SSE2__)
#include <xmmintrin.h>
static std::uint64_t get_ctl()
{
    return _mm_getcsr();
}
static void set_ctl(const std::uint64_t v)
{
    _mm_setcsr(static_cast<unsigned>(v));
}
static const std::uint64_t daz_bit {std::uint64_t {1} << 6};  // MXCSR.DAZ
static const std::uint64_t ftz_bit {std::uint64_t {1} << 15}; // MXCSR.FTZ
#else
static std::uint64_t get_ctl() { return 0; }
static void set_ctl(std::uint64_t) {}
static const std::uint64_t daz_bit {0};
static const std::uint64_t ftz_bit {0};
#endif

// Handler that records the kind it was given and returns the fallback
static int g_calls {0};
static bsn::error_kind g_kind {};
struct rec_handler
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind k, const T value, const char*) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
            g_kind = k;
        }
        return value;
    }
};

enum outcome { returned, threw_overflow, threw_underflow, threw_domain, threw_other };

static const char* name(const int o)
{
    static const char* const names[] {"returned a value", "std::overflow_error", "std::underflow_error",
                                      "std::domain_error", "another exception"};
    return names[o];
}

static char g_what[128];

// One throwing division on runtime operands; reports which exception came out
template <class Safe, class F>
[[gnu::noinline]] static int throwing_div(const volatile F* pa, const volatile F* pb)
{
    g_what[0] = '\0';
    try
    {
        const F a {*pa};
        const F b {*pb};
        const auto q {Safe {a} / Safe {b}};
        static_cast<void>(q);
        return returned;
    }
    catch (const std::overflow_error& e)
    {
        std::strncpy(g_what, e.what(), sizeof(g_what) - 1);
        return threw_overflow;
    }
    catch (const std::underflow_error& e)
    {
        std::strncpy(g_what, e.what(), sizeof(g_what) - 1);
        return threw_underflow;
    }
    catch (const std::domain_error& e)
    {
        std::strncpy(g_what, e.what(), sizeof(g_what) - 1);
        return threw_domain;
    }
    catch (...)
    {
        return threw_other;
    }
}

// One handler division; returns the recorded kind, or -1 when the handler was not called once
template <class Safe, class F>
[[gnu::noinline]] static int handler_div(const volatile F* pa, const volatile F* pb)
{
    g_calls = 0;
    const F a {*pa};
    const F b {*pb};
    const auto q {Safe {a} / Safe {b}};
    static_cast<void>(q);
    return g_calls == 1 ? static_cast<int>(g_kind) : -1;
}

// Bare operations stay out of line so the compiler cannot move them across a control word write
template <class F>
[[gnu::noinline]] static F bare_div(const volatile F* pa, const volatile F* pb)
{
    const F a {*pa};
    const F b {*pb};
    return a / b;
}

[[gnu::noinline]] static double bare_mul(const volatile double* pa, const volatile double* pb)
{
    const double a {*pa};
    const double b {*pb};
    return a * b;
}

static int failures {0};

template <class F, class U, class Safe, class Handled>
static void run(const char* tname, const F dividend, const U divisor_bits, const U inf_bits,
                const int want_exc, const bsn::error_kind want_kind)
{
    volatile F a {dividend};
    F b_plain {};
    std::memcpy(&b_plain, &divisor_bits, sizeof(F));
    volatile F b {b_plain};

    // Default environment first, then DAZ
    for (int daz {0}; daz < 2; ++daz)
    {
        const auto saved {get_ctl()};
        if (daz != 0)
        {
            set_ctl(saved | daz_bit);
        }
        const F q {bare_div<F>(&a, &b)};
        const int exc {throwing_div<Safe, F>(&a, &b)};
        char what[128];
        std::memcpy(what, g_what, sizeof(what));
        const int kind {handler_div<Handled, F>(&a, &b)};
        set_ctl(saved);

        U qbits {};
        std::memcpy(&qbits, &q, sizeof(F));
        const F b_now {b};
        U bbits {};
        std::memcpy(&bbits, &b_now, sizeof(F));

        const bool ok {qbits == inf_bits && bbits == divisor_bits && exc == want_exc &&
                       kind == static_cast<int>(want_kind)};
        std::printf("%s %s: %g / (bits 0x%llx) = bits 0x%llx; threw %s \"%s\" (want %s); "
                    "handler kind %d (want %d)%s\n",
                    tname, daz != 0 ? "DAZ    " : "default", static_cast<double>(dividend),
                    static_cast<unsigned long long>(bbits), static_cast<unsigned long long>(qbits),
                    name(exc), what, name(want_exc), kind, static_cast<int>(want_kind),
                    ok ? "" : "  <-- VIOLATION");
        if (!ok)
        {
            ++failures;
        }
    }
}

int main()
{
    if (daz_bit == 0)
    {
        std::printf("SETUP: no DAZ control for this target\n");
        return 2;
    }

    // DAZ-only self-check: subnormal inputs read as zero, subnormal results are kept
    volatile double tiny {4.9406564584124654e-324}; // bits 0x1
    volatile double dmin {2.2250738585072014e-308}; // DBL_MIN
    volatile double two {2.0};
    volatile double half {0.5};
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    const auto now {get_ctl()};
    const double flushed {bare_mul(&tiny, &two)};
    const double kept {bare_mul(&dmin, &half)};
    set_ctl(saved);
    std::uint64_t flushed_bits {};
    std::memcpy(&flushed_bits, &flushed, sizeof(double));
    std::uint64_t kept_bits {};
    std::memcpy(&kept_bits, &kept, sizeof(double));
    std::printf("control word 0x%llx -> 0x%llx; denorm_min * 2 bits 0x%llx; DBL_MIN / 2 bits 0x%llx\n",
                static_cast<unsigned long long>(saved), static_cast<unsigned long long>(now),
                static_cast<unsigned long long>(flushed_bits), static_cast<unsigned long long>(kept_bits));
    if ((now & daz_bit) == 0 || (now & ftz_bit) != 0 || flushed_bits != 0 || kept_bits != 0x0008000000000000ULL)
    {
        std::printf("SETUP: no DAZ-only mode in effect\n");
        return 2;
    }

    using hf32 = bsn::basic_f32<rec_handler>;
    using hf64 = bsn::basic_f64<rec_handler>;

    run<float, std::uint32_t, bsn::f32, hf32>("f32", 1.0F, 0x00000001U, 0x7f800000U, threw_overflow,
                                               bsn::error_kind::overflow);
    run<float, std::uint32_t, bsn::f32, hf32>("f32", -1.0F, 0x00000001U, 0xff800000U, threw_underflow,
                                               bsn::error_kind::underflow);
    run<double, std::uint64_t, bsn::f64, hf64>("f64", 1.0, 0x0000000000000001ULL, 0x7ff0000000000000ULL,
                                                threw_overflow, bsn::error_kind::overflow);
    run<double, std::uint64_t, bsn::f64, hf64>("f64", -1.0, 0x0000000000000001ULL, 0xfff0000000000000ULL,
                                                threw_underflow, bsn::error_kind::underflow);

    if (failures != 0)
    {
        std::printf("VIOLATION: %d of 8 rows: finite nonzero / subnormal with DAZ is not classified by the "
                    "sign of the infinite result\n", failures);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
