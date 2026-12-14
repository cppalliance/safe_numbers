// L06-F3-05, validator's scope sweep. Every (a, b) of a small bounded_uint domain, each call in its
// own child process. The exact result comes from cpp_int. A terminate handler in the child reports
// std::terminate through its exit status (no abort, so no crash report per call).
//
// For each type and function the table splits the calls by the oracle:
//   "value due": b != 0 and the exact result is inside [Min, Max], so it must be returned
//   "error due": b == 0 or the exact result is outside [Min, Max], so an exception must reach the caller
// Exit 0: no call violated the contract; 1: at least one did.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace boost::safe_numbers;
using boost::multiprecision::cpp_int;

enum class fn
{
    div_ceil,
    next_multiple_of,
    abs_diff
};

constexpr int code_threw {200};
constexpr int code_terminated {201};

[[noreturn]] static void on_terminate()
{
    _exit(code_terminated);
}

static auto rt(const unsigned v) -> std::uint8_t
{
    volatile unsigned x {v};
    return static_cast<std::uint8_t>(x);
}

// Child exit status: the returned raw value (0..199), code_threw, or code_terminated.
template <class B>
auto observe(const fn f, const unsigned a, const unsigned b) -> int
{
    std::fflush(nullptr);
    const pid_t pid {fork()};
    if (pid < 0)
    {
        std::printf("fork failed\n");
        std::exit(2);
    }
    if (pid == 0)
    {
        std::set_terminate(on_terminate);
        try
        {
            const B x {rt(a)};
            const B y {rt(b)};
            const auto r {f == fn::div_ceil ? div_ceil(x, y) : f == fn::next_multiple_of ? next_multiple_of(x, y) : abs_diff(x, y)};
            _exit(static_cast<int>(static_cast<std::uint8_t>(r)));
        }
        catch (...)
        {
            _exit(code_threw);
        }
    }
    int status {0};
    while (waitpid(pid, &status, 0) < 0)
    {
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

struct tally
{
    unsigned value_due {0};
    unsigned value_ok {0};
    unsigned value_wrong {0};
    unsigned value_threw {0};
    unsigned value_terminated {0};
    unsigned error_due {0};
    unsigned error_threw {0};
    unsigned error_returned {0};
    unsigned error_terminated {0};
    unsigned other {0};
};

template <class B>
auto sweep(const char* type, const char* name, const fn f, const unsigned lo, const unsigned hi) -> int
{
    tally t {};
    for (unsigned a {lo}; a <= hi; ++a)
    {
        for (unsigned b {lo}; b <= hi; ++b)
        {
            // Oracle: exact result in cpp_int, then the domain test.
            auto defined {true};
            cpp_int exact {0};
            const cpp_int ca {a};
            const cpp_int cb {b};
            if (f == fn::abs_diff)
            {
                exact = ca > cb ? cpp_int{ca - cb} : cpp_int{cb - ca};
            }
            else if (b == 0U)
            {
                defined = false;
            }
            else
            {
                const cpp_int q {ca / cb};
                const cpp_int ceil {ca % cb == 0 ? q : cpp_int{q + 1}};
                exact = f == fn::div_ceil ? ceil : cpp_int{ceil * cb};
            }
            const auto due {defined && exact >= lo && exact <= hi};

            const auto got {observe<B>(f, a, b)};
            if (due)
            {
                ++t.value_due;
                if (got == code_terminated)
                {
                    ++t.value_terminated;
                }
                else if (got == code_threw)
                {
                    ++t.value_threw;
                }
                else if (got >= 0 && cpp_int{got} == exact)
                {
                    ++t.value_ok;
                }
                else if (got >= 0 && got < code_threw)
                {
                    ++t.value_wrong;
                }
                else
                {
                    ++t.other;
                }
            }
            else
            {
                ++t.error_due;
                if (got == code_terminated)
                {
                    ++t.error_terminated;
                }
                else if (got == code_threw)
                {
                    ++t.error_threw;
                }
                else if (got >= 0 && got < code_threw)
                {
                    ++t.error_returned;
                }
                else
                {
                    ++t.other;
                }
            }
        }
    }
    std::printf("%-22s %-17s value due %5u: returned %5u, wrong %u, threw %u, terminated %5u | error due %5u: threw %u, returned %u, terminated %5u | other %u\n",
                type, name, t.value_due, t.value_ok, t.value_wrong, t.value_threw, t.value_terminated,
                t.error_due, t.error_threw, t.error_returned, t.error_terminated, t.other);
    const auto violations {t.value_wrong + t.value_threw + t.value_terminated + t.error_returned + t.error_terminated + t.other};
    return violations != 0U ? 1 : 0;
}

template <class B>
auto sweep_all(const char* type, const unsigned lo, const unsigned hi) -> int
{
    auto bad {0};
    bad |= sweep<B>(type, "div_ceil", fn::div_ceil, lo, hi);
    bad |= sweep<B>(type, "next_multiple_of", fn::next_multiple_of, lo, hi);
    bad |= sweep<B>(type, "abs_diff", fn::abs_diff, lo, hi);
    return bad;
}

int main()
{
    auto bad {0};
    bad |= sweep_all<bounded_uint<0U, 8U>>("bounded_uint<0, 8>", 0U, 8U);
    bad |= sweep_all<bounded_uint<1U, 8U>>("bounded_uint<1, 8>", 1U, 8U);
    bad |= sweep_all<bounded_uint<2U, 20U>>("bounded_uint<2, 20>", 2U, 20U);
    bad |= sweep_all<bounded_uint<0U, 100U>>("bounded_uint<0, 100>", 0U, 100U);
    bad |= sweep_all<bounded_uint<1U, 100U>>("bounded_uint<1, 100>", 1U, 100U);
    bad |= sweep_all<bounded_uint<10U, 100U>>("bounded_uint<10, 100>", 10U, 100U);
    return bad;
}
