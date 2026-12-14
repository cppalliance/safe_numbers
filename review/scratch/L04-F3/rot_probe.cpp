// rotl / rotr with s == INT_MIN: std::rotl(x, INT_MIN) is defined (INT_MIN % N == 0, so it returns x).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <bit>
#include <climits>
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;

#define ROW(T, B)                                                                                                    \
    std::printf("%-5s constant: std::rotl %d std::rotr %d | rotl %d rotr %d | rotl(INT_MIN+1) %d rotl(INT_MAX) %d\n", #T,      \
                static_cast<int>(SN_IS_CONSTANT(std::rotl(B {0x12}, INT_MIN))), static_cast<int>(SN_IS_CONSTANT(std::rotr(B {0x12}, INT_MIN))), \
                static_cast<int>(SN_IS_CONSTANT(rotl(T {B {0x12}}, INT_MIN))), static_cast<int>(SN_IS_CONSTANT(rotr(T {B {0x12}}, INT_MIN))),   \
                static_cast<int>(SN_IS_CONSTANT(rotl(T {B {0x12}}, INT_MIN + 1))), static_cast<int>(SN_IS_CONSTANT(rotl(T {B {0x12}}, INT_MAX))));

#define RUN(T, B)                                                                                                    \
    {                                                                                                                \
        const B x {sn::opaque(static_cast<B>(0x12))};                                                                \
        const int s {sn::opaque(INT_MIN)};                                                                           \
        std::printf("%-5s runtime rotl(x, INT_MIN) == std::rotl: %d\n", #T, static_cast<int>(static_cast<B>(rotl(T {x}, s)) == std::rotl(x, s))); \
        std::fflush(stdout);                                                                                         \
        std::printf("%-5s runtime rotr(x, INT_MIN) == std::rotr: %d\n", #T, static_cast<int>(static_cast<B>(rotr(T {x}, s)) == std::rotr(x, s))); \
        std::fflush(stdout);                                                                                         \
    }

int main(int argc, char** argv)
{
    ROW(u8, std::uint8_t) ROW(u16, std::uint16_t) ROW(u32, std::uint32_t) ROW(u64, std::uint64_t) ROW(sat_u32, std::uint32_t)
    std::printf("u128  constant: rotl %d rotr %d\n", static_cast<int>(SN_IS_CONSTANT(rotl(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN))),
                static_cast<int>(SN_IS_CONSTANT(rotr(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN))));
    std::fflush(stdout);
    const int which {argc > 1 ? argv[1][0] - '0' : 9};
    if (which == 0 || which == 9) { RUN(u8, std::uint8_t) }
    if (which == 1 || which == 9) { RUN(u16, std::uint16_t) }
    if (which == 2 || which == 9) { RUN(u32, std::uint32_t) }
    if (which == 3 || which == 9) { RUN(u64, std::uint64_t) }
    if (which == 4 || which == 9)
    {
        const u128 x {sn::opaque(boost::int128::uint128 {1U, 2U})};
        const int s {sn::opaque(INT_MIN)};
        std::printf("u128  runtime rotl(x, INT_MIN) == x: %d\n", static_cast<int>(rotl(x, s) == x));
        std::fflush(stdout);
        std::printf("u128  runtime rotr(x, INT_MIN) == x: %d\n", static_cast<int>(rotr(x, s) == x));
        std::fflush(stdout);
    }
    return 0;
}
