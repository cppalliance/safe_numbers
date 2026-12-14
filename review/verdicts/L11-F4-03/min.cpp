// L11-F4-03, validator's minimization. No harness header.
//
// Build with optimization and -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, one MIN_CASE per build.
// bad() is written like the examples of compile_time_checks.adoc:66-69: a plain function whose
// only statement is one operation on constant operands under the default throwing policy.
// Every case overflows, so per C.CA.DIAG.1 (d) every case must be a build error.
// A case that builds is the violation: the program then runs it and returns 1.
//
// Expected values, by hand:
//   0  200 + 100 = 300 > 255                              (the page's own example, control)
//   1  2147483647 * 2 = 4294967294 > 2147483647           (signed multiplication, control)
//   2  2147483647 + 1 = 2147483648 > 2147483647           (signed addition)
//   3  -2147483648 - 1 = -2147483649 < -2147483648        (signed subtraction)
//   4  0 - 1 = -1 < 0                                     (unsigned subtraction)
//   5  4294967295 * 2 = 8589934590 > 4294967295           (unsigned multiplication)
//   6  10 % 0: the divisor is zero                        (signed modulo, C.CA.DIAG.1 (a))
//   7  10 / 0: the divisor is zero                        (signed division, control for 6)
//   8  2147483647 + 1 = 2147483648 > 2147483647           (signed addition, strict policy)

#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>

using namespace boost::safe_numbers;

#ifndef MIN_CASE
#  error "define MIN_CASE (0 to 8)"
#endif

#if MIN_CASE == 0
#  define MIN_TEXT "u8{200} + u8{100}"
u8 bad() { return u8{200U} + u8{100U}; }
#elif MIN_CASE == 1
#  define MIN_TEXT "i32{2147483647} * i32{2}"
i32 bad() { return i32{2147483647} * i32{2}; }
#elif MIN_CASE == 2
#  define MIN_TEXT "i32{2147483647} + i32{1}"
i32 bad() { return i32{2147483647} + i32{1}; }
#elif MIN_CASE == 3
#  define MIN_TEXT "i32{-2147483647 - 1} - i32{1}"
i32 bad() { return i32{-2147483647 - 1} - i32{1}; }
#elif MIN_CASE == 4
#  define MIN_TEXT "u32{0} - u32{1}"
u32 bad() { return u32{0U} - u32{1U}; }
#elif MIN_CASE == 5
#  define MIN_TEXT "u32{4294967295} * u32{2}"
u32 bad() { return u32{4294967295U} * u32{2U}; }
#elif MIN_CASE == 6
#  define MIN_TEXT "i32{10} % i32{0}"
i32 bad() { return i32{10} % i32{0}; }
#elif MIN_CASE == 7
#  define MIN_TEXT "i32{10} / i32{0}"
i32 bad() { return i32{10} / i32{0}; }
#elif MIN_CASE == 8
#  define MIN_TEXT "strict_i32{2147483647} + strict_i32{1}"
strict_i32 bad() { return strict_i32{2147483647} + strict_i32{1}; }
#else
#  error "unknown MIN_CASE"
#endif

// True while bad() runs, so an exit from inside it (the strict policy) can be reported.
static bool in_bad {false};

static void report_exit()
{
    if (in_bad)
    {
        std::printf("calls std::exit\n");
    }
}

int main()
{
    // Reaching main at all is the violation: the build should have stopped.
    std::printf("VIOLATION: %s was not diagnosed at build time; at runtime it ", MIN_TEXT);
    std::atexit(report_exit);

    try
    {
        in_bad = true;
        static_cast<void>(bad());
        in_bad = false;
    }
    catch (const std::exception& e)
    {
        in_bad = false;
        std::printf("throws \"%s\"\n", e.what());
        return 1;
    }

    std::printf("returns a value\n");
    return 1;
}
