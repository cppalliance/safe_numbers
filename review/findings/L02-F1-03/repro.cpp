// L02-F1-03: bitswap does not compile for any signed safe type.
//
// Without SN_CALL this TU is the control: bitswap on the unsigned types and byteswap on a signed
// type must build and return the reversed value. With -DSN_CALL=<1..5> it adds bitswap on
// i8, i16, i32, i64 or i128 and checks the value. run.sh builds every variant; a variant that
// does not build is the violation.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

namespace
{

int control()
{
    auto bad {0};
    if (bitswap(u8 {0x01U}) != u8 {0x80U} || bitswap(u32 {0x12345678U}) != u32 {0x1E6A2C48U} ||
        bitswap(u64 {UINT64_C(1)}) != u64 {UINT64_C(0x8000000000000000)})
    {
        std::printf("VIOLATION: control: bitswap on an unsigned type returned a wrong value\n");
        ++bad;
    }
    if (bitswap(u128 {boost::int128::uint128 {0U, 1U}}) != u128 {boost::int128::uint128 {UINT64_C(0x8000000000000000), 0U}})
    {
        std::printf("VIOLATION: control: bitswap(u128) returned a wrong value\n");
        ++bad;
    }
    if (byteswap(i32 {0x12345678}) != i32 {0x78563412})
    {
        std::printf("VIOLATION: control: byteswap(i32) returned a wrong value\n");
        ++bad;
    }
    return bad;
}

#ifdef SN_CALL

int probe()
{
    // Bit 0 moves to the sign bit: bitswap(1) is the minimum of the type.
#if SN_CALL == 1
    const auto ok {bitswap(i8 {1}) == std::numeric_limits<i8>::min() && bitswap(i8 {0x12}) == i8 {0x48}};
    const char* what {"bitswap(i8)"};
#elif SN_CALL == 2
    const auto ok {bitswap(i16 {1}) == std::numeric_limits<i16>::min() && bitswap(i16 {0x1234}) == i16 {0x2C48}};
    const char* what {"bitswap(i16)"};
#elif SN_CALL == 3
    const auto ok {bitswap(i32 {1}) == std::numeric_limits<i32>::min() && bitswap(i32 {0x12345678}) == i32 {0x1E6A2C48}};
    const char* what {"bitswap(i32)"};
#elif SN_CALL == 4
    const auto ok {bitswap(i64 {1}) == std::numeric_limits<i64>::min()};
    const char* what {"bitswap(i64)"};
#else
    const auto ok {bitswap(i128 {boost::int128::int128 {0, 1U}}) == std::numeric_limits<i128>::min()};
    const char* what {"bitswap(i128)"};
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
