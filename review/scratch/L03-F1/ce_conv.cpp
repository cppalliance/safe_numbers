// Constant evaluation vs runtime for conversions, literals and byte conversions.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
using boost::int128::uint128;
using boost::int128::int128;

// in range: constant and value-preserving
static_assert(static_cast<std::uint8_t>(u16 {255}) == 255);
static_assert(static_cast<std::uint8_t>(u128 {uint128 {0, 255}}) == 255);
static_assert(static_cast<std::uint64_t>(u128 {uint128 {0, UINT64_MAX}}) == UINT64_MAX);
static_assert(static_cast<std::int8_t>(i16 {-128}) == -128);
static_assert(static_cast<std::int8_t>(i128 {int128 {-1, static_cast<std::uint64_t>(-128)}}) == -128);
static_assert(static_cast<std::int64_t>(i128 {int128 {-1, UINT64_C(0x8000000000000000)}}) == INT64_MIN);
static_assert(static_cast<std::int64_t>(i128 {int128 {0, UINT64_C(0x7FFFFFFFFFFFFFFF)}}) == INT64_MAX);
static_assert(static_cast<unsigned __int128>(u128 {uint128 {5, 7}}) == ((static_cast<unsigned __int128>(5) << 64) | 7));
static_assert(static_cast<__int128>(i128 {int128 {-1, UINT64_MAX}}) == -1);
static_assert(static_cast<std::uint8_t>(sat_u16 {255}) == 255);
static_assert(static_cast<std::uint8_t>(strict_u16 {255}) == 255);

// out of range: not a constant expression (compile error by contract), for every policy form
static_assert(!SN_IS_CONSTANT(static_cast<std::uint8_t>(u16 {256})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint8_t>(sat_u16 {256})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint8_t>(strict_u16 {256})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint16_t>(u32 {65536})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint32_t>(u64 {UINT64_C(4294967296)})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint64_t>(u128 {uint128 {1, 0}})));
static_assert(!SN_IS_CONSTANT(static_cast<std::uint8_t>(u128 {uint128 {1, 5}})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(i16 {128})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(i16 {-129})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(sat_i16 {-129})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(strict_i16 {-129})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int32_t>(i64 {INT64_C(2147483648)})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int32_t>(i64 {INT64_C(-2147483649)})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int64_t>(i128 {int128 {0, UINT64_C(0x8000000000000000)}})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int64_t>(i128 {int128 {-1, UINT64_C(0x7FFFFFFFFFFFFFFF)}})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int64_t>(i128 {int128 {1, 5}})));
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(i128 {int128 {-2, static_cast<std::uint64_t>(-5)}})));

// bounded
static_assert(static_cast<std::uint8_t>(bounded_uint<0U, 1000U> {255}) == 255);
static_assert(!SN_IS_CONSTANT(static_cast<std::uint8_t>(bounded_uint<0U, 1000U> {256})));
static_assert(!SN_IS_CONSTANT(static_cast<u8>(bounded_uint<0U, 1000U> {256})));
static_assert(static_cast<u8>(bounded_uint<0U, 1000U> {255}) == u8 {255});
static_assert(static_cast<std::int8_t>(bounded_int<-1000, 1000> {-128}) == -128);
static_assert(!SN_IS_CONSTANT(static_cast<std::int8_t>(bounded_int<-1000, 1000> {-129})));
static_assert(!SN_IS_CONSTANT(static_cast<i8>(bounded_int<-1000, 1000> {128})));
static_assert(!SN_IS_CONSTANT(bounded_uint<10U, 20U> {std::uint8_t {9}}));
static_assert(!SN_IS_CONSTANT(bounded_uint<10U, 20U> {std::uint8_t {21}}));
static_assert(SN_IS_CONSTANT(bounded_uint<10U, 20U> {std::uint8_t {20}}));

// literals
static_assert(255_u8 == u8 {255});
static_assert(!SN_IS_CONSTANT(256_u8));
static_assert(65535_u16 == u16 {65535});
static_assert(!SN_IS_CONSTANT(65536_u16));
static_assert(4294967295_u32 == u32 {4294967295U});
static_assert(!SN_IS_CONSTANT(4294967296_u32));
static_assert(18446744073709551615_u64 == u64 {UINT64_MAX});
static_assert(127_i8 == i8 {127});
static_assert(!SN_IS_CONSTANT(128_i8));
static_assert(!SN_IS_CONSTANT(-128_i8));
static_assert(-127_i8 == i8 {-127});
static_assert(32767_i16 == i16 {32767});
static_assert(!SN_IS_CONSTANT(32768_i16));
static_assert(2147483647_i32 == i32 {INT32_MAX});
static_assert(!SN_IS_CONSTANT(2147483648_i32));
static_assert(9223372036854775807_i64 == i64 {INT64_MAX});
static_assert(!SN_IS_CONSTANT(9223372036854775808_i64));
static_assert(0xFF_u8 == u8 {255});
static_assert(0b1111'1111_u8 == u8 {255});
static_assert(!SN_IS_CONSTANT(0x100_u8));
static_assert(0x7F_i8 == i8 {127});
static_assert(!SN_IS_CONSTANT(0x80_i8));
static_assert(340282366920938463463374607431768211455_u128 == u128 {uint128 {UINT64_MAX, UINT64_MAX}});
static_assert(!SN_IS_CONSTANT(340282366920938463463374607431768211456_u128));
static_assert(170141183460469231731687303715884105727_i128 == i128 {int128 {INT64_MAX, UINT64_MAX}});
static_assert(!SN_IS_CONSTANT(170141183460469231731687303715884105728_i128));
static_assert(-170141183460469231731687303715884105727_i128 == i128 {int128 {INT64_MIN, 1}});
static_assert(static_cast<float>(3.14_f32) == 3.14f);
static_assert(!SN_IS_CONSTANT(1e39_f32));
static_assert(!SN_IS_CONSTANT(1e400_f64));
static_assert(static_cast<double>(1e39_f64) == 1e39);

int main()
{
    std::printf("ok\n");
    return 0;
}
