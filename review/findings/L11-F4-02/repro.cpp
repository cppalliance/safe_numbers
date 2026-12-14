// L11-F4-02: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, GCC does not report constant
// violations that sit in code it does not inline the operator helpers into: several tests of the
// documented exception in main (-O2), the page's examples next to another use of the operator
// (-Os), any example (-Og).
//
// SN_OP 1 to 3 selects the operator of the page's first three examples (:66-68).
// SN_LINES 1 or 5 is the number of constant violations in main, each inside its own try block:
// the shape of `BOOST_TEST_THROWS(x / u32{0}, std::domain_error)` in the CAUTION of the page.
// SN_OTHER_USE adds one function that uses the same operator on runtime operands, as the page's
// listing does with `u32 ok(u32 a, u32 b) { return a / b; }` (:71).
// Every violation must be a build error. If the program builds, it runs them and reports how many
// threw at runtime.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if !defined(SN_OP) || !defined(SN_LINES)
#  error "define SN_OP and SN_LINES"
#endif
#ifndef SN_LEVEL
#  define SN_LEVEL "the level of the config"
#endif

static int g_caught {0};
static int g_returned {0};

#define EXPECT_THROWS(expr, exception_type) \
    try { static_cast<void>(expr); ++g_returned; } catch (const exception_type&) { ++g_caught; }

#if SN_OP == 1
#  define SN_TEXT "u32{10} / u32{0}"
#  define SN_FIRST EXPECT_THROWS(u32{10} / u32{0}, std::domain_error)
#  define SN_REST \
    EXPECT_THROWS(u32{20} / u32{0}, std::domain_error) \
    EXPECT_THROWS(u32{30} / u32{0}, std::domain_error) \
    EXPECT_THROWS(u32{40} / u32{0}, std::domain_error) \
    EXPECT_THROWS(u32{50} / u32{0}, std::domain_error)
#  ifdef SN_OTHER_USE
u32 ok(u32 a, u32 b) { return a / b; }
#  endif
#elif SN_OP == 2
#  define SN_TEXT "u8{200} + u8{100}"
#  define SN_FIRST EXPECT_THROWS(u8{200} + u8{100}, std::overflow_error)
#  define SN_REST \
    EXPECT_THROWS(u8{255} + u8{1}, std::overflow_error) \
    EXPECT_THROWS(u8{128} + u8{128}, std::overflow_error) \
    EXPECT_THROWS(u8{1} + u8{255}, std::overflow_error) \
    EXPECT_THROWS(u8{250} + u8{6}, std::overflow_error)
#  ifdef SN_OTHER_USE
u8 ok(u8 a, u8 b) { return a + b; }
#  endif
#elif SN_OP == 3
#  define SN_TEXT "u32{1} << u32{40}"
#  define SN_FIRST EXPECT_THROWS(u32{1} << u32{40}, std::overflow_error)
#  define SN_REST \
    EXPECT_THROWS(u32{1} << u32{32}, std::overflow_error) \
    EXPECT_THROWS(u32{1} << u32{33}, std::overflow_error) \
    EXPECT_THROWS(u32{2} << u32{50}, std::overflow_error) \
    EXPECT_THROWS(u32{3} << u32{60}, std::overflow_error)
#  ifdef SN_OTHER_USE
u32 ok(u32 a, u32 b) { return a << b; }
#  endif
#else
#  error "unknown SN_OP"
#endif

#ifdef SN_OTHER_USE
#  define SN_SHAPE ", next to one use of the operator on runtime operands"
#else
#  define SN_SHAPE ""
#endif

#ifdef BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE
#  define SN_ACTIVE "the header compiled the checks in"
#else
#  define SN_ACTIVE "the header left the checks out"
#endif

int main()
{
    SN_FIRST
#if SN_LINES == 5
    SN_REST
#endif

    std::printf("VIOLATION: %s: a main with %d constant violation(s) in try blocks (%s, ...)%s built with the macro defined (%s); at runtime %d threw and %d returned\n",
                SN_LEVEL, SN_LINES, SN_TEXT, SN_SHAPE, SN_ACTIVE, g_caught, g_returned);
    return 1;
}
