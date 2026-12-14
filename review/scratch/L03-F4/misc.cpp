// Scouting: assorted valid-usage and rejection cases for construction, conversion and literals.
#include <boost/safe_numbers.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

enum plain_enum : unsigned char { pe_one = 1 };

int main()
{
    int r {0};
#if CASE == 1 // C u128 from every builtin unsigned type (paren)
    const u128 a(static_cast<unsigned char>(1)); const u128 b(static_cast<unsigned short>(1)); const u128 c(1U);
    const u128 d(1UL); const u128 e(1ULL); const u128 f(std::size_t {1}); const u128 g(std::uint64_t {1});
    r = (a == b && c == d && e == f && f == g) ? 0 : 1;
#elif CASE == 2 // C u128 from every builtin unsigned type (brace)
    const u128 a {static_cast<unsigned char>(1)}; const u128 b {static_cast<unsigned short>(1)}; const u128 c {1U};
    const u128 d {1UL}; const u128 e {1ULL}; const u128 f {std::size_t {1}}; const u128 g {std::uint64_t {1}};
    r = (a == b && c == d && e == f && f == g) ? 0 : 1;
#elif CASE == 3 // C i128 from every builtin signed type
    const i128 a {static_cast<signed char>(-1)}; const i128 b {static_cast<short>(-1)}; const i128 c {-1};
    const i128 d {-1L}; const i128 e {-1LL}; const i128 f {std::ptrdiff_t {-1}}; const i128 g {std::int64_t {-1}};
    r = (a == b && c == d && e == f && f == g) ? 0 : 1;
#elif CASE == 4 // C u128 from unsigned __int128, i128 from __int128
    const u128 a {static_cast<unsigned __int128>(1)}; const i128 b {static_cast<__int128>(-1)};
    r = (a == u128 {1U} && b == i128 {-1}) ? 0 : 1;
#elif CASE == 5 // C u64 from unsigned long / size_t variable (brace, same width)
    std::size_t n {5}; unsigned long m {6};
    const u64 a {n}; const u64 b {m};
    r = a < b ? 0 : 1;
#elif CASE == 6 // C i64 from long / ptrdiff_t variable (brace, same width)
    std::ptrdiff_t n {-5}; long m {6};
    const i64 a {n}; const i64 b {m};
    r = a < b ? 0 : 1;
#elif CASE == 7 // C static_cast<std::size_t>(u64), <unsigned long>(u32), <unsigned long long>(u8)
    r = (static_cast<std::size_t>(u64 {5U}) == 5U && static_cast<unsigned long>(u32 {5U}) == 5UL && static_cast<unsigned long long>(u8 {5}) == 5ULL) ? 0 : 1;
#elif CASE == 8 // C static_cast<std::ptrdiff_t>(i64), <long>(i8), <int>(i16)
    r = (static_cast<std::ptrdiff_t>(i64 {-5}) == -5 && static_cast<long>(i8 {-5}) == -5L && static_cast<int>(i16 {-5}) == -5) ? 0 : 1;
#elif CASE == 9 // C noexcept: conversion to own basis, construction, default construction
    static_assert(noexcept(static_cast<std::uint32_t>(u32 {})));
    static_assert(noexcept(static_cast<std::int64_t>(i64 {})));
    static_assert(noexcept(static_cast<float>(f32 {})));
    static_assert(noexcept(u8 {std::uint8_t {1}}) && noexcept(u8 {}) && noexcept(i128 {}) && noexcept(f64 {1.0}));
    static_assert(std::is_nothrow_default_constructible_v<u128> && std::is_nothrow_constructible_v<i16, std::int16_t>);
#elif CASE == 10 // C noexcept: bounded conversion to own basis and underlying
    static_assert(noexcept(static_cast<u8>(std::declval<bounded_uint<0U, 100U>>())));
    static_assert(noexcept(static_cast<std::uint8_t>(std::declval<bounded_uint<0U, 100U>>())));
    static_assert(noexcept(static_cast<i8>(std::declval<bounded_int<-100, 100>>())));
    static_assert(noexcept(static_cast<std::int8_t>(std::declval<bounded_int<-100, 100>>())));
    static_assert(noexcept(std::declval<bounded_float<0.0f, 1.0f>>().to_basis()));
#elif CASE == 11 // C literals.adoc Usage block verbatim
constexpr auto a {42_u8};
constexpr auto b {1000_u16};
constexpr auto c {100000_u32};
constexpr auto d {9999999999_u64};
constexpr auto e {340282366920938463463374607431768211455_u128};

constexpr auto f {-42_i8};
constexpr auto g {32767_i16};
constexpr auto h {-2147483647_i32};
constexpr auto i {9223372036854775807_i64};
constexpr auto j {-170141183460469231731687303715884105727_i128};

constexpr auto k {3.14_f32};
constexpr auto l {2.718281828459045_f64};
    constexpr auto min_i8 {i8{std::numeric_limits<std::int8_t>::min()}};
    static_assert(std::is_same_v<decltype(a), const u8> && std::is_same_v<decltype(j), const i128> && std::is_same_v<decltype(k), const f32>);
    static_assert(noexcept(1_u64) && !noexcept(1_u8) && !noexcept(1_i64));
    r = (a > u8 {} && b > u16 {} && c > u32 {} && d > u64 {} && e > u128 {} && f < i8 {} && g > i16 {} && h < i32 {} && i > i64 {} && j < i128 {} && k > f32 {} && l > f64 {} && min_i8 < f) ? 0 : 1;
#elif CASE == 12 // ? 1_f32 (integer token with a float suffix)
    const auto x {1_f32};
#elif CASE == 13 // R 1.5_u8 (floating token with an integer suffix)
    const auto x {1.5_u8};
#elif CASE == 14 // R 'a'_u8
    const auto x {'a'_u8};
#elif CASE == 15 // R "12"_u128
    const auto x {"12"_u128};
#elif CASE == 16 // R -5_u8 (unary minus on unsigned)
    const auto x {-5_u8};
#elif CASE == 17 // C 0x7F_i8, 0b1010_u8, 1'000_u16, 0xFFFF'FFFF_u32, 017_u8
    static_assert(0x7F_i8 == i8 {127} && 0b1010_u8 == u8 {10} && 1'000_u16 == u16 {1000} && 0xFFFF'FFFF_u32 == u32 {4294967295U} && 017_u8 == u8 {15});
#elif CASE == 18 // C 1e3_f32, 0x1p3_f64, 1._f32, .5_f64, 1'000.5_f32
    static_assert(1e3_f32 == f32 {1000.0f} && 0x1p3_f64 == f64 {8.0} && 1._f32 == f32 {1.0f} && .5_f64 == f64 {0.5} && 1'000.5_f32 == f32 {1000.5f});
#elif CASE == 19 // R -1.5_f32 (no unary minus on floats)
    const auto x {-1.5_f32};
#elif CASE == 20 // ? unsigned _BitInt(7) target from u8 (Clang extension)
    const auto x {static_cast<unsigned _BitInt(7)>(u8 {200})};
    r = static_cast<int>(x);
#elif CASE == 21 // ? u8 from unscoped enum (implicitly convertible to the basis)
    const u8 x {pe_one};
    r = x == u8 {1} ? 0 : 1;
#elif CASE == 22 // ? u8 from char, i8 from char, u32 from char32_t, u16 from wchar_t
    const u8 a {'a'}; const i8 b {'a'}; const u32 c {U'a'}; const i32 d {L'a'};
    r = (a == u8 {97} && b == i8 {97} && c == u32 {97U} && d == i32 {97}) ? 0 : 1;
#elif CASE == 23 // R static_cast<std::byte>(u8), static_cast<plain_enum>(u8)
    const auto x {static_cast<std::byte>(u8 {1})};
#elif CASE == 24 // R static_cast<plain_enum>(u8)
    const auto x {static_cast<plain_enum>(u8 {1})};
#elif CASE == 25 // R static_cast<int>(u32) (other signedness: not settled)
    const auto x {static_cast<int>(u32 {1U})};
#elif CASE == 26 // R static_cast<unsigned>(i32) (other signedness: not settled)
    const auto x {static_cast<unsigned>(i32 {1})};
#elif CASE == 27 // R static_cast<void*>(u64), static_cast<int*>(u64)
    const auto x {static_cast<void*>(u64 {1U})};
#elif CASE == 28 // C explicit conversion in direct-init: std::uint64_t y {u8}; std::uint8_t z(u64)
    const std::uint64_t y {u8 {5}}; const std::uint8_t z(u64 {5U});
    r = (y == 5U && z == 5U) ? 0 : 1;
#elif CASE == 29 // R std::uint64_t y = u8 (copy-init)
    const std::uint64_t y = u8 {5};
#elif CASE == 30 // C constexpr conversion and round trip
    static_assert(static_cast<std::uint8_t>(u32 {255U}) == 255U && static_cast<std::int8_t>(i64 {-128}) == -128);
    static_assert(u8 {static_cast<std::uint8_t>(u8 {7})} == u8 {7});
#elif CASE == 31 // C trivially copyable, standard layout, size and alignment
    static_assert(std::is_trivially_copyable_v<u8> && std::is_trivially_copyable_v<i128> && std::is_trivially_copyable_v<f64>);
    static_assert(std::is_standard_layout_v<u64> && std::is_standard_layout_v<f32> && std::is_standard_layout_v<bounded_uint<0U, 100U>>);
    static_assert(sizeof(u8) == 1 && sizeof(u16) == 2 && sizeof(i32) == 4 && sizeof(u64) == 8 && sizeof(i128) == 16 && sizeof(f32) == 4 && sizeof(f64) == 8);
    static_assert(alignof(u64) == alignof(std::uint64_t) && alignof(i128) == alignof(boost::int128::int128) && alignof(f64) == alignof(double));
    static_assert(std::is_trivially_copyable_v<bounded_int<-5, 5>> && sizeof(bounded_uint<0U, 1000U>) == 2 && sizeof(bounded_float<0.0, 1.0>) == 8);
#elif CASE == 32 // C is_convertible false both ways; is_constructible true
    static_assert(!std::is_convertible_v<int, u8> && !std::is_convertible_v<u8, std::uint8_t> && !std::is_convertible_v<std::uint8_t, u8>);
    static_assert(!std::is_convertible_v<u8, u16> && !std::is_convertible_v<u8, bool> && !std::is_convertible_v<float, f32> && !std::is_convertible_v<f32, float>);
    static_assert(!std::is_convertible_v<f32, f64> && !std::is_convertible_v<f32, double> && !std::is_convertible_v<i32, u32>);
    static_assert(!std::is_convertible_v<bounded_uint<0U, 100U>, u8> && !std::is_convertible_v<u8, bounded_uint<0U, 100U>> && !std::is_convertible_v<int, bounded_int<-5, 5>>);
    static_assert(std::is_constructible_v<u8, std::uint8_t> && std::is_constructible_v<std::uint8_t, u8> && std::is_constructible_v<float, f32>);
#endif
    return r;
}
