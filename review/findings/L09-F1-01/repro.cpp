// L09-F1-01: div_ceil and next_multiple_of do not compile for any signed safe type.
//
// Without SN_CALL this TU is the control: both functions on u32 must build and return the
// documented values. With -DSN_CALL=<1..8> the same checks run on i8, i16, i32,
// i64, i128, sat_i32, a signed handler type or a bounded_int. run.sh builds every variant; a
// variant that does not build is the violation.

#include <boost/safe_numbers.hpp>

#include <cstdio>

using namespace boost::safe_numbers;

namespace
{

struct fallback_handler
{
    template <typename T>
    constexpr auto on_error(error_kind, T fallback, const char*) const noexcept -> T
    {
        return fallback;
    }
};

#if !defined(SN_CALL)
using test_type = u32;
using raw_type = std::uint32_t;
#define SN_NAME "u32"
#elif SN_CALL == 1
using test_type = i8;
using raw_type = std::int8_t;
#define SN_NAME "i8"
#elif SN_CALL == 2
using test_type = i16;
using raw_type = std::int16_t;
#define SN_NAME "i16"
#elif SN_CALL == 3
using test_type = i32;
using raw_type = std::int32_t;
#define SN_NAME "i32"
#elif SN_CALL == 4
using test_type = i64;
using raw_type = std::int64_t;
#define SN_NAME "i64"
#elif SN_CALL == 5
using test_type = i128;
using raw_type = boost::int128::int128;
#define SN_NAME "i128"
#elif SN_CALL == 6
using test_type = sat_i32;
using raw_type = std::int32_t;
#define SN_NAME "sat_i32"
#elif SN_CALL == 7
using test_type = basic_i32<fallback_handler>;
using raw_type = std::int32_t;
#define SN_NAME "basic_i32<handler>"
#else
using test_type = bounded_int<-100, 100>;
using raw_type = std::int8_t;
#define SN_NAME "bounded_int<-100, 100>"
#endif

constexpr auto mk(const int v) -> test_type
{
    return test_type {static_cast<raw_type>(v)};
}

auto check(const char* call, const test_type got, const int want) -> int
{
    if (got == mk(want))
    {
        return 0;
    }
    std::printf("VIOLATION: %s on %s did not return %d\n", call, SN_NAME, want);
    return 1;
}

} // namespace

int main()
{
    auto bad {0};

    // Non-negative operands: the documented results (C.UTIL.DIVCEIL.1 (d): div_ceil(i32{7}, i32{2}) == i32{4})
    bad += check("div_ceil(7, 2)", div_ceil(mk(7), mk(2)), 4);
    bad += check("div_ceil(6, 2)", div_ceil(mk(6), mk(2)), 3);
    bad += check("div_ceil(0, 5)", div_ceil(mk(0), mk(5)), 0);
    bad += check("next_multiple_of(7, 2)", next_multiple_of(mk(7), mk(2)), 8);
    bad += check("next_multiple_of(8, 2)", next_multiple_of(mk(8), mk(2)), 8);
    bad += check("next_multiple_of(0, 2)", next_multiple_of(mk(0), mk(2)), 0);

    if (bad == 0)
    {
        std::printf("ok: div_ceil and next_multiple_of on %s\n", SN_NAME);
    }
    return bad == 0 ? 0 : 1;
}
