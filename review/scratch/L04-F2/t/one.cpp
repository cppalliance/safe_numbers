#include <boost/safe_numbers.hpp>
#include <limits>
using namespace boost::safe_numbers;
using b128u = boost::int128::uint128;
using b128i = boost::int128::int128;
constexpr u128 umax {std::numeric_limits<u128>::max()};
constexpr i128 imin {std::numeric_limits<i128>::min()};
constexpr u128 one {b128u {1U}};
constexpr u128 p127 {b128u {UINT64_C(0x8000000000000000), 0U}};
constexpr u128 odd_big {b128u {UINT64_C(0x7FFFFFFFFFFFFFFF), UINT64_MAX}};
#if SN_CASE == 0
constexpr auto r {gcd(umax, one)};
#elif SN_CASE == 1
constexpr auto r {gcd(umax, umax - one)};
#elif SN_CASE == 2
constexpr auto r {gcd(odd_big, u128 {b128u {3U}})};
#elif SN_CASE == 3
constexpr auto r {gcd(p127, umax)};
#elif SN_CASE == 4
constexpr auto r {gcd(i128 {std::numeric_limits<b128i>::max()}, i128 {b128i {1}})};
#elif SN_CASE == 5
constexpr auto r {lcm(u128 {b128u {UINT64_MAX}}, u128 {b128u {UINT64_MAX - 2U}})};
#elif SN_CASE == 6
constexpr auto r {isqrt(umax)};
#elif SN_CASE == 7
constexpr auto r {ipow(u128 {b128u {3U}}, u128 {b128u {80U}})};
#elif SN_CASE == 8
constexpr auto r {umax / u128 {b128u {3U}}};
#elif SN_CASE == 9
constexpr auto r {ilog10(umax)};
#elif SN_CASE == 10
constexpr auto r {remove_trailing_zeros(u128 {b128u {UINT64_C(5421010862427522170), UINT64_C(687399551400673280)}})};
#elif SN_CASE == 11
constexpr auto r {gcd(u64 {UINT64_MAX}, u64 {1U})};
#elif SN_CASE == 12
constexpr auto r {gcd(umax, u128 {b128u {2U}})};
#elif SN_CASE == 13
constexpr auto r {gcd(odd_big, one)};
#elif SN_CASE == 14
constexpr auto r {midpoint(umax, one)};
#elif SN_CASE == 15
constexpr auto r {gcd(u128 {b128u {UINT64_C(0x5555555555555555), UINT64_C(0x5555555555555555)}}, u128 {b128u {UINT64_C(0x2AAAAAAAAAAAAAAA), UINT64_C(0xAAAAAAAAAAAAAAAB)}})};
#endif
int main() {}
