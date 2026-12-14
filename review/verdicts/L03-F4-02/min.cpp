// L03-F4-02 validator minimization. No harness headers.
// C.CONV.TARGETS.1 and C.API.IMPLICIT.1: a safe integer must not convert to bool (also
// contextually), to a character type or to a floating-point type. Oracle: TU fails to compile.
//
// Build with -DFORM=n. Default FORM=1 is the smallest violating TU: `if (u8)`.
//   FORM 1..19   uses that must not compile. If the TU builds it returns 1 (violation).
//   FORM 50..53  controls that must compile (documented usage). They return 0.
//   FORM 60..65  controls that are expected to be rejected by the compiler.
// The printed value is information only: clause (d) leaves it unspecified.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

#ifndef FORM
#define FORM 1
#endif

// Runtime values the optimizer and the compile-assert mode can not see through
volatile std::uint8_t v_u8_2 {2};
volatile std::uint8_t v_u8_0 {0};
volatile std::uint32_t v_u32_2 {2};
volatile std::int32_t v_i32_65 {65};

int main()
{
    const u8 two {static_cast<std::uint8_t>(v_u8_2)};
    const u8 zero {static_cast<std::uint8_t>(v_u8_0)};
    const u32 wide_two {static_cast<std::uint32_t>(v_u32_2)};
    const i32 sixty_five {static_cast<std::int32_t>(v_i32_65)};
    static_cast<void>(two);
    static_cast<void>(zero);
    static_cast<void>(wide_two);
    static_cast<void>(sixty_five);

    try
    {
#if FORM == 1
        if (two)
        {
            std::printf("VIOLATION: if (u8{2}) compiles; true branch\n");
            return 1;
        }
        std::printf("VIOLATION: if (u8{2}) compiles; false branch\n");
        return 1;
#elif FORM == 2
        int n {0};
        while (zero)
        {
            ++n;
            break;
        }
        std::printf("VIOLATION: while (u8{0}) compiles; iterations=%d\n", n);
        return 1;
#elif FORM == 3
        const bool b {!two};
        std::printf("VIOLATION: !u8{2} compiles; value=%d\n", static_cast<int>(b));
        return 1;
#elif FORM == 4
        const bool b {two && zero};
        std::printf("VIOLATION: u8{2} && u8{0} compiles; value=%d\n", static_cast<int>(b));
        return 1;
#elif FORM == 5
        const bool b {two || zero};
        std::printf("VIOLATION: u8{2} || u8{0} compiles; value=%d\n", static_cast<int>(b));
        return 1;
#elif FORM == 6
        const int r {two ? 1 : 2};
        std::printf("VIOLATION: u8{2} ? 1 : 2 compiles; value=%d\n", r);
        return 1;
#elif FORM == 7
        const bool b {static_cast<bool>(two)};
        std::printf("VIOLATION: static_cast<bool>(u8{2}) compiles; value=%d\n", static_cast<int>(b));
        return 1;
#elif FORM == 8
        if (wide_two)
        {
            std::printf("VIOLATION: if (u32{2}) compiles; true branch\n");
            return 1;
        }
        std::printf("VIOLATION: if (u32{2}) compiles; false branch\n");
        return 1;
#elif FORM == 9
        const u128 x {boost::int128::uint128 {static_cast<std::uint64_t>(v_u32_2) - 1U}};
        if (x)
        {
            std::printf("VIOLATION: if (u128{1}) compiles; true branch\n");
            return 1;
        }
        std::printf("VIOLATION: if (u128{1}) compiles; false branch\n");
        return 1;
#elif FORM == 10
        const sat_u8 x {static_cast<std::uint8_t>(v_u8_2)};
        if (x)
        {
            std::printf("VIOLATION: if (sat_u8{2}) compiles; true branch\n");
            return 1;
        }
        std::printf("VIOLATION: if (sat_u8{2}) compiles; false branch\n");
        return 1;
#elif FORM == 11
        const bounded_uint<0U, 100U> x {static_cast<std::uint8_t>(v_u8_2)};
        if (x)
        {
            std::printf("VIOLATION: if (bounded_uint<0U, 100U>{2}) compiles; true branch\n");
            return 1;
        }
        std::printf("VIOLATION: if (bounded_uint<0U, 100U>{2}) compiles; false branch\n");
        return 1;
#elif FORM == 12
        const char8_t c {static_cast<char8_t>(two)};
        std::printf("VIOLATION: static_cast<char8_t>(u8{2}) compiles; value=%u\n", static_cast<unsigned>(c));
        return 1;
#elif FORM == 13
        const char16_t c {static_cast<char16_t>(wide_two)};
        std::printf("VIOLATION: static_cast<char16_t>(u32{2}) compiles; value=%u\n", static_cast<unsigned>(c));
        return 1;
#elif FORM == 14
        const char32_t c {static_cast<char32_t>(wide_two)};
        std::printf("VIOLATION: static_cast<char32_t>(u32{2}) compiles; value=%u\n", static_cast<unsigned>(c));
        return 1;
#elif FORM == 15
        const char c {static_cast<char>(sixty_five)};
        std::printf("VIOLATION: static_cast<char>(i32{65}) compiles; value=%d\n", static_cast<int>(c));
        return 1;
#elif FORM == 16
        const wchar_t c {static_cast<wchar_t>(sixty_five)};
        std::printf("VIOLATION: static_cast<wchar_t>(i32{65}) compiles; value=%ld\n", static_cast<long>(c));
        return 1;
#elif FORM == 17
        const float f {static_cast<float>(sixty_five)};
        std::printf("VIOLATION: static_cast<float>(i32{65}) compiles; value=%g\n", static_cast<double>(f));
        return 1;
#elif FORM == 18
        const i64 x {static_cast<std::int64_t>(v_i32_65)};
        const double d {static_cast<double>(x)};
        std::printf("VIOLATION: static_cast<double>(i64{65}) compiles; value=%g\n", d);
        return 1;
#elif FORM == 19
        const i8 x {static_cast<std::int8_t>(v_i32_65)};
        const long double d {static_cast<long double>(x)};
        std::printf("VIOLATION: static_cast<long double>(i8{65}) compiles; value=%Lg\n", d);
        return 1;

// Controls that must compile and return 0
#elif FORM == 50
        return (two != u8 {}) ? 0 : 3;
#elif FORM == 51
        return (static_cast<std::uint8_t>(two) == 2U) ? 0 : 3;
#elif FORM == 52
        return (static_cast<std::uint32_t>(wide_two) == 2U) ? 0 : 3;
#elif FORM == 53
        return (static_cast<std::int64_t>(sixty_five) == 65) ? 0 : 3;

// Controls that are expected to be rejected
#elif FORM == 60
        if (sixty_five)
        {
            return 4;
        }
        return 4;
#elif FORM == 61
        return static_cast<bool>(sixty_five) ? 4 : 4;
#elif FORM == 62
        return static_cast<float>(wide_two) > 0.0F ? 4 : 4;
#elif FORM == 63
        const f64 x {1.0};
        if (x)
        {
            return 4;
        }
        return 4;
#elif FORM == 64
        const bool b = two;
        return b ? 4 : 4;
#elif FORM == 65
        const bounded_int<-5, 5> x {static_cast<std::int8_t>(1)};
        if (x)
        {
            return 4;
        }
        return 4;
#else
#error "unknown FORM"
#endif
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: form %d compiles; it throws \"%s\"\n", FORM, e.what());
        return 1;
    }
}
