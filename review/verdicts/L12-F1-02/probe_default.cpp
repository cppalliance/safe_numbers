// Supplementary probe (validator): no control-word writes. Reports the MXCSR the program starts
// with and what f64 division does for 0 / denorm_min and denorm_min / denorm_min.
#include <boost/safe_numbers/floats.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>

static double from_bits(const std::uint64_t b)
{
    volatile std::uint64_t vb {b};
    const std::uint64_t t {vb};
    double d {};
    std::memcpy(&d, &t, sizeof d);
    return d;
}

static void run_case(const char* name, const std::uint64_t a, const std::uint64_t b)
{
    std::fflush(nullptr);
    const pid_t pid {fork()};
    if (pid == 0)
    {
        using boost::safe_numbers::f64;
        try
        {
            const f64 r {f64 {from_bits(a)} / f64 {from_bits(b)}};
            const double d {static_cast<double>(r)};
            std::uint64_t bits {};
            std::memcpy(&bits, &d, sizeof bits);
            std::printf("  %s: returned 0x%016llx, no exception\n", name, static_cast<unsigned long long>(bits));
        }
        catch (const std::exception& e) { std::printf("  %s: threw: %s\n", name, e.what()); }
        std::fflush(nullptr);
        _exit(0);
    }
    int status {0};
    while (waitpid(pid, &status, 0) < 0) {}
    if (WIFSIGNALED(status)) { std::printf("  %s: killed by signal %d\n", name, WTERMSIG(status)); }
    else if (WEXITSTATUS(status) != 0) { std::printf("  %s: child exit %d\n", name, WEXITSTATUS(status)); }
}

int main()
{
    std::uint32_t csr {};
    __asm__ volatile("stmxcsr %0" : "=m"(csr));
    std::printf("MXCSR at start 0x%04x: DAZ %s, FTZ %s\n", csr, (csr & 0x40U) ? "on" : "off", (csr & 0x8000U) ? "on" : "off");
    run_case("0 / denorm_min", 0x0ULL, 0x1ULL);
    run_case("denorm_min / denorm_min", 0x1ULL, 0x1ULL);
    return 0;
}
