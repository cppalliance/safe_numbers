// L12-F1-02 reproducer: with denormals-are-zero (DAZ) set and the bit-level true-zero test of
// float_basis.hpp:475-478 in effect, 0 / subnormal and subnormal / subnormal (IEEE result: NaN)
// match no branch of checked_float_division and run into BOOST_SAFE_NUMBERS_UNREACHABLE.
//
// The bit-level test is compiled only when __INTEL_COMPILER or __INTEL_LLVM_COMPILER is defined.
// An Intel compiler defines it itself and builds this file as is. For GCC and Clang, run.sh adds
// -D__INTEL_LLVM_COMPILER=20250000 to select that branch; that is branch selection, not an Intel
// compiler run (see claim.md). Without the macro the program reports a setup problem (exit 2).
//
// Settled expectations checked here (the category itself is not settled, C.FLOAT.ZERO.1):
//   - an error is reported: f32/f64 throw, a handler is called once (C.FLOAT.ZERO.1, last sentence);
//   - overflow and underflow mean an infinite result, so a NaN result is neither
//     (C.FLOAT.CLASSIFY.1 step 6, C.FLOAT.CLASSIFY.2): the exception is std::domain_error;
//   - the handler receives the raw IEEE result, here a NaN (C.HANDLER.FALLBACK.1 (e));
//   - the process is not terminated.
// Each operation runs in a forked child, so a trap or a sanitizer abort is observed, not suffered.
//
// Prints "VIOLATION: ..." and returns 1 when the contract is violated, 0 when it holds.

#include <boost/safe_numbers/floats.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/float_oracle.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>

using namespace boost::safe_numbers;
namespace fp = sn::fp;

namespace
{

#if defined(__aarch64__)

std::uint64_t get_ctl()
{
    std::uint64_t v {};
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return v;
}

void set_ctl(const std::uint64_t v)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(v));
}

constexpr std::uint64_t daz_bit {std::uint64_t {1} << 0};  // FPCR.FIZ: flush inputs to zero
constexpr std::uint64_t ftz_bit {std::uint64_t {1} << 24}; // FPCR.FZ: must stay clear
constexpr const char* ctl_name {"aarch64 FPCR.FIZ"};
#define L12_HAVE_DAZ 1

#elif defined(__x86_64__) || defined(__SSE2__)

std::uint64_t get_ctl()
{
    std::uint32_t v {};
    __asm__ volatile("stmxcsr %0" : "=m"(v));
    return v;
}

void set_ctl(const std::uint64_t v)
{
    const std::uint32_t w {static_cast<std::uint32_t>(v)};
    __asm__ volatile("ldmxcsr %0" : : "m"(w));
}

constexpr std::uint64_t daz_bit {std::uint64_t {1} << 6};  // MXCSR.DAZ
constexpr std::uint64_t ftz_bit {std::uint64_t {1} << 15}; // MXCSR.FTZ: must stay clear
constexpr const char* ctl_name {"x86 MXCSR.DAZ"};
#define L12_HAVE_DAZ 1

#else

std::uint64_t get_ctl() { return 0; }
void set_ctl(std::uint64_t) {}
constexpr std::uint64_t daz_bit {0};
constexpr std::uint64_t ftz_bit {0};
constexpr const char* ctl_name {"none"};
#define L12_HAVE_DAZ 0

#endif

int violations {0};

const char* kind_name(const error_kind k)
{
    switch (k)
    {
        case error_kind::overflow: return "overflow";
        case error_kind::underflow: return "underflow";
        case error_kind::divide_by_zero: return "divide_by_zero";
        case error_kind::nan_operation: return "nan_operation";
        case error_kind::invalid_operation: return "invalid_operation";
        default: return "unknown";
    }
}

void violation(const char* tname, const unsigned long long ab, const unsigned long long bb, const std::string& what)
{
    std::printf("VIOLATION: [C.FLOAT.ZERO.1] %s 0x%llx / 0x%llx with DAZ: %s\n", tname, ab, bb, what.c_str());
    ++violations;
}

