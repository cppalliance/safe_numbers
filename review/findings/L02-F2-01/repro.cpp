// L02-F2-01: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, constant operands that make a
// u128 / i128 operation fail are not diagnosed, although the same constants on u64 / i64 are.
//
// One case per build: -DSN_CASE=<n> selects the operation, -DSN_TWIN=1 selects the 64-bit
// twin (must fail to build when the checks are active), -DSN_TWIN=0 the 128-bit form.
// A build of the 128-bit form that succeeds prints VIOLATION and returns 1.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

using U = boost::int128::uint128;
using I = boost::int128::int128;

#ifndef SN_CASE
#  define SN_CASE 1
#endif
#ifndef SN_TWIN
#  define SN_TWIN 0
#endif

#define SN_EXECUTE 1

#if SN_CASE == 1
#  define SN_MSG "unsigned division by zero"
#  define SN_NARROW u64 {10U} / u64 {0U}
#  define SN_WIDE u128 {U {10U}} / u128 {U {0U}}
#elif SN_CASE == 2
#  define SN_MSG "unsigned modulo by zero"
#  define SN_NARROW u64 {10U} % u64 {0U}
#  define SN_WIDE u128 {U {10U}} % u128 {U {0U}}
#elif SN_CASE == 3
#  define SN_MSG "signed division by zero"
#  define SN_NARROW i64 {10} / i64 {0}
#  define SN_WIDE i128 {I {10}} / i128 {I {0}}
#elif SN_CASE == 4
#  define SN_MSG "signed modulo by zero"
#  define SN_NARROW i64 {10} % i64 {0}
#  define SN_WIDE i128 {I {10}} % i128 {I {0}}
#elif SN_CASE == 5
#  define SN_MSG "signed division overflow (min / -1)"
#  define SN_NARROW i64 {INT64_MIN} / i64 {-1}
#  define SN_WIDE i128 {std::numeric_limits<I>::min()} / i128 {I {-1}}
#elif SN_CASE == 6
#  define SN_MSG "signed modulo overflow (min % -1)"
#  define SN_NARROW i64 {INT64_MIN} % i64 {-1}
#  define SN_WIDE i128 {std::numeric_limits<I>::min()} % i128 {I {-1}}
#elif SN_CASE == 7
#  define SN_MSG "unsigned addition overflow"
#  define SN_NARROW u64 {UINT64_MAX} + u64 {1U}
#  define SN_WIDE u128 {std::numeric_limits<U>::max()} + u128 {U {1U}}
#elif SN_CASE == 8
#  define SN_MSG "unsigned division by zero"
#  define SN_NARROW sat_u64 {10U} / sat_u64 {0U}
#  define SN_WIDE sat_u128 {U {10U}} / sat_u128 {U {0U}}
#elif SN_CASE == 9
#  define SN_MSG "unsigned division by zero"
#  define SN_NARROW overflowing_div(u64 {10U}, u64 {0U}).first
#  define SN_WIDE overflowing_div(u128 {U {10U}}, u128 {U {0U}}).first
#elif SN_CASE == 10
// strict exits at runtime, so the expression is not executed here
#  undef SN_EXECUTE
#  define SN_EXECUTE 0
#  define SN_MSG "unsigned division by zero"
#  define SN_NARROW strict_u64 {10U} / strict_u64 {0U}
#  define SN_WIDE strict_u128 {U {10U}} / strict_u128 {U {0U}}
#elif SN_CASE == 11
#  undef SN_EXECUTE
#  define SN_EXECUTE 0
#  define SN_MSG "unsigned addition overflow"
#  define SN_NARROW strict_u64 {UINT64_MAX} + strict_u64 {1U}
#  define SN_WIDE strict_u128 {std::numeric_limits<U>::max()} + strict_u128 {U {1U}}
#elif SN_CASE == 12
// div_ceil is noexcept, so the expression is not executed here
#  undef SN_EXECUTE
#  define SN_EXECUTE 0
#  define SN_MSG "div_ceil divisor is zero"
#  define SN_NARROW div_ceil(u64 {10U}, u64 {0U})
#  define SN_WIDE div_ceil(u128 {U {10U}}, u128 {U {0U}})
#else
#  error "SN_CASE must be 1..12"
#endif

#if SN_TWIN
#  define SN_EXPR SN_NARROW
#else
#  define SN_EXPR SN_WIDE
#endif

#define SN_STR2(...) #__VA_ARGS__
#define SN_STR(...) SN_STR2(__VA_ARGS__)

// Constant operands in runtime code: the form the docs show (u32 bad_div() { return u32{10} / u32{0}; }).
[[gnu::noinline]] auto operation()
{
    return SN_EXPR;
}

int main()
{
    std::printf("VIOLATION: case %d: `%s` built with the compile-time checks on; no \"%s\" build error", SN_CASE, SN_STR(SN_EXPR), SN_MSG);
    if (SN_EXECUTE)
    {
        try
        {
            const auto r {operation()};
            static_cast<void>(r);
            std::printf("; at runtime it returned\n");
        }
        catch (const std::exception& e)
        {
            std::printf("; at runtime it threw \"%s\"\n", e.what());
        }
    }
    else
    {
        static_cast<void>(&operation);
        std::printf("\n");
    }
    return 1;
}
