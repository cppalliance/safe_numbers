// Basis selection at the width frontiers (C.BOUNDED.TYPE.1) and bounds of mixed builtin types.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <type_traits>
using namespace boost::safe_numbers;
using boost::int128::int128;
using boost::int128::uint128;

template <class T, class B>
constexpr bool basis_is {std::is_same_v<typename T::basis_type, B>};

static_assert(basis_is<bounded_uint<0U, 255U>, u8>);
static_assert(basis_is<bounded_uint<0U, 256U>, u16>);
static_assert(basis_is<bounded_uint<254U, 255U>, u8>);
static_assert(basis_is<bounded_uint<255U, 256U>, u16>);
static_assert(basis_is<bounded_uint<0U, 65535U>, u16>);
static_assert(basis_is<bounded_uint<0U, 65536U>, u32>);
static_assert(basis_is<bounded_uint<0U, 4294967295U>, u32>);
static_assert(basis_is<bounded_uint<0ULL, 4294967296ULL>, u64>);
static_assert(basis_is<bounded_uint<0ULL, 18446744073709551615ULL>, u64>);
static_assert(basis_is<bounded_uint<uint128 {0U, 0U}, uint128 {1U, 0U}>, u128>);
static_assert(basis_is<bounded_uint<uint128 {0U, 0U}, uint128 {0U, UINT64_MAX}>, u64>);
static_assert(basis_is<bounded_uint<uint128 {0U, 0U}, uint128 {0U, 255U}>, u8>);
static_assert(basis_is<bounded_uint<std::uint8_t {0}, 255ULL>, u8>);
static_assert(basis_is<bounded_uint<0ULL, std::uint8_t {255}>, u8>);

static_assert(basis_is<bounded_int<-128, 127>, i8>);
static_assert(basis_is<bounded_int<-129, 127>, i16>);
static_assert(basis_is<bounded_int<-128, 128>, i16>);
static_assert(basis_is<bounded_int<-32768, 32767>, i16>);
static_assert(basis_is<bounded_int<-32769, 32767>, i32>);
static_assert(basis_is<bounded_int<-32768, 32768>, i32>);
static_assert(basis_is<bounded_int<INT32_MIN, INT32_MAX>, i32>);
static_assert(basis_is<bounded_int<-2147483649LL, 0LL>, i64>);
static_assert(basis_is<bounded_int<0LL, 2147483648LL>, i64>);
static_assert(basis_is<bounded_int<INT64_MIN, INT64_MAX>, i64>);
static_assert(basis_is<bounded_int<int128 {-1, UINT64_MAX}, int128 {0, UINT64_MAX}>, i128>);  // [-1, 2^64-1]
static_assert(basis_is<bounded_int<int128 {-1, std::uint64_t {1} << 63}, int128 {0, UINT64_MAX >> 1}>, i64>); // [INT64_MIN, INT64_MAX] as int128
static_assert(basis_is<bounded_int<int128 {-1, (std::uint64_t {1} << 63) - 1}, int128 {0, 0}>, i128>); // INT64_MIN - 1
static_assert(basis_is<bounded_int<std::int8_t {-1}, 127LL>, i8>);
static_assert(basis_is<bounded_int<-128LL, std::int8_t {0}>, i8>);

template <class B, class U>
int frontier(const char* name, const U lo, const U hi)
{
    int bad {};
    // values at the bounds are accepted and read back; numeric_limits agree
    if (static_cast<U>(B {sn::opaque(lo)}) != lo || static_cast<U>(B {sn::opaque(hi)}) != hi ||
        static_cast<U>((std::numeric_limits<B>::min)()) != lo || static_cast<U>((std::numeric_limits<B>::max)()) != hi)
    {
        std::printf("VIOLATION: %s bounds not accepted or numeric_limits wrong\n", name);
        bad = 1;
    }
    return bad;
}

int main()
{
    int bad {};
    bad |= frontier<bounded_uint<std::uint8_t {0}, 255ULL>, std::uint8_t>("bounded_uint<uint8_t 0, 255ULL>", std::uint8_t {0}, std::uint8_t {255});
    bad |= frontier<bounded_uint<uint128 {0U, 0U}, uint128 {0U, 255U}>, std::uint8_t>("bounded_uint<uint128 0, uint128 255>", std::uint8_t {0}, std::uint8_t {255});
    bad |= frontier<bounded_uint<uint128 {0U, 7U}, uint128 {0U, UINT64_MAX}>, std::uint64_t>("bounded_uint<uint128 7, uint128 2^64-1>", std::uint64_t {7}, UINT64_MAX);
    bad |= frontier<bounded_int<int128 {-1, std::uint64_t {1} << 63}, int128 {0, UINT64_MAX >> 1}>, std::int64_t>("bounded_int<int128 INT64_MIN, int128 INT64_MAX>", INT64_MIN, INT64_MAX);
    bad |= frontier<bounded_int<std::int8_t {-1}, 127LL>, std::int8_t>("bounded_int<int8_t -1, 127LL>", std::int8_t {-1}, std::int8_t {127});
    bad |= frontier<bounded_int<-2147483649LL, 0LL>, std::int64_t>("bounded_int<-2147483649, 0>", -2147483649LL, 0LL);
    std::printf("bad=%d\n", bad);
    return bad;
}
