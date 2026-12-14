// As throws.cpp but with a local EXPECT_THROWS (no Boost.Core) and a choice of where the lines sit:
// SN_WHERE 1: in main; 2: in a static function called once from main; 3: in an external function;
// 4: in an external function called from a loop in main.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

static int g_caught {0};
static int g_missed {0};

#define EXPECT_THROWS(expr, exception_type) \
    try { static_cast<void>(expr); ++g_missed; } catch (const exception_type&) { ++g_caught; }

#if SN_OP == 1
#define LINES_1 EXPECT_THROWS(u32{10} / u32{0}, std::domain_error)
#define LINES_REST \
    EXPECT_THROWS(u32{20} / u32{0}, std::domain_error) \
    EXPECT_THROWS(u32{30} / u32{0}, std::domain_error) \
    EXPECT_THROWS(u32{40} / u32{0}, std::domain_error) \
    EXPECT_THROWS(u32{50} / u32{0}, std::domain_error)
#elif SN_OP == 2
#define LINES_1 EXPECT_THROWS(u8{200} + u8{100}, std::overflow_error)
#define LINES_REST \
    EXPECT_THROWS(u8{255} + u8{1}, std::overflow_error) \
    EXPECT_THROWS(u8{128} + u8{128}, std::overflow_error) \
    EXPECT_THROWS(u8{1} + u8{255}, std::overflow_error) \
    EXPECT_THROWS(u8{250} + u8{6}, std::overflow_error)
#elif SN_OP == 3
#define LINES_1 EXPECT_THROWS(u32{1} << u32{40}, std::overflow_error)
#define LINES_REST \
    EXPECT_THROWS(u32{1} << u32{32}, std::overflow_error) \
    EXPECT_THROWS(u32{1} << u32{33}, std::overflow_error) \
    EXPECT_THROWS(u32{2} << u32{50}, std::overflow_error) \
    EXPECT_THROWS(u32{3} << u32{60}, std::overflow_error)
#elif SN_OP == 4
#define LINES_1 EXPECT_THROWS(i32{INT32_MIN} / i32{-1}, std::overflow_error)
#define LINES_REST \
    EXPECT_THROWS(i32{10} / i32{0}, std::domain_error) \
    EXPECT_THROWS(i32{20} / i32{0}, std::domain_error) \
    EXPECT_THROWS(i32{30} / i32{0}, std::domain_error) \
    EXPECT_THROWS(i32{40} / i32{0}, std::domain_error)
#elif SN_OP == 5
#define LINES_1 EXPECT_THROWS(i32{INT32_MAX} + i32{1}, std::overflow_error)
#define LINES_REST \
    EXPECT_THROWS(i32{INT32_MAX} + i32{2}, std::overflow_error) \
    EXPECT_THROWS(i32{INT32_MAX} + i32{3}, std::overflow_error) \
    EXPECT_THROWS(i32{INT32_MAX} + i32{4}, std::overflow_error) \
    EXPECT_THROWS(i32{INT32_MAX} + i32{5}, std::overflow_error)
#elif SN_OP == 6
#define LINES_1 EXPECT_THROWS(u32{0} - u32{1}, std::underflow_error)
#define LINES_REST \
    EXPECT_THROWS(u32{0} - u32{2}, std::underflow_error) \
    EXPECT_THROWS(u32{1} - u32{3}, std::underflow_error) \
    EXPECT_THROWS(u32{2} - u32{4}, std::underflow_error) \
    EXPECT_THROWS(u32{3} - u32{5}, std::underflow_error)
#elif SN_OP == 7
#define LINES_1 EXPECT_THROWS(u32{65536} * u32{65536}, std::overflow_error)
#define LINES_REST \
    EXPECT_THROWS(u32{65537} * u32{65536}, std::overflow_error) \
    EXPECT_THROWS(u32{65538} * u32{65536}, std::overflow_error) \
    EXPECT_THROWS(u32{65539} * u32{65536}, std::overflow_error) \
    EXPECT_THROWS(u32{65540} * u32{65536}, std::overflow_error)
#endif

#if SN_LINES == 1
#define ALL_LINES LINES_1
#else
#define ALL_LINES LINES_1 LINES_REST
#endif

#if SN_WHERE == 1
int main()
{
    ALL_LINES
    std::printf("caught %d missed %d\n", g_caught, g_missed);
    return 0;
}
#elif SN_WHERE == 2
static void test_ops() { ALL_LINES }
int main()
{
    test_ops();
    std::printf("caught %d missed %d\n", g_caught, g_missed);
    return 0;
}
#elif SN_WHERE == 3
void test_ops() { ALL_LINES }
int main()
{
    test_ops();
    std::printf("caught %d missed %d\n", g_caught, g_missed);
    return 0;
}
#elif SN_WHERE == 4
void test_ops() { ALL_LINES }
int main(int argc, char**)
{
    for (int i {0}; i < argc * 3; ++i) { test_ops(); }
    std::printf("caught %d missed %d\n", g_caught, g_missed);
    return 0;
}
#endif
