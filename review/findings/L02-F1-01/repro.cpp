// L02-F1-01: byteswap and the big-endian byte conversions do not compile for i128.
//
// Without SN_CALL this TU is the control: the same calls on i64 and on u128 must build and return
// the byte-reversed value. With -DSN_CALL=<1..6> it adds one call on i128 and checks its value.
// run.sh builds every variant; a variant that does not build is the violation.

#include <boost/safe_numbers.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>

using namespace boost::safe_numbers;

namespace
{

// 0x0102...0f10 as an i128, and its byte reversal 0x100f...0201.
constexpr boost::int128::int128 forward_bits {INT64_C(0x0102030405060708), UINT64_C(0x090a0b0c0d0e0f10)};
constexpr boost::int128::int128 reversed_bits {INT64_C(0x100f0e0d0c0b0a09), UINT64_C(0x0807060504030201)};

int control()
{
    auto bad {0};
    const i64 s {INT64_C(0x0102030405060708)};
    if (byteswap(s) != i64 {INT64_C(0x0807060504030201)} || to_be(s) != byteswap(s) || from_be(s) != byteswap(s))
    {
        std::printf("VIOLATION: control: i64 byteswap, to_be or from_be returned a wrong value\n");
        ++bad;
    }
    if (static_cast<unsigned>(to_be_bytes(s)[0]) != 0x01U)
    {
        std::printf("VIOLATION: control: to_be_bytes(i64) returned a wrong first byte\n");
        ++bad;
    }
    const u128 u {boost::int128::uint128 {UINT64_C(0x0102030405060708), UINT64_C(0x090a0b0c0d0e0f10)}};
    const u128 ur {boost::int128::uint128 {UINT64_C(0x100f0e0d0c0b0a09), UINT64_C(0x0807060504030201)}};
    if (byteswap(u) != ur || to_be(u) != ur || static_cast<unsigned>(to_be_bytes(u)[0]) != 0x01U)
    {
        std::printf("VIOLATION: control: u128 byteswap, to_be or to_be_bytes returned a wrong value\n");
        ++bad;
    }
    // The little-endian and native forms of i128 build on this target.
    const i128 x {forward_bits};
    if (to_le(x) != x || from_le(x) != x || static_cast<unsigned>(to_le_bytes(x)[0]) != 0x10U ||
        static_cast<unsigned>(to_ne_bytes(x)[0]) != 0x10U)
    {
        std::printf("VIOLATION: control: i128 to_le, from_le, to_le_bytes or to_ne_bytes returned a wrong value\n");
        ++bad;
    }
    return bad;
}

#ifdef SN_CALL

int probe()
{
    const i128 x {forward_bits};
    const i128 want {reversed_bits};
#if SN_CALL == 1
    const auto ok {byteswap(x) == want};
    const char* what {"byteswap(i128)"};
#elif SN_CALL == 2
    const auto ok {to_be(x) == want};
    const char* what {"to_be(i128)"};
#elif SN_CALL == 3
    const auto ok {from_be(x) == want};
    const char* what {"from_be(i128)"};
#elif SN_CALL == 4
    const auto bytes {to_be_bytes(x)};
    const auto ok {static_cast<unsigned>(bytes[0]) == 0x01U && static_cast<unsigned>(bytes[15]) == 0x10U};
    const char* what {"to_be_bytes(i128)"};
#elif SN_CALL == 5
    std::array<std::byte, 16> bytes {};
    for (std::size_t i {0}; i < 16; ++i)
    {
        bytes[i] = static_cast<std::byte>(i + 1U);
    }
    const auto ok {from_be_bytes<i128>(std::span<const std::byte, 16> {bytes}) == x};
    const char* what {"from_be_bytes<i128>(fixed extent)"};
#else
    std::array<std::byte, 16> bytes {};
    for (std::size_t i {0}; i < 16; ++i)
    {
        bytes[i] = static_cast<std::byte>(i + 1U);
    }
    const auto ok {from_be_bytes<i128>(std::span<const std::byte> {bytes}) == x};
    const char* what {"from_be_bytes<i128>(dynamic extent)"};
#endif
    if (!ok)
    {
        std::printf("VIOLATION: %s returned a wrong value\n", what);
        return 1;
    }
    return 0;
}

#endif

} // namespace

int main()
{
    auto bad {control()};
#ifdef SN_CALL
    bad += probe();
#endif
    return bad != 0 ? 1 : 0;
}
