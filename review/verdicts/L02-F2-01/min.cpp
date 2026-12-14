// L02-F2-01 validator minimization. No harness headers.
//
// Build: -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DOP=<1..6> [-DW=64]
//
// C.CA.DIAG.1 says each f() below must be a build error on GCC.
//   -DW=64  : control on u64 / i64. Expected: build error with the message in the comment.
//   default : the same expression on u128 / i128. Expected: the same build error.
// If the default form builds, main() prints VIOLATION and returns 1.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
using boost::int128::uint128;
using boost::int128::int128;

#ifndef OP
#  define OP 1
#endif
#ifndef W
#  define W 128
#endif

#if W == 64
using UT = u64;
using ST = i64;
using UB = std::uint64_t;
using SB = std::int64_t;
#else
using UT = u128;
using ST = i128;
using UB = uint128;
using SB = int128;
#endif

#if OP == 1
// expected: error "unsigned division by zero"
auto f() { return UT {UB {10U}} / UT {UB {0U}}; }
#elif OP == 2
// expected: error "signed modulo by zero"
auto f() { return ST {SB {10}} % ST {SB {0}}; }
#elif OP == 3
// expected: error "signed division overflow (min / -1)"
auto f() { return ST {std::numeric_limits<SB>::min()} / ST {SB {-1}}; }
#elif OP == 4
// expected: error "unsigned addition overflow"
auto f() { return UT {std::numeric_limits<UB>::max()} + UT {UB {1U}}; }
#elif OP == 5
// expected: error "div_ceil divisor is zero"
auto f() { return div_ceil(UT {UB {10U}}, UT {UB {0U}}); }
#elif OP == 6
// Not part of the claim: same table row as OP 4, same width.
// expected: error "unsigned subtraction underflow"
auto f() { return UT {UB {0U}} - UT {UB {1U}}; }
#else
#  error "OP must be 1..6"
#endif

int main()
{
    static_cast<void>(&f);
    std::printf("VIOLATION: OP=%d W=%d built with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT\n", OP, W);
    return 1;
}
