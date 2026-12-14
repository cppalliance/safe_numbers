// L03-F4-02: safe integer types convert to bool (also contextually), to character types and to
// floating-point types, although none of these conversions is part of the API (C.CONV.TARGETS.1).
//
// -DSN_FORM=0   positive control: the documented comparison form; must build and return 0.
// -DSN_FORM=100 negative control: `if (i32)`; must be rejected (run.sh checks the diagnostic).
// -DSN_FORM=<1..19> one use that must not compile. If it compiles, the program reports it,
//               prints what the conversion did (information only) and returns 1.
// run.sh builds every variant; a variant 1..19 that builds is the violation.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>

#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

#ifndef SN_FORM
#error "define SN_FORM"
#endif

namespace
{

// Runs f, which returns a short description of the branch taken or of the value.
template <typename F>
void report(const char* form, F f)
{
    try
    {
        const char* seen {f()};
        std::printf("VIOLATION: %s compiles (observed: %s)\n", form, seen);
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: %s compiles (observed: it throws \"%s\")\n", form, e.what());
    }
}

} // namespace

int main()
{
    const u8 one {sn::opaque(std::uint8_t {1})};
    const u8 two {sn::opaque(std::uint8_t {2})};
    const u8 zero {sn::opaque(std::uint8_t {0})};
    const u32 wide_two {sn::opaque(std::uint32_t {2})};
    const i32 sixty_five {sn::opaque(std::int32_t {65})};
    static_cast<void>(one);
    static_cast<void>(two);
    static_cast<void>(zero);
    static_cast<void>(wide_two);
    static_cast<void>(sixty_five);

#if SN_FORM == 0
    if (two != u8 {})
    {
        return 0;
    }
    std::printf("control failed: u8 {2} != u8 {} is false\n");
    return 2;
#elif SN_FORM == 100
    if (sixty_five)
    {
        return 0;
    }
    return 0;
#elif SN_FORM == 1
    report("if (x) with x a u8", [&]
    {
        if (two)
        {
            return "u8 {2} takes the true branch";
        }
        return "u8 {2} takes the false branch";
    });
    return 1;
#elif SN_FORM == 2
    report("while (x) with x a u8", [&]
    {
        while (zero)
        {
            return "u8 {0} enters the loop";
        }
        return "u8 {0} does not enter the loop";
    });
    return 1;
#elif SN_FORM == 3
    report("!x with x a u8", [&] { return !two ? "!u8 {2} is true" : "!u8 {2} is false"; });
    return 1;
#elif SN_FORM == 4
    report("x && y with x, y u8", [&] { return (two && zero) ? "u8 {2} && u8 {0} is true" : "u8 {2} && u8 {0} is false"; });
    return 1;
#elif SN_FORM == 5
    report("x || y with x, y u8", [&] { return (two || zero) ? "u8 {2} || u8 {0} is true" : "u8 {2} || u8 {0} is false"; });
    return 1;
#elif SN_FORM == 6
    report("x ? a : b with x a u8", [&] { return two ? "u8 {2} selects the first operand" : "u8 {2} selects the second operand"; });
    return 1;
#elif SN_FORM == 7
    report("static_cast<bool>(x) with x a u8", [&] { return static_cast<bool>(two) ? "static_cast<bool>(u8 {2}) is true" : "static_cast<bool>(u8 {2}) is false"; });
    return 1;
#elif SN_FORM == 8
    report("if (x) with x a u32", [&]
    {
        if (wide_two)
        {
            return "u32 {2} takes the true branch";
        }
        return "u32 {2} takes the false branch";
    });
    return 1;
#elif SN_FORM == 9
    report("if (x) with x a u128", [&]
    {
        const u128 x {boost::int128::uint128 {sn::opaque(std::uint64_t {1})}};
        if (x)
        {
            return "u128 {1} takes the true branch";
        }
        return "u128 {1} takes the false branch";
    });
    return 1;
#elif SN_FORM == 10
    report("if (x) with x a sat_u8", [&]
    {
        const sat_u8 x {sn::opaque(std::uint8_t {1})};
        if (x)
        {
            return "sat_u8 {1} takes the true branch";
        }
        return "sat_u8 {1} takes the false branch";
    });
    return 1;
#elif SN_FORM == 11
    report("if (x) with x a bounded_uint<0U, 100U>", [&]
    {
        const bounded_uint<0U, 100U> x {sn::opaque(std::uint8_t {1})};
        if (x)
        {
            return "bounded_uint<0U, 100U> {1} takes the true branch";
        }
        return "bounded_uint<0U, 100U> {1} takes the false branch";
    });
    return 1;
#elif SN_FORM == 12
    report("static_cast<char8_t>(x) with x a u8", [&] { return static_cast<char8_t>(one) == u8'\x01' ? "u8 {1} gives char8_t 1" : "u8 {1} gives another char8_t"; });
    return 1;
#elif SN_FORM == 13
    report("static_cast<char16_t>(x) with x a u32", [&] { return static_cast<char16_t>(wide_two) == u'\x02' ? "u32 {2} gives char16_t 2" : "u32 {2} gives another char16_t"; });
    return 1;
#elif SN_FORM == 14
    report("static_cast<char32_t>(x) with x a u32", [&] { return static_cast<char32_t>(wide_two) == U'\x02' ? "u32 {2} gives char32_t 2" : "u32 {2} gives another char32_t"; });
    return 1;
#elif SN_FORM == 15
    report("static_cast<char>(x) with x an i32", [&] { return static_cast<char>(sixty_five) == 'A' ? "i32 {65} gives 'A'" : "i32 {65} gives another char"; });
    return 1;
#elif SN_FORM == 16
    report("static_cast<wchar_t>(x) with x an i32", [&] { return static_cast<wchar_t>(sixty_five) == L'A' ? "i32 {65} gives L'A'" : "i32 {65} gives another wchar_t"; });
    return 1;
#elif SN_FORM == 17
    report("static_cast<float>(x) with x an i32", [&] { return static_cast<float>(sixty_five) == 65.0F ? "i32 {65} gives 65.0F" : "i32 {65} gives another float"; });
    return 1;
#elif SN_FORM == 18
    report("static_cast<double>(x) with x an i64", [&]
    {
        const i64 x {sn::opaque(std::int64_t {65})};
        return static_cast<double>(x) == 65.0 ? "i64 {65} gives 65.0" : "i64 {65} gives another double";
    });
    return 1;
#elif SN_FORM == 19
    report("static_cast<long double>(x) with x an i8", [&]
    {
        const i8 x {sn::opaque(std::int8_t {65})};
        return static_cast<long double>(x) == 65.0L ? "i8 {65} gives 65.0L" : "i8 {65} gives another long double";
    });
    return 1;
#else
#error "SN_FORM must be 0, 100 or 1..19"
#endif
}
