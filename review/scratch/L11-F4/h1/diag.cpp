#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <limits>
using namespace boost::safe_numbers;
#if SN_CASE == 1
auto f() { return u8{static_cast<std::uint8_t>(10)} / u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 2
auto f() { return u8{static_cast<std::uint8_t>(10)} % u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 3
auto f() { return u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} + u8{static_cast<std::uint8_t>(1)}; }
#endif
#if SN_CASE == 4
auto f() { return u8{static_cast<std::uint8_t>(0)} - u8{static_cast<std::uint8_t>(1)}; }
#endif
#if SN_CASE == 5
auto f() { return u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} * u8{static_cast<std::uint8_t>(2)}; }
#endif
#if SN_CASE == 6
auto f() { return u8{static_cast<std::uint8_t>(1)} << u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 7
auto f() { return u8{static_cast<std::uint8_t>(1)} << u8{static_cast<std::uint8_t>(7)}; }
#endif
#if SN_CASE == 8
auto f() { return u8{static_cast<std::uint8_t>(1)} >> u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 9
auto f() { return div_ceil(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 10
auto f() { return next_multiple_of(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 11
auto f(u8 x) { return x / u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 12
auto f(u8 x) { return x % u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 13
auto f(u8 x) { return x << u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 14
auto f(u8 x) { return x >> u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 15
auto f(u8 x) { return div_ceil(x, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 16
auto f(u8 x) { return next_multiple_of(x, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 17
auto f() { u8 v {u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}}; v += u8{static_cast<std::uint8_t>(1)}; return v; }
#endif
#if SN_CASE == 18
auto f() { u8 v {u8{static_cast<std::uint8_t>(10)}}; v /= u8{static_cast<std::uint8_t>(0)}; return v; }
#endif
#if SN_CASE == 19
auto f() { u8 v {u8{static_cast<std::uint8_t>(1)}}; v <<= u8{static_cast<std::uint8_t>(8)}; return v; }
#endif
#if SN_CASE == 20
auto f() { const u8 a {u8{static_cast<std::uint8_t>(10)}}; const u8 b {u8{static_cast<std::uint8_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 21
constexpr u8 g_zero {static_cast<std::uint8_t>(0)};
auto f(u8 x) { return x / g_zero; }
#endif
#if SN_CASE == 22
inline u8 zero_fn() { return u8{static_cast<std::uint8_t>(0)}; }
auto f(u8 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 23
auto f() { return u16{static_cast<std::uint16_t>(10)} / u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 24
auto f() { return u16{static_cast<std::uint16_t>(10)} % u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 25
auto f() { return u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} + u16{static_cast<std::uint16_t>(1)}; }
#endif
#if SN_CASE == 26
auto f() { return u16{static_cast<std::uint16_t>(0)} - u16{static_cast<std::uint16_t>(1)}; }
#endif
#if SN_CASE == 27
auto f() { return u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} * u16{static_cast<std::uint16_t>(2)}; }
#endif
#if SN_CASE == 28
auto f() { return u16{static_cast<std::uint16_t>(1)} << u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 29
auto f() { return u16{static_cast<std::uint16_t>(1)} << u16{static_cast<std::uint16_t>(15)}; }
#endif
#if SN_CASE == 30
auto f() { return u16{static_cast<std::uint16_t>(1)} >> u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 31
auto f() { return div_ceil(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 32
auto f() { return next_multiple_of(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 33
auto f(u16 x) { return x / u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 34
auto f(u16 x) { return x % u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 35
auto f(u16 x) { return x << u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 36
auto f(u16 x) { return x >> u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 37
auto f(u16 x) { return div_ceil(x, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 38
auto f(u16 x) { return next_multiple_of(x, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 39
auto f() { u16 v {u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}}; v += u16{static_cast<std::uint16_t>(1)}; return v; }
#endif
#if SN_CASE == 40
auto f() { u16 v {u16{static_cast<std::uint16_t>(10)}}; v /= u16{static_cast<std::uint16_t>(0)}; return v; }
#endif
#if SN_CASE == 41
auto f() { u16 v {u16{static_cast<std::uint16_t>(1)}}; v <<= u16{static_cast<std::uint16_t>(16)}; return v; }
#endif
#if SN_CASE == 42
auto f() { const u16 a {u16{static_cast<std::uint16_t>(10)}}; const u16 b {u16{static_cast<std::uint16_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 43
constexpr u16 g_zero {static_cast<std::uint16_t>(0)};
auto f(u16 x) { return x / g_zero; }
#endif
#if SN_CASE == 44
inline u16 zero_fn() { return u16{static_cast<std::uint16_t>(0)}; }
auto f(u16 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 45
auto f() { return u32{static_cast<std::uint32_t>(10)} / u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 46
auto f() { return u32{static_cast<std::uint32_t>(10)} % u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 47
auto f() { return u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} + u32{static_cast<std::uint32_t>(1)}; }
#endif
#if SN_CASE == 48
auto f() { return u32{static_cast<std::uint32_t>(0)} - u32{static_cast<std::uint32_t>(1)}; }
#endif
#if SN_CASE == 49
auto f() { return u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} * u32{static_cast<std::uint32_t>(2)}; }
#endif
#if SN_CASE == 50
auto f() { return u32{static_cast<std::uint32_t>(1)} << u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 51
auto f() { return u32{static_cast<std::uint32_t>(1)} << u32{static_cast<std::uint32_t>(31)}; }
#endif
#if SN_CASE == 52
auto f() { return u32{static_cast<std::uint32_t>(1)} >> u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 53
auto f() { return div_ceil(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 54
auto f() { return next_multiple_of(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 55
auto f(u32 x) { return x / u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 56
auto f(u32 x) { return x % u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 57
auto f(u32 x) { return x << u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 58
auto f(u32 x) { return x >> u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 59
auto f(u32 x) { return div_ceil(x, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 60
auto f(u32 x) { return next_multiple_of(x, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 61
auto f() { u32 v {u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}}; v += u32{static_cast<std::uint32_t>(1)}; return v; }
#endif
#if SN_CASE == 62
auto f() { u32 v {u32{static_cast<std::uint32_t>(10)}}; v /= u32{static_cast<std::uint32_t>(0)}; return v; }
#endif
#if SN_CASE == 63
auto f() { u32 v {u32{static_cast<std::uint32_t>(1)}}; v <<= u32{static_cast<std::uint32_t>(32)}; return v; }
#endif
#if SN_CASE == 64
auto f() { const u32 a {u32{static_cast<std::uint32_t>(10)}}; const u32 b {u32{static_cast<std::uint32_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 65
constexpr u32 g_zero {static_cast<std::uint32_t>(0)};
auto f(u32 x) { return x / g_zero; }
#endif
#if SN_CASE == 66
inline u32 zero_fn() { return u32{static_cast<std::uint32_t>(0)}; }
auto f(u32 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 67
auto f() { return u64{static_cast<std::uint64_t>(10)} / u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 68
auto f() { return u64{static_cast<std::uint64_t>(10)} % u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 69
auto f() { return u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} + u64{static_cast<std::uint64_t>(1)}; }
#endif
#if SN_CASE == 70
auto f() { return u64{static_cast<std::uint64_t>(0)} - u64{static_cast<std::uint64_t>(1)}; }
#endif
#if SN_CASE == 71
auto f() { return u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} * u64{static_cast<std::uint64_t>(2)}; }
#endif
#if SN_CASE == 72
auto f() { return u64{static_cast<std::uint64_t>(1)} << u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 73
auto f() { return u64{static_cast<std::uint64_t>(1)} << u64{static_cast<std::uint64_t>(63)}; }
#endif
#if SN_CASE == 74
auto f() { return u64{static_cast<std::uint64_t>(1)} >> u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 75
auto f() { return div_ceil(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 76
auto f() { return next_multiple_of(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 77
auto f(u64 x) { return x / u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 78
auto f(u64 x) { return x % u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 79
auto f(u64 x) { return x << u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 80
auto f(u64 x) { return x >> u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 81
auto f(u64 x) { return div_ceil(x, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 82
auto f(u64 x) { return next_multiple_of(x, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 83
auto f() { u64 v {u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}}; v += u64{static_cast<std::uint64_t>(1)}; return v; }
#endif
#if SN_CASE == 84
auto f() { u64 v {u64{static_cast<std::uint64_t>(10)}}; v /= u64{static_cast<std::uint64_t>(0)}; return v; }
#endif
#if SN_CASE == 85
auto f() { u64 v {u64{static_cast<std::uint64_t>(1)}}; v <<= u64{static_cast<std::uint64_t>(64)}; return v; }
#endif
#if SN_CASE == 86
auto f() { const u64 a {u64{static_cast<std::uint64_t>(10)}}; const u64 b {u64{static_cast<std::uint64_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 87
constexpr u64 g_zero {static_cast<std::uint64_t>(0)};
auto f(u64 x) { return x / g_zero; }
#endif
#if SN_CASE == 88
inline u64 zero_fn() { return u64{static_cast<std::uint64_t>(0)}; }
auto f(u64 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 89
auto f() { return i8{static_cast<std::int8_t>(10)} / i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 90
auto f() { return i8{static_cast<std::int8_t>(10)} % i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 91
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} / i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 92
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} % i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 93
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} + i8{static_cast<std::int8_t>(1)}; }
#endif
#if SN_CASE == 94
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} + i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 95
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} - i8{static_cast<std::int8_t>(1)}; }
#endif
#if SN_CASE == 96
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} - i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 97
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} * i8{static_cast<std::int8_t>(2)}; }
#endif
#if SN_CASE == 98
auto f() { return i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} * i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 99
auto f(i8 x) { return x / i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 100
auto f(i8 x) { return x % i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 101
auto f() { i8 v {i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}}; v += i8{static_cast<std::int8_t>(1)}; return v; }
#endif
#if SN_CASE == 102
auto f() { i8 v {i8{static_cast<std::int8_t>(10)}}; v /= i8{static_cast<std::int8_t>(0)}; return v; }
#endif
#if SN_CASE == 103
auto f() { i8 v {i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}}; v /= i8{static_cast<std::int8_t>(-1)}; return v; }
#endif
#if SN_CASE == 104
auto f() { const i8 a {i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}}; const i8 b {i8{static_cast<std::int8_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 105
constexpr i8 g_zero {static_cast<std::int8_t>(0)};
auto f(i8 x) { return x / g_zero; }
#endif
#if SN_CASE == 106
inline i8 zero_fn() { return i8{static_cast<std::int8_t>(0)}; }
auto f(i8 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 107
auto f() { return i16{static_cast<std::int16_t>(10)} / i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 108
auto f() { return i16{static_cast<std::int16_t>(10)} % i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 109
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} / i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 110
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} % i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 111
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} + i16{static_cast<std::int16_t>(1)}; }
#endif
#if SN_CASE == 112
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} + i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 113
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} - i16{static_cast<std::int16_t>(1)}; }
#endif
#if SN_CASE == 114
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} - i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 115
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} * i16{static_cast<std::int16_t>(2)}; }
#endif
#if SN_CASE == 116
auto f() { return i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} * i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 117
auto f(i16 x) { return x / i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 118
auto f(i16 x) { return x % i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 119
auto f() { i16 v {i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}}; v += i16{static_cast<std::int16_t>(1)}; return v; }
#endif
#if SN_CASE == 120
auto f() { i16 v {i16{static_cast<std::int16_t>(10)}}; v /= i16{static_cast<std::int16_t>(0)}; return v; }
#endif
#if SN_CASE == 121
auto f() { i16 v {i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}}; v /= i16{static_cast<std::int16_t>(-1)}; return v; }
#endif
#if SN_CASE == 122
auto f() { const i16 a {i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}}; const i16 b {i16{static_cast<std::int16_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 123
constexpr i16 g_zero {static_cast<std::int16_t>(0)};
auto f(i16 x) { return x / g_zero; }
#endif
#if SN_CASE == 124
inline i16 zero_fn() { return i16{static_cast<std::int16_t>(0)}; }
auto f(i16 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 125
auto f() { return i32{static_cast<std::int32_t>(10)} / i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 126
auto f() { return i32{static_cast<std::int32_t>(10)} % i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 127
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} / i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 128
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} % i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 129
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} + i32{static_cast<std::int32_t>(1)}; }
#endif
#if SN_CASE == 130
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} + i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 131
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} - i32{static_cast<std::int32_t>(1)}; }
#endif
#if SN_CASE == 132
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} - i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 133
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} * i32{static_cast<std::int32_t>(2)}; }
#endif
#if SN_CASE == 134
auto f() { return i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} * i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 135
auto f(i32 x) { return x / i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 136
auto f(i32 x) { return x % i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 137
auto f() { i32 v {i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}}; v += i32{static_cast<std::int32_t>(1)}; return v; }
#endif
#if SN_CASE == 138
auto f() { i32 v {i32{static_cast<std::int32_t>(10)}}; v /= i32{static_cast<std::int32_t>(0)}; return v; }
#endif
#if SN_CASE == 139
auto f() { i32 v {i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}}; v /= i32{static_cast<std::int32_t>(-1)}; return v; }
#endif
#if SN_CASE == 140
auto f() { const i32 a {i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}}; const i32 b {i32{static_cast<std::int32_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 141
constexpr i32 g_zero {static_cast<std::int32_t>(0)};
auto f(i32 x) { return x / g_zero; }
#endif
#if SN_CASE == 142
inline i32 zero_fn() { return i32{static_cast<std::int32_t>(0)}; }
auto f(i32 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 143
auto f() { return i64{static_cast<std::int64_t>(10)} / i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 144
auto f() { return i64{static_cast<std::int64_t>(10)} % i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 145
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} / i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 146
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} % i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 147
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} + i64{static_cast<std::int64_t>(1)}; }
#endif
#if SN_CASE == 148
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} + i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 149
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} - i64{static_cast<std::int64_t>(1)}; }
#endif
#if SN_CASE == 150
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} - i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 151
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} * i64{static_cast<std::int64_t>(2)}; }
#endif
#if SN_CASE == 152
auto f() { return i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} * i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 153
auto f(i64 x) { return x / i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 154
auto f(i64 x) { return x % i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 155
auto f() { i64 v {i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}}; v += i64{static_cast<std::int64_t>(1)}; return v; }
#endif
#if SN_CASE == 156
auto f() { i64 v {i64{static_cast<std::int64_t>(10)}}; v /= i64{static_cast<std::int64_t>(0)}; return v; }
#endif
#if SN_CASE == 157
auto f() { i64 v {i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}}; v /= i64{static_cast<std::int64_t>(-1)}; return v; }
#endif
#if SN_CASE == 158
auto f() { const i64 a {i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}}; const i64 b {i64{static_cast<std::int64_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 159
constexpr i64 g_zero {static_cast<std::int64_t>(0)};
auto f(i64 x) { return x / g_zero; }
#endif
#if SN_CASE == 160
inline i64 zero_fn() { return i64{static_cast<std::int64_t>(0)}; }
auto f(i64 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 161
auto f() { return strict_u8{static_cast<std::uint8_t>(10)} / strict_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 162
auto f() { return strict_u8{static_cast<std::uint8_t>(10)} % strict_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 163
auto f() { return strict_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} + strict_u8{static_cast<std::uint8_t>(1)}; }
#endif
#if SN_CASE == 164
auto f() { return strict_u8{static_cast<std::uint8_t>(0)} - strict_u8{static_cast<std::uint8_t>(1)}; }
#endif
#if SN_CASE == 165
auto f() { return strict_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} * strict_u8{static_cast<std::uint8_t>(2)}; }
#endif
#if SN_CASE == 166
auto f() { return strict_u8{static_cast<std::uint8_t>(1)} << strict_u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 167
auto f() { return strict_u8{static_cast<std::uint8_t>(1)} << strict_u8{static_cast<std::uint8_t>(7)}; }
#endif
#if SN_CASE == 168
auto f() { return strict_u8{static_cast<std::uint8_t>(1)} >> strict_u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 169
auto f() { return div_ceil(strict_u8{static_cast<std::uint8_t>(10)}, strict_u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 170
auto f() { return next_multiple_of(strict_u8{static_cast<std::uint8_t>(10)}, strict_u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 171
auto f(strict_u8 x) { return x / strict_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 172
auto f(strict_u8 x) { return x % strict_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 173
auto f(strict_u8 x) { return x << strict_u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 174
auto f(strict_u8 x) { return x >> strict_u8{static_cast<std::uint8_t>(8)}; }
#endif
#if SN_CASE == 175
auto f(strict_u8 x) { return div_ceil(x, strict_u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 176
auto f(strict_u8 x) { return next_multiple_of(x, strict_u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 177
auto f() { strict_u8 v {strict_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}}; v += strict_u8{static_cast<std::uint8_t>(1)}; return v; }
#endif
#if SN_CASE == 178
auto f() { strict_u8 v {strict_u8{static_cast<std::uint8_t>(10)}}; v /= strict_u8{static_cast<std::uint8_t>(0)}; return v; }
#endif
#if SN_CASE == 179
auto f() { strict_u8 v {strict_u8{static_cast<std::uint8_t>(1)}}; v <<= strict_u8{static_cast<std::uint8_t>(8)}; return v; }
#endif
#if SN_CASE == 180
auto f() { const strict_u8 a {strict_u8{static_cast<std::uint8_t>(10)}}; const strict_u8 b {strict_u8{static_cast<std::uint8_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 181
constexpr strict_u8 g_zero {static_cast<std::uint8_t>(0)};
auto f(strict_u8 x) { return x / g_zero; }
#endif
#if SN_CASE == 182
inline strict_u8 zero_fn() { return strict_u8{static_cast<std::uint8_t>(0)}; }
auto f(strict_u8 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 183
auto f() { return strict_u16{static_cast<std::uint16_t>(10)} / strict_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 184
auto f() { return strict_u16{static_cast<std::uint16_t>(10)} % strict_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 185
auto f() { return strict_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} + strict_u16{static_cast<std::uint16_t>(1)}; }
#endif
#if SN_CASE == 186
auto f() { return strict_u16{static_cast<std::uint16_t>(0)} - strict_u16{static_cast<std::uint16_t>(1)}; }
#endif
#if SN_CASE == 187
auto f() { return strict_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} * strict_u16{static_cast<std::uint16_t>(2)}; }
#endif
#if SN_CASE == 188
auto f() { return strict_u16{static_cast<std::uint16_t>(1)} << strict_u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 189
auto f() { return strict_u16{static_cast<std::uint16_t>(1)} << strict_u16{static_cast<std::uint16_t>(15)}; }
#endif
#if SN_CASE == 190
auto f() { return strict_u16{static_cast<std::uint16_t>(1)} >> strict_u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 191
auto f() { return div_ceil(strict_u16{static_cast<std::uint16_t>(10)}, strict_u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 192
auto f() { return next_multiple_of(strict_u16{static_cast<std::uint16_t>(10)}, strict_u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 193
auto f(strict_u16 x) { return x / strict_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 194
auto f(strict_u16 x) { return x % strict_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 195
auto f(strict_u16 x) { return x << strict_u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 196
auto f(strict_u16 x) { return x >> strict_u16{static_cast<std::uint16_t>(16)}; }
#endif
#if SN_CASE == 197
auto f(strict_u16 x) { return div_ceil(x, strict_u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 198
auto f(strict_u16 x) { return next_multiple_of(x, strict_u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 199
auto f() { strict_u16 v {strict_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}}; v += strict_u16{static_cast<std::uint16_t>(1)}; return v; }
#endif
#if SN_CASE == 200
auto f() { strict_u16 v {strict_u16{static_cast<std::uint16_t>(10)}}; v /= strict_u16{static_cast<std::uint16_t>(0)}; return v; }
#endif
#if SN_CASE == 201
auto f() { strict_u16 v {strict_u16{static_cast<std::uint16_t>(1)}}; v <<= strict_u16{static_cast<std::uint16_t>(16)}; return v; }
#endif
#if SN_CASE == 202
auto f() { const strict_u16 a {strict_u16{static_cast<std::uint16_t>(10)}}; const strict_u16 b {strict_u16{static_cast<std::uint16_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 203
constexpr strict_u16 g_zero {static_cast<std::uint16_t>(0)};
auto f(strict_u16 x) { return x / g_zero; }
#endif
#if SN_CASE == 204
inline strict_u16 zero_fn() { return strict_u16{static_cast<std::uint16_t>(0)}; }
auto f(strict_u16 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 205
auto f() { return strict_u32{static_cast<std::uint32_t>(10)} / strict_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 206
auto f() { return strict_u32{static_cast<std::uint32_t>(10)} % strict_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 207
auto f() { return strict_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} + strict_u32{static_cast<std::uint32_t>(1)}; }
#endif
#if SN_CASE == 208
auto f() { return strict_u32{static_cast<std::uint32_t>(0)} - strict_u32{static_cast<std::uint32_t>(1)}; }
#endif
#if SN_CASE == 209
auto f() { return strict_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} * strict_u32{static_cast<std::uint32_t>(2)}; }
#endif
#if SN_CASE == 210
auto f() { return strict_u32{static_cast<std::uint32_t>(1)} << strict_u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 211
auto f() { return strict_u32{static_cast<std::uint32_t>(1)} << strict_u32{static_cast<std::uint32_t>(31)}; }
#endif
#if SN_CASE == 212
auto f() { return strict_u32{static_cast<std::uint32_t>(1)} >> strict_u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 213
auto f() { return div_ceil(strict_u32{static_cast<std::uint32_t>(10)}, strict_u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 214
auto f() { return next_multiple_of(strict_u32{static_cast<std::uint32_t>(10)}, strict_u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 215
auto f(strict_u32 x) { return x / strict_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 216
auto f(strict_u32 x) { return x % strict_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 217
auto f(strict_u32 x) { return x << strict_u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 218
auto f(strict_u32 x) { return x >> strict_u32{static_cast<std::uint32_t>(32)}; }
#endif
#if SN_CASE == 219
auto f(strict_u32 x) { return div_ceil(x, strict_u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 220
auto f(strict_u32 x) { return next_multiple_of(x, strict_u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 221
auto f() { strict_u32 v {strict_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}}; v += strict_u32{static_cast<std::uint32_t>(1)}; return v; }
#endif
#if SN_CASE == 222
auto f() { strict_u32 v {strict_u32{static_cast<std::uint32_t>(10)}}; v /= strict_u32{static_cast<std::uint32_t>(0)}; return v; }
#endif
#if SN_CASE == 223
auto f() { strict_u32 v {strict_u32{static_cast<std::uint32_t>(1)}}; v <<= strict_u32{static_cast<std::uint32_t>(32)}; return v; }
#endif
#if SN_CASE == 224
auto f() { const strict_u32 a {strict_u32{static_cast<std::uint32_t>(10)}}; const strict_u32 b {strict_u32{static_cast<std::uint32_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 225
constexpr strict_u32 g_zero {static_cast<std::uint32_t>(0)};
auto f(strict_u32 x) { return x / g_zero; }
#endif
#if SN_CASE == 226
inline strict_u32 zero_fn() { return strict_u32{static_cast<std::uint32_t>(0)}; }
auto f(strict_u32 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 227
auto f() { return strict_u64{static_cast<std::uint64_t>(10)} / strict_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 228
auto f() { return strict_u64{static_cast<std::uint64_t>(10)} % strict_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 229
auto f() { return strict_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} + strict_u64{static_cast<std::uint64_t>(1)}; }
#endif
#if SN_CASE == 230
auto f() { return strict_u64{static_cast<std::uint64_t>(0)} - strict_u64{static_cast<std::uint64_t>(1)}; }
#endif
#if SN_CASE == 231
auto f() { return strict_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} * strict_u64{static_cast<std::uint64_t>(2)}; }
#endif
#if SN_CASE == 232
auto f() { return strict_u64{static_cast<std::uint64_t>(1)} << strict_u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 233
auto f() { return strict_u64{static_cast<std::uint64_t>(1)} << strict_u64{static_cast<std::uint64_t>(63)}; }
#endif
#if SN_CASE == 234
auto f() { return strict_u64{static_cast<std::uint64_t>(1)} >> strict_u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 235
auto f() { return div_ceil(strict_u64{static_cast<std::uint64_t>(10)}, strict_u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 236
auto f() { return next_multiple_of(strict_u64{static_cast<std::uint64_t>(10)}, strict_u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 237
auto f(strict_u64 x) { return x / strict_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 238
auto f(strict_u64 x) { return x % strict_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 239
auto f(strict_u64 x) { return x << strict_u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 240
auto f(strict_u64 x) { return x >> strict_u64{static_cast<std::uint64_t>(64)}; }
#endif
#if SN_CASE == 241
auto f(strict_u64 x) { return div_ceil(x, strict_u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 242
auto f(strict_u64 x) { return next_multiple_of(x, strict_u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 243
auto f() { strict_u64 v {strict_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}}; v += strict_u64{static_cast<std::uint64_t>(1)}; return v; }
#endif
#if SN_CASE == 244
auto f() { strict_u64 v {strict_u64{static_cast<std::uint64_t>(10)}}; v /= strict_u64{static_cast<std::uint64_t>(0)}; return v; }
#endif
#if SN_CASE == 245
auto f() { strict_u64 v {strict_u64{static_cast<std::uint64_t>(1)}}; v <<= strict_u64{static_cast<std::uint64_t>(64)}; return v; }
#endif
#if SN_CASE == 246
auto f() { const strict_u64 a {strict_u64{static_cast<std::uint64_t>(10)}}; const strict_u64 b {strict_u64{static_cast<std::uint64_t>(0)}}; return a / b; }
#endif
#if SN_CASE == 247
constexpr strict_u64 g_zero {static_cast<std::uint64_t>(0)};
auto f(strict_u64 x) { return x / g_zero; }
#endif
#if SN_CASE == 248
inline strict_u64 zero_fn() { return strict_u64{static_cast<std::uint64_t>(0)}; }
auto f(strict_u64 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 249
auto f() { return strict_i8{static_cast<std::int8_t>(10)} / strict_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 250
auto f() { return strict_i8{static_cast<std::int8_t>(10)} % strict_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 251
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} / strict_i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 252
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} % strict_i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 253
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} + strict_i8{static_cast<std::int8_t>(1)}; }
#endif
#if SN_CASE == 254
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} + strict_i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 255
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} - strict_i8{static_cast<std::int8_t>(1)}; }
#endif
#if SN_CASE == 256
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} - strict_i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 257
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} * strict_i8{static_cast<std::int8_t>(2)}; }
#endif
#if SN_CASE == 258
auto f() { return strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} * strict_i8{static_cast<std::int8_t>(-1)}; }
#endif
#if SN_CASE == 259
auto f(strict_i8 x) { return x / strict_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 260
auto f(strict_i8 x) { return x % strict_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 261
auto f() { strict_i8 v {strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}}; v += strict_i8{static_cast<std::int8_t>(1)}; return v; }
#endif
#if SN_CASE == 262
auto f() { strict_i8 v {strict_i8{static_cast<std::int8_t>(10)}}; v /= strict_i8{static_cast<std::int8_t>(0)}; return v; }
#endif
#if SN_CASE == 263
auto f() { strict_i8 v {strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}}; v /= strict_i8{static_cast<std::int8_t>(-1)}; return v; }
#endif
#if SN_CASE == 264
auto f() { const strict_i8 a {strict_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}}; const strict_i8 b {strict_i8{static_cast<std::int8_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 265
constexpr strict_i8 g_zero {static_cast<std::int8_t>(0)};
auto f(strict_i8 x) { return x / g_zero; }
#endif
#if SN_CASE == 266
inline strict_i8 zero_fn() { return strict_i8{static_cast<std::int8_t>(0)}; }
auto f(strict_i8 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 267
auto f() { return strict_i16{static_cast<std::int16_t>(10)} / strict_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 268
auto f() { return strict_i16{static_cast<std::int16_t>(10)} % strict_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 269
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} / strict_i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 270
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} % strict_i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 271
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} + strict_i16{static_cast<std::int16_t>(1)}; }
#endif
#if SN_CASE == 272
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} + strict_i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 273
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} - strict_i16{static_cast<std::int16_t>(1)}; }
#endif
#if SN_CASE == 274
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} - strict_i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 275
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} * strict_i16{static_cast<std::int16_t>(2)}; }
#endif
#if SN_CASE == 276
auto f() { return strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} * strict_i16{static_cast<std::int16_t>(-1)}; }
#endif
#if SN_CASE == 277
auto f(strict_i16 x) { return x / strict_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 278
auto f(strict_i16 x) { return x % strict_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 279
auto f() { strict_i16 v {strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}}; v += strict_i16{static_cast<std::int16_t>(1)}; return v; }
#endif
#if SN_CASE == 280
auto f() { strict_i16 v {strict_i16{static_cast<std::int16_t>(10)}}; v /= strict_i16{static_cast<std::int16_t>(0)}; return v; }
#endif
#if SN_CASE == 281
auto f() { strict_i16 v {strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}}; v /= strict_i16{static_cast<std::int16_t>(-1)}; return v; }
#endif
#if SN_CASE == 282
auto f() { const strict_i16 a {strict_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}}; const strict_i16 b {strict_i16{static_cast<std::int16_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 283
constexpr strict_i16 g_zero {static_cast<std::int16_t>(0)};
auto f(strict_i16 x) { return x / g_zero; }
#endif
#if SN_CASE == 284
inline strict_i16 zero_fn() { return strict_i16{static_cast<std::int16_t>(0)}; }
auto f(strict_i16 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 285
auto f() { return strict_i32{static_cast<std::int32_t>(10)} / strict_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 286
auto f() { return strict_i32{static_cast<std::int32_t>(10)} % strict_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 287
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} / strict_i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 288
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} % strict_i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 289
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} + strict_i32{static_cast<std::int32_t>(1)}; }
#endif
#if SN_CASE == 290
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} + strict_i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 291
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} - strict_i32{static_cast<std::int32_t>(1)}; }
#endif
#if SN_CASE == 292
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} - strict_i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 293
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} * strict_i32{static_cast<std::int32_t>(2)}; }
#endif
#if SN_CASE == 294
auto f() { return strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} * strict_i32{static_cast<std::int32_t>(-1)}; }
#endif
#if SN_CASE == 295
auto f(strict_i32 x) { return x / strict_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 296
auto f(strict_i32 x) { return x % strict_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 297
auto f() { strict_i32 v {strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}}; v += strict_i32{static_cast<std::int32_t>(1)}; return v; }
#endif
#if SN_CASE == 298
auto f() { strict_i32 v {strict_i32{static_cast<std::int32_t>(10)}}; v /= strict_i32{static_cast<std::int32_t>(0)}; return v; }
#endif
#if SN_CASE == 299
auto f() { strict_i32 v {strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}}; v /= strict_i32{static_cast<std::int32_t>(-1)}; return v; }
#endif
#if SN_CASE == 300
auto f() { const strict_i32 a {strict_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}}; const strict_i32 b {strict_i32{static_cast<std::int32_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 301
constexpr strict_i32 g_zero {static_cast<std::int32_t>(0)};
auto f(strict_i32 x) { return x / g_zero; }
#endif
#if SN_CASE == 302
inline strict_i32 zero_fn() { return strict_i32{static_cast<std::int32_t>(0)}; }
auto f(strict_i32 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 303
auto f() { return strict_i64{static_cast<std::int64_t>(10)} / strict_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 304
auto f() { return strict_i64{static_cast<std::int64_t>(10)} % strict_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 305
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} / strict_i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 306
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} % strict_i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 307
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} + strict_i64{static_cast<std::int64_t>(1)}; }
#endif
#if SN_CASE == 308
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} + strict_i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 309
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} - strict_i64{static_cast<std::int64_t>(1)}; }
#endif
#if SN_CASE == 310
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} - strict_i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 311
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} * strict_i64{static_cast<std::int64_t>(2)}; }
#endif
#if SN_CASE == 312
auto f() { return strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} * strict_i64{static_cast<std::int64_t>(-1)}; }
#endif
#if SN_CASE == 313
auto f(strict_i64 x) { return x / strict_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 314
auto f(strict_i64 x) { return x % strict_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 315
auto f() { strict_i64 v {strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}}; v += strict_i64{static_cast<std::int64_t>(1)}; return v; }
#endif
#if SN_CASE == 316
auto f() { strict_i64 v {strict_i64{static_cast<std::int64_t>(10)}}; v /= strict_i64{static_cast<std::int64_t>(0)}; return v; }
#endif
#if SN_CASE == 317
auto f() { strict_i64 v {strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}}; v /= strict_i64{static_cast<std::int64_t>(-1)}; return v; }
#endif
#if SN_CASE == 318
auto f() { const strict_i64 a {strict_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}}; const strict_i64 b {strict_i64{static_cast<std::int64_t>(-1)}}; return a / b; }
#endif
#if SN_CASE == 319
constexpr strict_i64 g_zero {static_cast<std::int64_t>(0)};
auto f(strict_i64 x) { return x / g_zero; }
#endif
#if SN_CASE == 320
inline strict_i64 zero_fn() { return strict_i64{static_cast<std::int64_t>(0)}; }
auto f(strict_i64 x) { return x / zero_fn(); }
#endif
#if SN_CASE == 321
auto f() { return sat_u8{static_cast<std::uint8_t>(10)} / sat_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 322
auto f() { return sat_u8{static_cast<std::uint8_t>(10)} % sat_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 323
auto f(sat_u8 x) { return x / sat_u8{static_cast<std::uint8_t>(0)}; }
#endif
#if SN_CASE == 324
auto f() { return saturating_div(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 325
auto f() { return saturating_mod(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 326
auto f() { return overflowing_div(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}).first; }
#endif
#if SN_CASE == 327
auto f() { return overflowing_mod(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}).first; }
#endif
#if SN_CASE == 328
auto f() { return strict_div(u8{static_cast<std::uint8_t>(10)}, u8{static_cast<std::uint8_t>(0)}); }
#endif
#if SN_CASE == 329
auto f() { return strict_add(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(1)}); }
#endif
#if SN_CASE == 330
auto f() { return sat_u16{static_cast<std::uint16_t>(10)} / sat_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 331
auto f() { return sat_u16{static_cast<std::uint16_t>(10)} % sat_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 332
auto f(sat_u16 x) { return x / sat_u16{static_cast<std::uint16_t>(0)}; }
#endif
#if SN_CASE == 333
auto f() { return saturating_div(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 334
auto f() { return saturating_mod(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 335
auto f() { return overflowing_div(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}).first; }
#endif
#if SN_CASE == 336
auto f() { return overflowing_mod(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}).first; }
#endif
#if SN_CASE == 337
auto f() { return strict_div(u16{static_cast<std::uint16_t>(10)}, u16{static_cast<std::uint16_t>(0)}); }
#endif
#if SN_CASE == 338
auto f() { return strict_add(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(1)}); }
#endif
#if SN_CASE == 339
auto f() { return sat_u32{static_cast<std::uint32_t>(10)} / sat_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 340
auto f() { return sat_u32{static_cast<std::uint32_t>(10)} % sat_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 341
auto f(sat_u32 x) { return x / sat_u32{static_cast<std::uint32_t>(0)}; }
#endif
#if SN_CASE == 342
auto f() { return saturating_div(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 343
auto f() { return saturating_mod(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 344
auto f() { return overflowing_div(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}).first; }
#endif
#if SN_CASE == 345
auto f() { return overflowing_mod(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}).first; }
#endif
#if SN_CASE == 346
auto f() { return strict_div(u32{static_cast<std::uint32_t>(10)}, u32{static_cast<std::uint32_t>(0)}); }
#endif
#if SN_CASE == 347
auto f() { return strict_add(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(1)}); }
#endif
#if SN_CASE == 348
auto f() { return sat_u64{static_cast<std::uint64_t>(10)} / sat_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 349
auto f() { return sat_u64{static_cast<std::uint64_t>(10)} % sat_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 350
auto f(sat_u64 x) { return x / sat_u64{static_cast<std::uint64_t>(0)}; }
#endif
#if SN_CASE == 351
auto f() { return saturating_div(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 352
auto f() { return saturating_mod(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 353
auto f() { return overflowing_div(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}).first; }
#endif
#if SN_CASE == 354
auto f() { return overflowing_mod(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}).first; }
#endif
#if SN_CASE == 355
auto f() { return strict_div(u64{static_cast<std::uint64_t>(10)}, u64{static_cast<std::uint64_t>(0)}); }
#endif
#if SN_CASE == 356
auto f() { return strict_add(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(1)}); }
#endif
#if SN_CASE == 357
auto f() { return sat_i8{static_cast<std::int8_t>(10)} / sat_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 358
auto f() { return sat_i8{static_cast<std::int8_t>(10)} % sat_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 359
auto f(sat_i8 x) { return x / sat_i8{static_cast<std::int8_t>(0)}; }
#endif
#if SN_CASE == 360
auto f() { return saturating_div(i8{static_cast<std::int8_t>(10)}, i8{static_cast<std::int8_t>(0)}); }
#endif
#if SN_CASE == 361
auto f() { return saturating_mod(i8{static_cast<std::int8_t>(10)}, i8{static_cast<std::int8_t>(0)}); }
#endif
#if SN_CASE == 362
auto f() { return overflowing_div(i8{static_cast<std::int8_t>(10)}, i8{static_cast<std::int8_t>(0)}).first; }
#endif
#if SN_CASE == 363
auto f() { return overflowing_mod(i8{static_cast<std::int8_t>(10)}, i8{static_cast<std::int8_t>(0)}).first; }
#endif
#if SN_CASE == 364
auto f() { return strict_div(i8{static_cast<std::int8_t>(10)}, i8{static_cast<std::int8_t>(0)}); }
#endif
#if SN_CASE == 365
auto f() { return strict_add(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(1)}); }
#endif
#if SN_CASE == 366
auto f() { return sat_i16{static_cast<std::int16_t>(10)} / sat_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 367
auto f() { return sat_i16{static_cast<std::int16_t>(10)} % sat_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 368
auto f(sat_i16 x) { return x / sat_i16{static_cast<std::int16_t>(0)}; }
#endif
#if SN_CASE == 369
auto f() { return saturating_div(i16{static_cast<std::int16_t>(10)}, i16{static_cast<std::int16_t>(0)}); }
#endif
#if SN_CASE == 370
auto f() { return saturating_mod(i16{static_cast<std::int16_t>(10)}, i16{static_cast<std::int16_t>(0)}); }
#endif
#if SN_CASE == 371
auto f() { return overflowing_div(i16{static_cast<std::int16_t>(10)}, i16{static_cast<std::int16_t>(0)}).first; }
#endif
#if SN_CASE == 372
auto f() { return overflowing_mod(i16{static_cast<std::int16_t>(10)}, i16{static_cast<std::int16_t>(0)}).first; }
#endif
#if SN_CASE == 373
auto f() { return strict_div(i16{static_cast<std::int16_t>(10)}, i16{static_cast<std::int16_t>(0)}); }
#endif
#if SN_CASE == 374
auto f() { return strict_add(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(1)}); }
#endif
#if SN_CASE == 375
auto f() { return sat_i32{static_cast<std::int32_t>(10)} / sat_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 376
auto f() { return sat_i32{static_cast<std::int32_t>(10)} % sat_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 377
auto f(sat_i32 x) { return x / sat_i32{static_cast<std::int32_t>(0)}; }
#endif
#if SN_CASE == 378
auto f() { return saturating_div(i32{static_cast<std::int32_t>(10)}, i32{static_cast<std::int32_t>(0)}); }
#endif
#if SN_CASE == 379
auto f() { return saturating_mod(i32{static_cast<std::int32_t>(10)}, i32{static_cast<std::int32_t>(0)}); }
#endif
#if SN_CASE == 380
auto f() { return overflowing_div(i32{static_cast<std::int32_t>(10)}, i32{static_cast<std::int32_t>(0)}).first; }
#endif
#if SN_CASE == 381
auto f() { return overflowing_mod(i32{static_cast<std::int32_t>(10)}, i32{static_cast<std::int32_t>(0)}).first; }
#endif
#if SN_CASE == 382
auto f() { return strict_div(i32{static_cast<std::int32_t>(10)}, i32{static_cast<std::int32_t>(0)}); }
#endif
#if SN_CASE == 383
auto f() { return strict_add(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(1)}); }
#endif
#if SN_CASE == 384
auto f() { return sat_i64{static_cast<std::int64_t>(10)} / sat_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 385
auto f() { return sat_i64{static_cast<std::int64_t>(10)} % sat_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 386
auto f(sat_i64 x) { return x / sat_i64{static_cast<std::int64_t>(0)}; }
#endif
#if SN_CASE == 387
auto f() { return saturating_div(i64{static_cast<std::int64_t>(10)}, i64{static_cast<std::int64_t>(0)}); }
#endif
#if SN_CASE == 388
auto f() { return saturating_mod(i64{static_cast<std::int64_t>(10)}, i64{static_cast<std::int64_t>(0)}); }
#endif
#if SN_CASE == 389
auto f() { return overflowing_div(i64{static_cast<std::int64_t>(10)}, i64{static_cast<std::int64_t>(0)}).first; }
#endif
#if SN_CASE == 390
auto f() { return overflowing_mod(i64{static_cast<std::int64_t>(10)}, i64{static_cast<std::int64_t>(0)}).first; }
#endif
#if SN_CASE == 391
auto f() { return strict_div(i64{static_cast<std::int64_t>(10)}, i64{static_cast<std::int64_t>(0)}); }
#endif
#if SN_CASE == 392
auto f() { return strict_add(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(1)}); }
#endif
int main() { return 0; }
