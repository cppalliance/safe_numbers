// Supplementary probe (validator): DAZ set by the program (x86-64 only).
// (a) denorm_min * inf: the same missing branch in checked_float_multiplication.
// (b) 1.0 / denorm_min: tells whether the compiler kept is_true_zero as a bit test
//     (overflow reported) or turned it into a DAZ-sensitive compare (division by zero reported).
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

static void set_daz()
{
    std::uint32_t csr {};
    __asm__ volatile("stmxcsr %0" : "=m"(csr));
    csr |= 0x40U;
    __asm__ volatile("ldmxcsr %0" : : "m"(csr));
}

static void run_case(const char* name, const char op, const std::uint64_t a, const std::uint64_t b)
{
    std::fflush(nullptr);
    const pid_t pid {fork()};
    if (pid == 0)
    {
        using boost::safe_numbers::f64;
        set_daz();
        try
        {
            const f64 x {from_bits(a)};
            const f64 y {from_bits(b)};
            const f64 r {op == '*' ? x * y : x / y};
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
    run_case("denorm_min * inf", '*', 0x1ULL, 0x7ff0000000000000ULL);
    run_case("1.0 / denorm_min", '/', 0x3ff0000000000000ULL, 0x1ULL);
    return 0;
}
