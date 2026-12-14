// L11-F4-01 validator sweep. Each SW_FORM is one function with constant operands that the
// compile_time_checks.adoc table lists as diagnosed. Compiled to an object file only.
//
// 1..19  : C.CA.DIAG.1 (b), MIN / -1 and MIN % -1.
// 40..52 : the other rows of the table with the default operators, as a control for the
//          "Clang catches the common cases" hedge.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

#define SW_MIN(T, B) T {std::numeric_limits<B>::min()}
#define SW_NEG1(T, B) T {static_cast<B>(-1)}

#if SW_FORM == 1
auto op() { return SW_MIN(i8, std::int8_t) / SW_NEG1(i8, std::int8_t); }
#elif SW_FORM == 2
auto op() { return SW_MIN(i8, std::int8_t) % SW_NEG1(i8, std::int8_t); }
#elif SW_FORM == 3
auto op() { return SW_MIN(i16, std::int16_t) / SW_NEG1(i16, std::int16_t); }
#elif SW_FORM == 4
auto op() { return SW_MIN(i16, std::int16_t) % SW_NEG1(i16, std::int16_t); }
#elif SW_FORM == 5
auto op() { return SW_MIN(i32, std::int32_t) / SW_NEG1(i32, std::int32_t); }
#elif SW_FORM == 6
auto op() { return SW_MIN(i32, std::int32_t) % SW_NEG1(i32, std::int32_t); }
#elif SW_FORM == 7
auto op() { return SW_MIN(i64, std::int64_t) / SW_NEG1(i64, std::int64_t); }
#elif SW_FORM == 8
auto op() { return SW_MIN(i64, std::int64_t) % SW_NEG1(i64, std::int64_t); }
#elif SW_FORM == 9
auto op() { return SW_MIN(strict_i8, std::int8_t) / SW_NEG1(strict_i8, std::int8_t); }
#elif SW_FORM == 10
auto op() { return SW_MIN(strict_i16, std::int16_t) % SW_NEG1(strict_i16, std::int16_t); }
#elif SW_FORM == 11
auto op() { return SW_MIN(strict_i32, std::int32_t) / SW_NEG1(strict_i32, std::int32_t); }
#elif SW_FORM == 12
auto op() { return SW_MIN(strict_i32, std::int32_t) % SW_NEG1(strict_i32, std::int32_t); }
#elif SW_FORM == 13
auto op() { return SW_MIN(strict_i64, std::int64_t) / SW_NEG1(strict_i64, std::int64_t); }
#elif SW_FORM == 14
auto op() { return strict_div(SW_MIN(i32, std::int32_t), SW_NEG1(i32, std::int32_t)); }
#elif SW_FORM == 15
auto op() { return strict_mod(SW_MIN(i32, std::int32_t), SW_NEG1(i32, std::int32_t)); }
#elif SW_FORM == 16
auto op() { auto v {SW_MIN(i32, std::int32_t)}; v /= SW_NEG1(i32, std::int32_t); return v; }
#elif SW_FORM == 17
auto op() { auto v {SW_MIN(i64, std::int64_t)}; v %= SW_NEG1(i64, std::int64_t); return v; }
#elif SW_FORM == 18
auto op() { const i32 a {INT32_MIN}; const i32 b {-1}; return a / b; }
#elif SW_FORM == 19
constexpr i32 sw_a {INT32_MIN};
constexpr i32 sw_b {-1};
auto op() { return sw_a / sw_b; }

#elif SW_FORM == 40
auto op() { return u32 {10U} / u32 {0U}; }
#elif SW_FORM == 41
auto op() { return u32 {10U} % u32 {0U}; }
#elif SW_FORM == 42
auto op() { return i32 {10} / i32 {0}; }
#elif SW_FORM == 43
auto op() { return i32 {10} % i32 {0}; }
#elif SW_FORM == 44
auto op() { return u8 {static_cast<std::uint8_t>(200)} + u8 {static_cast<std::uint8_t>(100)}; }
#elif SW_FORM == 45
auto op() { return u8 {static_cast<std::uint8_t>(1)} - u8 {static_cast<std::uint8_t>(2)}; }
#elif SW_FORM == 46
auto op() { return u32 {0x10000U} * u32 {0x10000U}; }
#elif SW_FORM == 47
auto op() { return i32 {INT32_MAX} + i32 {1}; }
#elif SW_FORM == 48
auto op() { return i32 {INT32_MIN} - i32 {1}; }
#elif SW_FORM == 49
auto op() { return i32 {INT32_MAX} * i32 {2}; }
#elif SW_FORM == 50
auto op() { return u32 {1U} << u32 {40U}; }
#elif SW_FORM == 51
auto op() { return u32 {1U} >> u32 {40U}; }
#elif SW_FORM == 52
auto op() { return div_ceil(u32 {10U}, u32 {0U}); }
#else
#  error "unknown SW_FORM"
#endif
