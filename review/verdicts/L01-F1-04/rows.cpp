// Validator check for L01-F1-04: one direct static_assert per claimed row, selected with -DROW=n.
// A build failure is the observation; the compiler's note names the cause.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <system_error>

using namespace boost::safe_numbers;

template <class T>
constexpr auto len(const T value, const int base) -> int
{
    char buf[140] {};
    const auto r {boost::charconv::to_chars(buf, buf + 139, value, base)};
    return r.ec == std::errc {} ? static_cast<int>(r.ptr - buf) : -1;
}

using raw_u128 = boost::int128::uint128;
using raw_i128 = boost::int128::int128;

#if ROW == 1
static_assert(len(u8 {std::uint8_t {128}}, 2) == 8);
#elif ROW == 2
static_assert(len(i8 {std::int8_t {-128}}, 2) == 9);
#elif ROW == 3
static_assert(len(u16 {std::uint16_t {32768}}, 2) == 16);
#elif ROW == 4
static_assert(len(i16 {std::int16_t {-32768}}, 2) == 17);
#elif ROW == 5
static_assert(len(u32 {std::uint32_t {0x80000000U}}, 2) == 32);
#elif ROW == 6
static_assert(len(i32 {std::int32_t {INT32_MIN}}, 2) == 33);
#elif ROW == 7
static_assert(len(u64 {std::uint64_t {UINT64_MAX}}, 2) == 64);
#elif ROW == 8
static_assert(len(i64 {std::int64_t {INT64_MIN}}, 2) == 65);
#elif ROW == 9
static_assert(len(u128 {raw_u128 {UINT64_MAX, UINT64_MAX}}, 2) == 128);
#elif ROW == 10
static_assert(len(i128 {raw_i128 {INT64_MIN, 0}}, 2) == 129);
#elif ROW == 11
static_assert(len(sat_u8 {std::uint8_t {200}}, 2) == 8);
#elif ROW == 12
// Lowest unsigned value that fills the buffer for u64
static_assert(len(u64 {std::uint64_t {0x8000000000000000ULL}}, 2) == 64);
#elif ROW == 100
// Controls: top bit clear, every width, 128-bit included
static_assert(len(u8 {std::uint8_t {127}}, 2) == 7);
static_assert(len(i8 {std::int8_t {-127}}, 2) == 8);
static_assert(len(i8 {std::int8_t {127}}, 2) == 7);
static_assert(len(u16 {std::uint16_t {32767}}, 2) == 15);
static_assert(len(u32 {std::uint32_t {0x7FFFFFFFU}}, 2) == 31);
static_assert(len(u64 {std::uint64_t {INT64_MAX}}, 2) == 63);
static_assert(len(i64 {std::int64_t {INT64_MIN + 1}}, 2) == 64);
static_assert(len(u128 {raw_u128 {static_cast<std::uint64_t>(INT64_MAX), UINT64_MAX}}, 2) == 127);
static_assert(len(i128 {raw_i128 {INT64_MAX, UINT64_MAX}}, 2) == 127);
static_assert(len(i128 {raw_i128 {INT64_MIN, 1}}, 2) == 128);
// Controls: other bases with every bit used
static_assert(len(u8 {std::uint8_t {255}}, 4) == 4);
static_assert(len(u8 {std::uint8_t {255}}, 8) == 3);
static_assert(len(u8 {std::uint8_t {255}}, 10) == 3);
static_assert(len(u8 {std::uint8_t {255}}, 16) == 2);
static_assert(len(u8 {std::uint8_t {255}}, 3) == 6);
static_assert(len(i8 {std::int8_t {-128}}, 4) == 5);
static_assert(len(u128 {raw_u128 {UINT64_MAX, UINT64_MAX}}, 4) == 64);
static_assert(len(u128 {raw_u128 {UINT64_MAX, UINT64_MAX}}, 16) == 32);
static_assert(len(i128 {raw_i128 {INT64_MIN, 0}}, 16) == 33);
#endif

int main()
{
    return 0;
}