// One division a / b with DAZ on: IEEE result in this process, the library in two children
template <class F, class Safe, class Handler>
void divide(const char* tname, const fp::bits_t<F> ab, const fp::bits_t<F> bb)
{
    using bits = fp::bits_t<F>;
    const auto ua {static_cast<unsigned long long>(ab)};
    const auto ub {static_cast<unsigned long long>(bb)};

    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    const bits native {fp::bits_of(fp::native<F>(fp::fop::div, ab, bb))};
    set_ctl(saved);
    if (!fp::is_nan<F>(native))
    {
        std::printf("SETUP: %s 0x%llx / 0x%llx is not a NaN with DAZ set (0x%llx)\n", tname, ua, ub,
                    static_cast<unsigned long long>(native));
        std::exit(2);
    }

    // Throwing type
    const auto thrown {sn::run_in_child([&] {
        set_ctl(get_ctl() | daz_bit);
        const Safe r {Safe {sn::opaque(fp::from_bits<F>(ab))} / Safe {sn::opaque(fp::from_bits<F>(bb))}};
        std::printf("returned 0x%llx with no exception\n", static_cast<unsigned long long>(fp::bits_of(static_cast<F>(r))));
    })};

    // Handler type: the child prints the call count, the kind and the fallback bits
    const auto handled {sn::run_in_child([&] {
        set_ctl(get_ctl() | daz_bit);
        sn::reset_record();
        const Handler r {Handler {sn::opaque(fp::from_bits<F>(ab))} / Handler {sn::opaque(fp::from_bits<F>(bb))}};
        const int calls {sn::record().calls};
        std::printf("HANDLER calls=%d kind=%s fallback=0x%llx value=0x%llx\n", calls,
                    calls > 0 ? kind_name(sn::record().last.kind) : "none",
                    static_cast<unsigned long long>(calls > 0 ? fp::bits_of(sn::last_fallback<F>()) : bits {0}),
                    static_cast<unsigned long long>(fp::bits_of(static_cast<F>(r))));
    })};

    std::printf("%s 0x%llx / 0x%llx with DAZ: IEEE result 0x%llx (NaN); %s child: %s; handler child: %s\n", tname, ua, ub,
                static_cast<unsigned long long>(native), tname, thrown.describe().c_str(), handled.describe().c_str());
    if (!thrown.out.empty())
    {
        std::printf("  throwing-type child output: %s", thrown.out.c_str());
        if (thrown.out.back() != '\n') { std::printf("\n"); }
    }
    if (!handled.out.empty())
    {
        std::printf("  handler-type child output: %s", handled.out.c_str());
        if (handled.out.back() != '\n') { std::printf("\n"); }
    }

    // Throwing type: must throw std::domain_error
    if (thrown.how == sn::child_end::signaled)
    {
        violation(tname, ua, ub, "the throwing type ended the process with signal " + std::to_string(thrown.sig) + " instead of throwing");
    }
    else if (thrown.how == sn::child_end::returned)
    {
        violation(tname, ua, ub, "the throwing type returned a NaN and reported no error");
    }
    else if (thrown.how != sn::child_end::threw || thrown.exception_type().find("domain_error") == std::string::npos)
    {
        violation(tname, ua, ub, "the throwing type ended with [" + thrown.describe() + "] for a NaN result; expected std::domain_error");
    }

    // Handler type: one call, kind not overflow or underflow, fallback is the IEEE result (a NaN)
    if (handled.how != sn::child_end::returned)
    {
        violation(tname, ua, ub, "the handler type ended with [" + handled.describe() + "] instead of returning the handler's value");
    }
    else
    {
        int calls {0};
        char kind[32] {};
        unsigned long long fallback {0};
        unsigned long long value {0};
        const auto p {handled.out.find("HANDLER ")};
        if (p == std::string::npos ||
            std::sscanf(handled.out.c_str() + p, "HANDLER calls=%d kind=%31s fallback=0x%llx value=0x%llx", &calls, kind, &fallback, &value) != 4)
        {
            std::printf("SETUP: cannot read the handler child's output\n");
            std::exit(2);
        }
        const std::string k {kind};
        if (calls != 1)
        {
            violation(tname, ua, ub, "the handler was called " + std::to_string(calls) + " times for a NaN result; expected 1");
        }
        else
        {
            if (k == "overflow" || k == "underflow")
            {
                violation(tname, ua, ub, "handler kind " + k + " for a NaN result (overflow and underflow mean an infinite result)");
            }
            if (!fp::is_nan<F>(static_cast<bits>(fallback)))
            {
                char buf[96];
                std::snprintf(buf, sizeof buf, "handler fallback 0x%llx is not the IEEE result 0x%llx", fallback,
                              static_cast<unsigned long long>(native));
                violation(tname, ua, ub, buf);
            }
        }
    }
}

template <class F, class Safe, class Handler>
void run(const char* tname)
{
    using bits = fp::bits_t<F>;
    const bits zero {0};
    const bits dmin {fp::bits_of(std::numeric_limits<F>::denorm_min())};
    divide<F, Safe, Handler>(tname, zero, dmin); // 0 / subnormal
    divide<F, Safe, Handler>(tname, dmin, dmin); // subnormal / subnormal
}

} // namespace

int main()
{
#if !defined(__INTEL_COMPILER) && !defined(__INTEL_LLVM_COMPILER)
    std::printf("SETUP: the bit-level is_true_zero branch is not selected (build with an Intel compiler, or through run.sh)\n");
    return 2;
#else
    if (!L12_HAVE_DAZ)
    {
        std::printf("SETUP: no DAZ control known for this target\n");
        return 2;
    }

    // Self-check: inputs are flushed, results are not
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    const auto with_daz {get_ctl()};
    volatile double v_denorm {std::numeric_limits<double>::denorm_min()};
    volatile double v_min {std::numeric_limits<double>::min()};
    volatile double v_two {2.0};
    volatile double v_half {0.5};
    const double input_flushed {v_denorm * v_two}; // 0 when subnormal inputs count as zero
    const double result_kept {v_min * v_half};     // subnormal when results are not flushed
    set_ctl(saved);

    std::printf("mode: %s, control word 0x%llx -> 0x%llx; denorm_min * 2 = %a; min * 0.5 = %a\n",
                ctl_name, static_cast<unsigned long long>(saved), static_cast<unsigned long long>(with_daz),
                input_flushed, result_kept);

    if ((with_daz & daz_bit) == 0 || (with_daz & ftz_bit) != 0 || fp::bits_of(input_flushed) != 0 || result_kept == 0.0)
    {
        std::printf("SETUP: a DAZ-only mode (inputs flushed, results kept) is not in effect on this machine\n");
        return 2;
    }

    run<float, f32, basic_f32<sn::recording_handler>>("f32");
    run<double, f64, basic_f64<sn::recording_handler>>("f64");

    if (violations != 0)
    {
        std::printf("VIOLATION: %d checks failed: a NaN quotient of flushed operands is not reported as a domain error\n", violations);
        return 1;
    }

    std::printf("ok: 0 / subnormal and subnormal / subnormal with DAZ set are reported as std::domain_error\n");
    return 0;
#endif
}
