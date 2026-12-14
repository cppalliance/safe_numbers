// Scouting: conversions of safe integers to bool, character and floating types (C.CONV.TARGETS.1).
#include <boost/safe_numbers.hpp>
#include <cstdint>
using namespace boost::safe_numbers;

int main()
{
    const u8 x {std::uint8_t {1}};
    const u8 y {std::uint8_t {0}};
    const u32 w {1U};
    const i32 s {1};
    const bounded_uint<0U, 100U> bu {std::uint8_t {1}};
    const bounded_int<-100, 100> bi {std::int8_t {1}};
    int r {0};
#if CASE == 0 // control: comparison is the documented way
    if (x != u8 {}) { r = 1; }
#elif CASE == 1 // if (u8)
    if (x) { r = 1; }
#elif CASE == 2 // while (u8)
    while (y) { r = 1; }
#elif CASE == 3 // !u8
    r = !x ? 1 : 2;
#elif CASE == 4 // u8 && u8
    r = (x && y) ? 1 : 2;
#elif CASE == 5 // u8 || u8
    r = (x || y) ? 1 : 2;
#elif CASE == 6 // u8 ? a : b
    r = x ? 1 : 2;
#elif CASE == 7 // static_cast<bool>(u8)
    r = static_cast<bool>(x) ? 1 : 2;
#elif CASE == 8 // for (; u32; )
    for (; y; ) { r = 1; }
#elif CASE == 9 // if (u32)
    if (w) { r = 1; }
#elif CASE == 10 // if (u64)
    if (u64 {1U}) { r = 1; }
#elif CASE == 11 // if (u128)
    if (u128 {1U}) { r = 1; }
#elif CASE == 12 // if (sat_u8)
    if (sat_u8 {std::uint8_t {1}}) { r = 1; }
#elif CASE == 13 // if (strict_u16)
    if (strict_u16 {std::uint16_t {1}}) { r = 1; }
#elif CASE == 14 // if (bounded_uint)
    if (bu) { r = 1; }
#elif CASE == 15 // static_cast<char8_t>(u8)
    r = static_cast<int>(static_cast<char8_t>(x));
#elif CASE == 16 // static_cast<char16_t>(u32)
    r = static_cast<int>(static_cast<char16_t>(w));
#elif CASE == 17 // static_cast<char32_t>(u32)
    r = static_cast<int>(static_cast<char32_t>(w));
#elif CASE == 18 // static_cast<char>(u8)
    r = static_cast<int>(static_cast<char>(x));
#elif CASE == 19 // static_cast<wchar_t>(u32)
    r = static_cast<int>(static_cast<wchar_t>(w));
#elif CASE == 20 // static_cast<float>(u32)
    r = static_cast<int>(static_cast<float>(w));
#elif CASE == 21 // if (i32)
    if (s) { r = 1; }
#elif CASE == 22 // static_cast<bool>(i32)
    r = static_cast<bool>(s) ? 1 : 2;
#elif CASE == 23 // static_cast<char>(i32)
    r = static_cast<int>(static_cast<char>(s));
#elif CASE == 24 // static_cast<wchar_t>(i32)
    r = static_cast<int>(static_cast<wchar_t>(s));
#elif CASE == 25 // static_cast<float>(i32)
    r = static_cast<int>(static_cast<float>(s));
#elif CASE == 26 // static_cast<double>(i64)
    r = static_cast<int>(static_cast<double>(i64 {1}));
#elif CASE == 27 // static_cast<long double>(i8)
    r = static_cast<int>(static_cast<long double>(i8 {std::int8_t {1}}));
#elif CASE == 28 // static_cast<char8_t>(i32)
    r = static_cast<int>(static_cast<char8_t>(s));
#elif CASE == 29 // if (bounded_int)
    if (bi) { r = 1; }
#elif CASE == 30 // static_cast<double>(bounded_int)
    r = static_cast<int>(static_cast<double>(bi));
#elif CASE == 31 // static_cast<char>(bounded_int)
    r = static_cast<int>(static_cast<char>(bi));
#elif CASE == 32 // static_cast<bool>(bounded_uint)
    r = static_cast<bool>(bu) ? 1 : 2;
#elif CASE == 33 // static_cast<char32_t>(bounded_uint)
    r = static_cast<int>(static_cast<char32_t>(bu));
#elif CASE == 34 // bool b {u8}
    const bool b {x};
    r = b ? 1 : 2;
#elif CASE == 35 // bool b = u8 (implicit, must be rejected)
    const bool b = x;
    r = b ? 1 : 2;
#elif CASE == 36 // static_assert(u8) in a constant expression
    static_assert(u8 {std::uint8_t {1}});
#elif CASE == 37 // noexcept(u8) operand and explicit(u8)
    struct probe { explicit(u8 {std::uint8_t {1}}) probe(int) {} };
    r = 1;
#elif CASE == 38 // static_cast<float>(i128)
    r = static_cast<int>(static_cast<float>(i128 {boost::int128::int128 {1}}));
#elif CASE == 39 // static_cast<bool>(u128)
    r = static_cast<bool>(u128 {1U}) ? 1 : 2;
#elif CASE == 40 // if (f32) (floats must stay rejected)
    if (f32 {1.0f}) { r = 1; }
#elif CASE == 41 // static_cast<double>(f32)
    r = static_cast<int>(static_cast<double>(f32 {1.0f}));
#elif CASE == 42 // static_cast<int>(f64)
    r = static_cast<int>(f64 {1.0});
#elif CASE == 43 // static_cast<signed char>(i32) control: documented narrowing
    r = static_cast<int>(static_cast<signed char>(s));
#endif
    return r;
}
