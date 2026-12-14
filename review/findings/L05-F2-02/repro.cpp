// L05-F2-02: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, a constant operation on u128 or i128
// that fails at runtime is not diagnosed, although the same operation on a 64-bit type is.
//
// SN_CASE selects the operation (1 to 10). SN_WIDE selects the type: 0 is the 64-bit control,
// 1 is the 128-bit form. Every operand is a compile-time constant written at the call site, as in
// the examples of compile_time_checks.adoc:66-69. The contract (C.CA.DIAG.1) requires a build
// error, so a successful build of a 128-bit form is the violation; run.sh reports it.
// When the program does build it shows what happens at runtime: the operation fails.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace boost::safe_numbers;

#ifndef SN_CASE
#  error "define SN_CASE (1 to 10) and SN_WIDE (0 or 1); see run.sh"
#endif

#if SN_WIDE
using ub = boost::int128::uint128;
using sb = boost::int128::int128;
using U = u128;
using S = i128;
using strict_U = strict_u128;
#  define SN_TYPES "u128/i128"
#else
using ub = std::uint64_t;
using sb = std::int64_t;
using U = u64;
using S = i64;
using strict_U = strict_u64;
#  define SN_TYPES "u64/i64"
#endif

namespace
{

#if SN_CASE == 1
#  define SN_WHAT "U{10} / U{0}"
auto bad() { return U {ub {10U}} / U {ub {0U}}; }
#elif SN_CASE == 2
#  define SN_WHAT "U{10} % U{0}"
auto bad() { return U {ub {10U}} % U {ub {0U}}; }
#elif SN_CASE == 3
#  define SN_WHAT "S{10} / S{0}"
auto bad() { return S {sb {10}} / S {sb {0}}; }
#elif SN_CASE == 4
#  define SN_WHAT "S{10} % S{0}"
auto bad() { return S {sb {10}} % S {sb {0}}; }
#elif SN_CASE == 5
#  define SN_WHAT "S{MIN} / S{-1}"
auto bad() { return S {std::numeric_limits<sb>::min()} / S {sb {-1}}; }
#elif SN_CASE == 6
#  define SN_WHAT "S{MIN} % S{-1}"
auto bad() { return S {std::numeric_limits<sb>::min()} % S {sb {-1}}; }
#elif SN_CASE == 7
#  define SN_WHAT "U{MAX} + U{1}"
auto bad() { return U {std::numeric_limits<ub>::max()} + U {ub {1U}}; }
#elif SN_CASE == 8
#  define SN_WHAT "strict_U{10} / strict_U{0}"
auto bad() { return strict_U {ub {10U}} / strict_U {ub {0U}}; }
#elif SN_CASE == 9
#  define SN_WHAT "saturating_div(S{10}, S{0})"
auto bad() { return saturating_div(S {sb {10}}, S {sb {0}}); }
#elif SN_CASE == 10
#  define SN_WHAT "overflowing_mod(U{10}, U{0})"
auto bad() { return overflowing_mod(U {ub {10U}}, U {ub {0U}}).first; }
#else
#  error "SN_CASE must be 1 to 10"
#endif

void at_exit_report()
{
    std::printf("runtime: %s on %s ended the process through std::exit\n", SN_WHAT, SN_TYPES);
}

} // namespace

int main()
{
    std::atexit(at_exit_report);
    try
    {
        static_cast<void>(bad());
        std::printf("runtime: %s on %s returned a value\n", SN_WHAT, SN_TYPES);
    }
    catch (const std::exception& e)
    {
        std::printf("runtime: %s on %s threw \"%s\"\n", SN_WHAT, SN_TYPES, e.what());
    }
    std::fflush(stdout);
    std::_Exit(0);
}
