// L12-F1-01 reproducer: with denormals-are-zero (DAZ) set, a finite nonzero dividend over a
// subnormal divisor is reported as divide_by_zero (std::domain_error) instead of overflow or
// underflow by the sign of the infinite result (C.FLOAT.ZERO.1).
//
// DAZ is set for inputs only (aarch64: FPCR.FIZ, needs FEAT_AFP; x86 SSE: MXCSR.DAZ). Results
// are not flushed (FTZ stays off). The program checks that this mode is in effect and returns 2
// when it is not. The expectation comes from the harness float oracle (bare IEEE operation in
// the same mode, classification from the bit patterns, C.FLOAT.CLASSIFY.1).
//
// Prints "VIOLATION: ..." and returns 1 when the contract is violated, 0 when it holds.

#include <boost/safe_numbers/floats.hpp>
#include "oracle/float_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace fp = sn::fp;
namespace so = sn::oracle;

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

// One division a / b, evaluated by the oracle and by the library with DAZ on (daz == true)
// or in the default environment (daz == false).
template <class F, class Safe, class Handler>
void divide(const char* tname, const bool daz, const fp::bits_t<F> ab, const fp::bits_t<F> bb)
{
    const auto saved {get_ctl()};
    if (daz)
    {
        set_ctl(saved | daz_bit);
    }

    const auto e {fp::evaluate<F>(fp::fop::div, ab, bb)};
    const auto thrown {so::observe([&] {
        return Safe {sn::opaque(fp::from_bits<F>(ab))} / Safe {sn::opaque(fp::from_bits<F>(bb))};
    })};
    const auto handled {so::observe_handler<F>([&] {
        return Handler {sn::opaque(fp::from_bits<F>(ab))} / Handler {sn::opaque(fp::from_bits<F>(bb))};
    })};

    set_ctl(saved);

    const auto err_throw {so::check_float<F>(so::policy::throw_exception, e, thrown)};
    const auto err_handler {so::check_float<F>(so::policy::handler, e, handled)};

    std::printf("%s %s a=0x%llx b=0x%llx: IEEE result 0x%llx, oracle category %s; "
                "%s threw %s \"%s\"; handler kind %s\n",
                tname, daz ? "DAZ on " : "DAZ off",
                static_cast<unsigned long long>(ab), static_cast<unsigned long long>(bb),
                static_cast<unsigned long long>(fp::bits_of(e.r)), fp::to_string(e.cat),
                tname, thrown.exc_type.c_str(), thrown.what.c_str(), handled.handler_kind_name.c_str());

    if (!err_throw.empty())
    {
        std::printf("VIOLATION: [C.FLOAT.ZERO.1] %s %s a=0x%llx / b=0x%llx (throwing type): %s\n",
                    tname, daz ? "with DAZ" : "default environment",
                    static_cast<unsigned long long>(ab), static_cast<unsigned long long>(bb), err_throw.c_str());
        ++violations;
    }
    if (!err_handler.empty())
    {
        std::printf("VIOLATION: [C.FLOAT.ZERO.1] %s %s a=0x%llx / b=0x%llx (handler type): %s\n",
                    tname, daz ? "with DAZ" : "default environment",
                    static_cast<unsigned long long>(ab), static_cast<unsigned long long>(bb), err_handler.c_str());
        ++violations;
    }
}

template <class F, class Safe, class Handler>
void run(const char* tname)
{
    using bits = fp::bits_t<F>;
    const bits one {fp::bits_of(F {1})};
    const bits minus_one {fp::bits_of(F {-1})};
    const bits dmin {fp::bits_of(std::numeric_limits<F>::denorm_min())};
    const bits neg_dmin {static_cast<bits>(dmin | fp::layout<F>::sign)};

    // 1 / denorm_min is an infinity in both modes (the exact quotient exceeds max), so the
    // two modes differ in nothing but the treatment of the subnormal divisor.
    for (const auto daz : {false, true})
    {
        divide<F, Safe, Handler>(tname, daz, one, dmin);
        divide<F, Safe, Handler>(tname, daz, minus_one, dmin);
        divide<F, Safe, Handler>(tname, daz, one, neg_dmin);
    }
}

} // namespace

int main()
{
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
        std::printf("VIOLATION: %d checks failed: with DAZ set, finite nonzero / subnormal is reported as "
                    "divide_by_zero instead of overflow or underflow\n", violations);
        return 1;
    }

    std::printf("ok: finite nonzero / subnormal classifies by the sign of the infinite result with DAZ set\n");
    return 0;
}
