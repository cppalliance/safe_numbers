// L04-F3-02 validator minimization. No harness headers.
//
// Expected, by hand: INT_MIN == -2^31 and N in {8, 32, 128} divides 2^31, so r = INT_MIN % N == 0
// and std::rotl(x, INT_MIN) == std::rotr(x, INT_MIN) == x ([bit.rotate], no precondition on s).
//
// Default build: runtime calls with counts the optimizer cannot see. Exit 0 if every call returns
// x, 1 on a wrong value. Under UBSan the process aborts with a report instead.
// -DMIN_CONSTEXPR=1..6: adds one constexpr use of the library call. The contract says it must build.

#include <boost/safe_numbers.hpp>
#include <bit>
#include <climits>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

// Reference: the std:: functions are constant expressions for INT_MIN and return x
static_assert(std::rotl(std::uint8_t {0x12U}, INT_MIN) == 0x12U);
static_assert(std::rotr(std::uint8_t {0x12U}, INT_MIN) == 0x12U);
static_assert(std::rotl(std::uint32_t {0x12U}, INT_MIN) == 0x12U);
static_assert(std::rotr(std::uint32_t {0x12U}, INT_MIN) == 0x12U);

// Controls: the neighboring count works in the library. (INT_MIN + 1) % 32 == -31, so
// rotl is a left rotation by 1 and rotr is a right rotation by 1.
static_assert(static_cast<std::uint32_t>(rotl(u32 {0x12U}, INT_MIN + 1)) == 0x24U);
static_assert(static_cast<std::uint32_t>(rotr(u32 {0x12U}, INT_MIN + 1)) == 0x09U);
static_assert(static_cast<std::uint32_t>(rotl(u32 {0x12U}, INT_MAX)) == 0x09U);
static_assert(static_cast<std::uint32_t>(rotl(u32 {0x12U}, -32)) == 0x12U);

#if MIN_CONSTEXPR == 1
static_assert(static_cast<std::uint32_t>(rotl(u32 {0x12U}, INT_MIN)) == 0x12U);
#elif MIN_CONSTEXPR == 2
static_assert(static_cast<std::uint32_t>(rotr(u32 {0x12U}, INT_MIN)) == 0x12U);
#elif MIN_CONSTEXPR == 3
static_assert(static_cast<std::uint8_t>(rotl(u8 {0x12U}, INT_MIN)) == 0x12U);
#elif MIN_CONSTEXPR == 4
static_assert(static_cast<std::uint8_t>(rotr(u8 {0x12U}, INT_MIN)) == 0x12U);
#elif MIN_CONSTEXPR == 5
static_assert(rotl(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN) == u128 {boost::int128::uint128 {1U, 2U}});
#elif MIN_CONSTEXPR == 6
static_assert(rotr(u128 {boost::int128::uint128 {1U, 2U}}, INT_MIN) == u128 {boost::int128::uint128 {1U, 2U}});
#endif

int main()
{
    volatile int vs {INT_MIN};
    volatile std::uint32_t vx {0x12U};
    const int s {vs};
    const std::uint32_t x {vx};

    int bad {};

    const auto l32 {static_cast<std::uint32_t>(rotl(u32 {x}, s))};
    std::printf("rotl(u32{0x12}, INT_MIN) = 0x%x (expected 0x12)\n", static_cast<unsigned>(l32));
    bad += l32 != 0x12U;

    const auto r32 {static_cast<std::uint32_t>(rotr(u32 {x}, s))};
    std::printf("rotr(u32{0x12}, INT_MIN) = 0x%x (expected 0x12)\n", static_cast<unsigned>(r32));
    bad += r32 != 0x12U;

    const auto l8 {static_cast<std::uint8_t>(rotl(u8 {static_cast<std::uint8_t>(x)}, s))};
    std::printf("rotl(u8{0x12}, INT_MIN) = 0x%x (expected 0x12)\n", static_cast<unsigned>(l8));
    bad += l8 != 0x12U;

    const u128 w {boost::int128::uint128 {1U, x}};
    const auto l128 {rotl(w, s)};
    std::printf("rotl(u128{2^64 + 0x12}, INT_MIN) %s x\n", l128 == w ? "==" : "!=");
    bad += !(l128 == w);

    const auto r128 {rotr(w, s)};
    std::printf("rotr(u128{2^64 + 0x12}, INT_MIN) %s x\n", r128 == w ? "==" : "!=");
    bad += !(r128 == w);

    if (bad != 0)
    {
        std::printf("VIOLATION: %d wrong value(s)\n", bad);
        return 1;
    }
    std::printf("runtime values correct\n");
    return 0;
}
