// L02-F1-01, validator minimization. Public headers and the standard library only.
//
// Default build: the control. It must build, print nothing and return 0.
// -DSN_PROBE=<n> adds one call on i128 that the documented signatures admit:
//   1 byteswap        2 to_be, from_be     3 to_be_bytes     4 from_be_bytes
//   5 to_le, from_le  6 to_le_bytes        7 from_le_bytes   8 to_ne_bytes, from_ne_bytes
// Contract: every probe builds and returns 0. A probe that does not build is the violation.
// Expected values are literals: 0x0102...0f10 byte-reversed is 0x100f...0201.

#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/bit.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>

namespace sn = boost::safe_numbers;

// Supporting evidence only: the declared constraint admits i128 (the failure is in the body).
template <typename T>
constexpr bool byteswap_is_declared_for {requires (T v) { { sn::byteswap(v) } -> std::same_as<T>; }};

static_assert(byteswap_is_declared_for<sn::i64>);
static_assert(byteswap_is_declared_for<sn::u128>);
static_assert(byteswap_is_declared_for<sn::i128>);

constexpr sn::i128 fwd {boost::int128::int128 {INT64_C(0x0102030405060708), UINT64_C(0x090a0b0c0d0e0f10)}};
constexpr sn::i128 rev {boost::int128::int128 {INT64_C(0x100f0e0d0c0b0a09), UINT64_C(0x0807060504030201)}};

constexpr bool little {std::endian::native == std::endian::little};

int fail(const char* what)
{
    std::printf("VIOLATION: %s\n", what);
    return 1;
}

// The same calls on the other signed widths and on u128 work.
int control()
{
    auto bad {0};
    if (sn::byteswap(sn::i64 {INT64_C(0x0102030405060708)}) != sn::i64 {INT64_C(0x0807060504030201)})
    {
        bad += fail("control: byteswap(i64)");
    }
    // 0xFFFFFFFE reversed is 0xFEFFFFFF, which is -16777217.
    if (sn::byteswap(sn::i32 {-2}) != sn::i32 {-16777217})
    {
        bad += fail("control: byteswap(i32{-2})");
    }
    const sn::u128 ufwd {boost::int128::uint128 {UINT64_C(0x0102030405060708), UINT64_C(0x090a0b0c0d0e0f10)}};
    const sn::u128 urev {boost::int128::uint128 {UINT64_C(0x100f0e0d0c0b0a09), UINT64_C(0x0807060504030201)}};
    if (sn::byteswap(ufwd) != urev)
    {
        bad += fail("control: byteswap(u128)");
    }
    const auto ube {sn::to_be_bytes(ufwd)};
    if (static_cast<unsigned>(ube[0]) != 0x01U || static_cast<unsigned>(ube[15]) != 0x10U)
    {
        bad += fail("control: to_be_bytes(u128)");
    }
    const auto sbe {sn::to_be_bytes(sn::i64 {INT64_C(0x0102030405060708)})};
    if (static_cast<unsigned>(sbe[0]) != 0x01U || static_cast<unsigned>(sbe[7]) != 0x08U)
    {
        bad += fail("control: to_be_bytes(i64)");
    }
    return bad;
}

#ifdef SN_PROBE

// Bytes 01 02 ... 10, most significant first when read as big-endian.
constexpr auto ascending() -> std::array<std::byte, 16>
{
    std::array<std::byte, 16> a {};
    for (std::size_t i {0}; i < 16; ++i)
    {
        a[i] = static_cast<std::byte>(i + 1U);
    }
    return a;
}

int probe()
{
#if SN_PROBE == 1
    if (sn::byteswap(fwd) != rev)
    {
        return fail("byteswap(i128)");
    }
    // -2 is ff..fe; reversed it is fe ff..ff.
    const sn::i128 neg_rev {boost::int128::int128 {INT64_C(-72057594037927937), UINT64_C(0xffffffffffffffff)}};
    if (sn::byteswap(sn::i128 {boost::int128::int128 {-2}}) != neg_rev)
    {
        return fail("byteswap(i128{-2})");
    }
#elif SN_PROBE == 2
    if (sn::to_be(fwd) != (little ? rev : fwd) || sn::from_be(fwd) != (little ? rev : fwd))
    {
        return fail("to_be(i128) or from_be(i128)");
    }
#elif SN_PROBE == 3
    const auto b {sn::to_be_bytes(fwd)};
    if (static_cast<unsigned>(b[0]) != 0x01U || static_cast<unsigned>(b[15]) != 0x10U)
    {
        return fail("to_be_bytes(i128)");
    }
#elif SN_PROBE == 4
    const auto a {ascending()};
    if (sn::from_be_bytes<sn::i128>(std::span<const std::byte, 16> {a}) != fwd ||
        sn::from_be_bytes<sn::i128>(std::span<const std::byte> {a}) != fwd)
    {
        return fail("from_be_bytes<i128>");
    }
#elif SN_PROBE == 5
    if (sn::to_le(fwd) != (little ? fwd : rev) || sn::from_le(fwd) != (little ? fwd : rev))
    {
        return fail("to_le(i128) or from_le(i128)");
    }
#elif SN_PROBE == 6
    const auto b {sn::to_le_bytes(fwd)};
    if (static_cast<unsigned>(b[0]) != 0x10U || static_cast<unsigned>(b[15]) != 0x01U)
    {
        return fail("to_le_bytes(i128)");
    }
#elif SN_PROBE == 7
    const auto a {ascending()};
    if (sn::from_le_bytes<sn::i128>(std::span<const std::byte, 16> {a}) != rev ||
        sn::from_le_bytes<sn::i128>(std::span<const std::byte> {a}) != rev)
    {
        return fail("from_le_bytes<i128>");
    }
#else
    const auto b {sn::to_ne_bytes(fwd)};
    if (static_cast<unsigned>(b[little ? 0 : 15]) != 0x10U ||
        sn::from_ne_bytes<sn::i128>(std::span<const std::byte, 16> {b}) != fwd)
    {
        return fail("to_ne_bytes(i128) or from_ne_bytes<i128>");
    }
#endif
    return 0;
}

#endif

int main()
{
    auto bad {control()};
#ifdef SN_PROBE
    bad += probe();
#endif
    return bad != 0 ? 1 : 0;
}
