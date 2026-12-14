// Scouting: direct static_cast between safe integer types (C.CONV.SAFE2SAFE.1).
#include <boost/safe_numbers.hpp>
#include <cstdint>
using namespace boost::safe_numbers;

int main()
{
#if CASE == 0 // control: safe to builtin and back
    const u16 a {std::uint16_t {300}};
    const auto b {u32 {static_cast<std::uint32_t>(a)}};
    return b == u32 {300U} ? 0 : 1;
#elif CASE == 1 // (a) widening unsigned: static_cast<u64>(u8)
    const u8 a {std::uint8_t {5}};
    const auto b {static_cast<u64>(a)};
    return b == u64 {5U} ? 0 : 1;
#elif CASE == 2 // (a) widening signed: static_cast<i32>(i16)
    const i16 a {std::int16_t {-5}};
    const auto b {static_cast<i32>(a)};
    return b == i32 {-5} ? 0 : 1;
#elif CASE == 3 // (b) narrowing unsigned: static_cast<u8>(u16)
    const u16 a {std::uint16_t {5}};
    const auto b {static_cast<u8>(a)};
    return b == u8 {std::uint8_t {5}} ? 0 : 1;
#elif CASE == 4 // (b) narrowing signed: static_cast<i8>(i64)
    const i64 a {std::int64_t {-5}};
    const auto b {static_cast<i8>(a)};
    return b == i8 {std::int8_t {-5}} ? 0 : 1;
#elif CASE == 5 // (c) signed to unsigned: static_cast<u32>(i32)
    const i32 a {5};
    const auto b {static_cast<u32>(a)};
    return b == u32 {5U} ? 0 : 1;
#elif CASE == 6 // (c) unsigned to signed: static_cast<i32>(u32)
    const u32 a {5U};
    const auto b {static_cast<i32>(a)};
    return b == i32 {5} ? 0 : 1;
#elif CASE == 7 // doc signed_integers.adoc:175-179 verbatim
    auto a = i16{100};
    auto b = i32{200};
    auto result = static_cast<i32>(a) + b;  // OK: explicit promotion
    return result == i32 {300} ? 0 : 1;
#elif CASE == 8 // doc signed_integers.adoc:160-165 verbatim
    auto s = i32{0x1234};
    auto m = static_cast<i32>(                       // OK: convert, mask, convert back
        static_cast<u32>(s) & u32{0xFF}
    );
    return m == i32 {0x34} ? 0 : 1;
#elif CASE == 9 // 128-bit: static_cast<u128>(u64)
    const u64 a {5U};
    const auto b {static_cast<u128>(a)};
    return b == u128 {5U} ? 0 : 1;
#elif CASE == 10 // 128-bit: static_cast<i64>(i128)
    const i128 a {boost::int128::int128 {5}};
    const auto b {static_cast<i64>(a)};
    return b == i64 {5} ? 0 : 1;
#elif CASE == 11 // functional cast u64(u8)
    const u8 a {std::uint8_t {5}};
    const auto b {u64(a)};
    return b == u64 {5U} ? 0 : 1;
#elif CASE == 12 // brace u64{u8}
    const u8 a {std::uint8_t {5}};
    const u64 b {a};
    return b == u64 {5U} ? 0 : 1;
#elif CASE == 13 // implicit (must stay rejected): u64 b = u8
    const u8 a {std::uint8_t {5}};
    const u64 b = a;
    return b == u64 {5U} ? 0 : 1;
#endif
}
