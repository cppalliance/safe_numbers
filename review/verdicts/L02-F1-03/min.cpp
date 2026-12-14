// L02-F1-03 minimized: bitswap on a signed safe integer does not compile.
//
// No macro: control TU. It must build and exit 0.
// -DSN_SIGNED=<8|16|32|64|128>: adds exactly one bitswap call on iN.
// Per bit.adoc:174 that call is valid, so the TU must still build and exit 0.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bit.hpp>
#include <boost/safe_numbers/limits.hpp>

#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

// Supporting evidence only (not the oracle): the declared interface admits the signed types,
// unlike rotl, which the same page declares for unsigned types only.
template <typename T>
concept has_bitswap = requires (T v) { bitswap(v); };

template <typename T>
concept has_byteswap = requires (T v) { byteswap(v); };

template <typename T>
concept has_rotl = requires (T v) { rotl(v, 1); };

static_assert(has_bitswap<i8> && has_bitswap<i16> && has_bitswap<i32> && has_bitswap<i64> && has_bitswap<i128>);
static_assert(has_byteswap<i32>);
static_assert(has_rotl<u32> && !has_rotl<i32>);

int main()
{
    auto bad {0};

    // Control: literal values, checked by hand and by expected.cpp.
    if (bitswap(u8 {0x01U}) != u8 {0x80U})
    {
        std::printf("VIOLATION: control bitswap(u8{1})\n");
        ++bad;
    }
    if (bitswap(u32 {0x12345678U}) != u32 {0x1E6A2C48U})
    {
        std::printf("VIOLATION: control bitswap(u32{0x12345678})\n");
        ++bad;
    }
    if (byteswap(i32 {0x12345678}) != i32 {0x78563412})
    {
        std::printf("VIOLATION: control byteswap(i32{0x12345678})\n");
        ++bad;
    }

    // The signed operands and expected results build in the control as well.
    const i8 a8 {1};
    const i16 a16 {1};
    const i32 a32 {0x12345678};
    const i64 a64 {1};
    const i128 a128 {boost::int128::int128 {1}};
    const i8 e8 {std::numeric_limits<i8>::min()};
    const i16 e16 {std::numeric_limits<i16>::min()};
    const i32 e32 {0x1E6A2C48};
    const i64 e64 {std::numeric_limits<i64>::min()};
    const i128 e128 {std::numeric_limits<i128>::min()};
    if (a8 == e8 || a16 == e16 || a32 == e32 || a64 == e64 || a128 == e128)
    {
        std::printf("VIOLATION: control operands\n");
        ++bad;
    }

#ifdef SN_SIGNED
#if SN_SIGNED == 8
    const auto ok {bitswap(a8) == e8};
#elif SN_SIGNED == 16
    const auto ok {bitswap(a16) == e16};
#elif SN_SIGNED == 32
    const auto ok {bitswap(a32) == e32};
#elif SN_SIGNED == 64
    const auto ok {bitswap(a64) == e64};
#else
    const auto ok {bitswap(a128) == e128};
#endif
    if (!ok)
    {
        std::printf("VIOLATION: signed bitswap returned a wrong value\n");
        ++bad;
    }
#endif

    return bad != 0 ? 1 : 0;
}
