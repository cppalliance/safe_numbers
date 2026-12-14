// L04-F1-01: to_chars in base 2 of a value that uses every bit of its type is rejected in constant
// evaluation by Clang (Boost.Charconv steps a pointer to one before the start of its digit buffer),
// although the same call succeeds at runtime and C.CHARCONV.TO.1 says the function is constexpr.
// Prints "VIOLATION: ..." and returns 1 when a subject call is not a constant expression.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <system_error>

using namespace boost::safe_numbers;

// Number of characters to_chars writes in the given base, or -1 on error
template <class T>
constexpr int width(const T v, const int base)
{
    char buf[140] {};
    const auto r {boost::charconv::to_chars(buf, buf + 140, v, base)};
    return r.ec == std::errc {} ? static_cast<int>(r.ptr - buf) : -1;
}

template <class T>
constexpr int width_base2(const T v)
{
    return width(v, 2);
}

// Runtime check: the call succeeds and writes exactly `want`
template <class T>
bool runtime_text_is(const T v, const char* want)
{
    char buf[140] {};
    const auto r {boost::charconv::to_chars(buf, buf + 140, sn::opaque(v), sn::opaque(2))};
    return r.ec == std::errc {} && static_cast<std::size_t>(r.ptr - buf) == std::strlen(want) &&
           std::memcmp(buf, want, std::strlen(want)) == 0;
}

constexpr boost::int128::uint128 u128_max_raw {UINT64_MAX, UINT64_MAX};

int main()
{
    auto bad {0};

    // Controls: one bit below the top in base 2, and the full-width value in other bases,
    // are constant expressions in every config
    static_assert(SN_IS_CONSTANT(width_base2(u8 {127})));
    static_assert(width_base2(u8 {127}) == 7);
    static_assert(SN_IS_CONSTANT(width_base2(i8 {-127})));
    static_assert(SN_IS_CONSTANT(width(u8 {255}, 16)));
    static_assert(SN_IS_CONSTANT(width(u8 {255}, 10)));
    static_assert(SN_IS_CONSTANT(width(u8 {255}, 3)));

    struct row
    {
        const char* what;
        bool is_constant;
        bool runtime_ok;
    };
    const row rows[] {
        {"to_chars(u8{255}, base 2)", SN_IS_CONSTANT(width_base2(u8 {255})), runtime_text_is(u8 {255}, "11111111")},
        {"to_chars(u8{128}, base 2)", SN_IS_CONSTANT(width_base2(u8 {128})), runtime_text_is(u8 {128}, "10000000")},
        {"to_chars(u16{65535}, base 2)", SN_IS_CONSTANT(width_base2(u16 {65535})),
         runtime_text_is(u16 {65535}, "1111111111111111")},
        {"to_chars(u32{4294967295}, base 2)", SN_IS_CONSTANT(width_base2(u32 {4294967295U})),
         runtime_text_is(u32 {4294967295U}, "11111111111111111111111111111111")},
        {"to_chars(u64{2^64-1}, base 2)", SN_IS_CONSTANT(width_base2(u64 {UINT64_MAX})),
         runtime_text_is(u64 {UINT64_MAX}, "1111111111111111111111111111111111111111111111111111111111111111")},
        {"to_chars(u128{2^128-1}, base 2)", SN_IS_CONSTANT(width_base2(u128 {u128_max_raw})),
         width_base2(sn::opaque(u128 {u128_max_raw})) == 128},
        {"to_chars(i8{-128}, base 2)", SN_IS_CONSTANT(width_base2(i8 {std::numeric_limits<std::int8_t>::min()})),
         runtime_text_is(i8 {std::numeric_limits<std::int8_t>::min()}, "-10000000")},
        {"to_chars(i32{-2^31}, base 2)", SN_IS_CONSTANT(width_base2(i32 {std::numeric_limits<std::int32_t>::min()})),
         runtime_text_is(i32 {std::numeric_limits<std::int32_t>::min()}, "-10000000000000000000000000000000")},
        {"to_chars(sat_u8{255}, base 2)", SN_IS_CONSTANT(width_base2(sat_u8 {255})), runtime_text_is(sat_u8 {255}, "11111111")},
    };

    for (const auto& r : rows)
    {
        if (!r.runtime_ok)
        {
            std::printf("VIOLATION: %s: wrong text or error at runtime\n", r.what);
            ++bad;
        }
        else if (!r.is_constant)
        {
            std::printf("VIOLATION: %s is not a constant expression; the same call succeeds at runtime\n", r.what);
            ++bad;
        }
    }

    if (bad == 0)
    {
        std::printf("ok: every base 2 to_chars call is a constant expression and matches runtime\n");
    }
    return bad == 0 ? 0 : 1;
}
