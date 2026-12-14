// Probe: which to_chars calls are constant expressions, per compiler
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;

template <class T, class B>
constexpr int digits_written(const B raw, const int base)
{
    char buf[140] {};
    const auto r {boost::charconv::to_chars(buf, buf + 139, T {raw}, base)};
    return r.ec == std::errc {} ? static_cast<int>(r.ptr - buf) : -1;
}

template <class T, class B>
constexpr bool parse_ok(const char* text, const int n, const int base, const B want)
{
    T v {B {}};
    const auto r {boost::charconv::from_chars(text, text + n, v, base)};
    return r.ec == std::errc {} && static_cast<B>(v) == want;
}

#define ROW(T, B, raw, base) std::printf("%-6s %-28s base %2d: constant=%d runtime_len=%d\n", #T, #raw, base, static_cast<int>(SN_IS_CONSTANT(digits_written<T, B>(raw, base))), digits_written<T, B>(raw, base))

int main()
{
    ROW(u8, std::uint8_t, 127, 2);
    ROW(u8, std::uint8_t, 128, 2);
    ROW(u8, std::uint8_t, 255, 2);
    ROW(u8, std::uint8_t, 255, 3);
    ROW(u8, std::uint8_t, 255, 4);
    ROW(u8, std::uint8_t, 255, 8);
    ROW(u8, std::uint8_t, 255, 10);
    ROW(u8, std::uint8_t, 255, 16);
    ROW(u8, std::uint8_t, 255, 32);
    ROW(u8, std::uint8_t, 255, 36);
    ROW(i8, std::int8_t, -127, 2);
    ROW(i8, std::int8_t, -128, 2);
    ROW(i8, std::int8_t, 127, 2);
    ROW(u16, std::uint16_t, 32767, 2);
    ROW(u16, std::uint16_t, 32768, 2);
    ROW(i16, std::int16_t, -32768, 2);
    ROW(u32, std::uint32_t, 0x7fffffffU, 2);
    ROW(u32, std::uint32_t, 0x80000000U, 2);
    ROW(i32, std::int32_t, INT32_MIN, 2);
    ROW(u64, std::uint64_t, UINT64_MAX, 2);
    ROW(u64, std::uint64_t, UINT64_MAX, 10);
    ROW(i64, std::int64_t, INT64_MIN, 2);
    ROW(u128, boost::int128::uint128, (boost::int128::uint128 {UINT64_MAX, UINT64_MAX}), 2);
    ROW(u128, boost::int128::uint128, (boost::int128::uint128 {INT64_MAX, UINT64_MAX}), 2);
    ROW(u128, boost::int128::uint128, (boost::int128::uint128 {UINT64_MAX, UINT64_MAX}), 10);
    ROW(u128, boost::int128::uint128, (boost::int128::uint128 {UINT64_MAX, UINT64_MAX}), 16);
    ROW(i128, boost::int128::int128, (boost::int128::int128 {INT64_MIN, 0}), 2);
    ROW(i128, boost::int128::int128, (boost::int128::int128 {INT64_MIN, 0}), 10);
    std::printf("from_chars constant: u8 \"11111111\" base 2: %d, u128 max base 10: %d, i8 \"-128\": %d\n",
                static_cast<int>(SN_IS_CONSTANT(parse_ok<u8, std::uint8_t>("11111111", 8, 2, 255))),
                static_cast<int>(SN_IS_CONSTANT(parse_ok<u128, boost::int128::uint128>("340282366920938463463374607431768211455", 39, 10, (boost::int128::uint128 {UINT64_MAX, UINT64_MAX})))),
                static_cast<int>(SN_IS_CONSTANT(parse_ok<i8, std::int8_t>("-128", 4, 10, -128))));
    return 0;
}
