// L12-F1-02 minimized (validator): f64 0 / denorm_min and denorm_min / denorm_min with DAZ set.
// The path needs the Intel-only bit-level is_true_zero (float_basis.hpp:474-478).
// Build as is with icpx. On GCC or Clang the branch is only selected with
// -D__INTEL_LLVM_COMPILER=20250000 (branch selection, not a supported configuration).
// Expected: the NaN quotient is reported as std::domain_error and the process survives.
// Exit 0: holds. Exit 1: violated. Exit 2: setup problem.

#include <boost/safe_numbers/floats.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>

namespace
{

#if defined(__aarch64__)
std::uint64_t get_ctl() { std::uint64_t v {}; __asm__ volatile("mrs %0, fpcr" : "=r"(v)); return v; }
void set_ctl(const std::uint64_t v) { __asm__ volatile("msr fpcr, %0" : : "r"(v)); }
constexpr std::uint64_t daz_bit {1U};            // FPCR.FIZ
#elif defined(__x86_64__)
std::uint64_t get_ctl() { std::uint32_t v {}; __asm__ volatile("stmxcsr %0" : "=m"(v)); return v; }
void set_ctl(const std::uint64_t v) { const std::uint32_t w {static_cast<std::uint32_t>(v)}; __asm__ volatile("ldmxcsr %0" : : "m"(w)); }
constexpr std::uint64_t daz_bit {1U << 6};       // MXCSR.DAZ
#else
#error "no DAZ control for this target"
#endif

double from_bits(const std::uint64_t b)
{
    volatile std::uint64_t vb {b};
    const std::uint64_t t {vb};
    double d {};
    std::memcpy(&d, &t, sizeof d);
    return d;
}

std::uint64_t to_bits(const double d)
{
    std::uint64_t b {};
    std::memcpy(&b, &d, sizeof b);
    return b;
}

// Child exit codes: 10 returned, 11 domain_error, 12 overflow_error or underflow_error, 13 other
int run_case(const char* name, const std::uint64_t a_bits, const std::uint64_t b_bits)
{
    std::fflush(nullptr);
    const pid_t pid {fork()};
    if (pid < 0)
    {
        return 2;
    }
    if (pid == 0)
    {
        using boost::safe_numbers::f64;
        set_ctl(get_ctl() | daz_bit);
        int code {13};
        try
        {
            const f64 r {f64 {from_bits(a_bits)} / f64 {from_bits(b_bits)}};
            std::printf("  %s: returned 0x%016llx, no exception\n", name,
                        static_cast<unsigned long long>(to_bits(static_cast<double>(r))));
            code = 10;
        }
        catch (const std::domain_error& e) { std::printf("  %s: std::domain_error: %s\n", name, e.what()); code = 11; }
        catch (const std::overflow_error& e) { std::printf("  %s: std::overflow_error: %s\n", name, e.what()); code = 12; }
        catch (const std::underflow_error& e) { std::printf("  %s: std::underflow_error: %s\n", name, e.what()); code = 12; }
        catch (const std::exception& e) { std::printf("  %s: other exception: %s\n", name, e.what()); }
        std::fflush(nullptr);
        _exit(code);
    }
    int status {0};
    while (waitpid(pid, &status, 0) < 0) {}
    if (WIFSIGNALED(status))
    {
        std::printf("VIOLATION: %s with DAZ: process killed by signal %d\n", name, WTERMSIG(status));
        return 1;
    }
    const int code {WIFEXITED(status) ? WEXITSTATUS(status) : -1};
    if (code == 11)
    {
        return 0;
    }
    std::printf("VIOLATION: %s with DAZ: %s\n", name,
                code == 10 ? "NaN returned with no error reported" :
                code == 12 ? "NaN result reported as overflow or underflow" : "unexpected child end");
    return 1;
}

} // namespace

int main()
{
#if !defined(__INTEL_COMPILER) && !defined(__INTEL_LLVM_COMPILER)
    std::printf("SETUP: the Intel-only bit-level is_true_zero branch is not compiled here\n");
    return 2;
#else
    constexpr std::uint64_t zero {0x0000000000000000ULL};
    constexpr std::uint64_t dmin {0x0000000000000001ULL}; // denorm_min
    constexpr std::uint64_t dbl_min {0x0010000000000000ULL};

    // Self-check: inputs are flushed, results are not, and the bare quotients are NaN
    const auto saved {get_ctl()};
    set_ctl(saved | daz_bit);
    volatile double two {2.0};
    volatile double half {0.5};
    // Volatile sinks keep these operations between the two control-word writes
    volatile double v_flushed {from_bits(dmin) * two};
    volatile double v_kept {from_bits(dbl_min) * half};
    volatile double v_q1 {from_bits(zero) / from_bits(dmin)};
    volatile double v_q2 {from_bits(dmin) / from_bits(dmin)};
    set_ctl(saved);
    const double flushed {v_flushed};
    const double kept {v_kept};
    const double q1 {v_q1};
    const double q2 {v_q2};

    const bool q1_nan {(to_bits(q1) & 0x7fffffffffffffffULL) > 0x7ff0000000000000ULL};
    const bool q2_nan {(to_bits(q2) & 0x7fffffffffffffffULL) > 0x7ff0000000000000ULL};
    std::printf("DAZ on: denorm_min*2 = 0x%016llx, min*0.5 = 0x%016llx, 0/denorm_min = 0x%016llx, denorm_min/denorm_min = 0x%016llx\n",
                static_cast<unsigned long long>(to_bits(flushed)), static_cast<unsigned long long>(to_bits(kept)),
                static_cast<unsigned long long>(to_bits(q1)), static_cast<unsigned long long>(to_bits(q2)));
    if (to_bits(flushed) != 0 || to_bits(kept) != 0x0008000000000000ULL || !q1_nan || !q2_nan)
    {
        std::printf("SETUP: no DAZ-only mode on this machine\n");
        return 2;
    }

    int bad {0};
    bad |= run_case("f64 0 / denorm_min", zero, dmin);
    bad |= run_case("f64 denorm_min / denorm_min", dmin, dmin);
    if (bad == 0)
    {
        std::printf("ok: both NaN quotients are reported as std::domain_error\n");
    }
    return bad;
#endif
}
