// L05-F2-04: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT and GCC AddressSanitizer, a valid
// absolute-difference call with constant operands is a build error ("unsigned subtraction
// underflow"), although the subtraction that would underflow is on the branch that the
// operands do not select.
//
// SN_CASE selects one call (1 to 4). Every call is valid: the exact result is representable and
// no operation that runs can fail. The program returns 0 when the result is the exact one.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

#ifndef SN_CASE
#  error "define SN_CASE (1 to 4); see run.sh"
#endif

namespace
{

// The same expression as boost::safe_numbers::abs_diff (integer_utilities.hpp:169), in user code.
constexpr auto distance(const u64 a, const u64 b) -> u64
{
    return a > b ? a - b : b - a;
}

template <typename T>
[[gnu::noinline]] auto check(const T got, const T want, const char* what) -> int
{
    if (got != want)
    {
        std::printf("VIOLATION: %s returned a wrong value\n", what);
        return 1;
    }
    std::printf("ok: %s\n", what);
    return 0;
}

} // namespace

int main()
{
#if SN_CASE == 1
    return check(abs_diff(0_u32, 5_u32), 5_u32, "abs_diff(0_u32, 5_u32) == 5");
#elif SN_CASE == 2
    return check(abs_diff(std::numeric_limits<u8>::min(), std::numeric_limits<u8>::max()), u8 {std::uint8_t {255}},
                 "abs_diff(numeric_limits<u8>::min(), numeric_limits<u8>::max()) == 255");
#elif SN_CASE == 3
    return check(distance(0_u64, 7_u64), 7_u64, "user function: a > b ? a - b : b - a with (0_u64, 7_u64) == 7");
#elif SN_CASE == 4
    return check(abs_diff(std::numeric_limits<strict_u16>::min(), std::numeric_limits<strict_u16>::max()),
                 strict_u16 {std::uint16_t {65535}},
                 "abs_diff(numeric_limits<strict_u16>::min(), numeric_limits<strict_u16>::max()) == 65535");
#else
#  error "SN_CASE must be 1 to 4"
#endif
}
