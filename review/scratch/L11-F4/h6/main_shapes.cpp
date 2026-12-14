// Shapes of ordinary test and application code, GCC -O2, macro on. Each contains a constant
// violation that C.CA.DIAG.1 lists, next to ordinary uses of the same operator.
#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if SN_CASE == 1
// the CAUTION of the page: BOOST_TEST_THROWS(x / u32{0}, std::domain_error), in main, after a valid test
int main()
{
    const u32 x {10U};
    BOOST_TEST_EQ(static_cast<std::uint32_t>(x / u32 {2U}), 5U);
    BOOST_TEST_THROWS(x / u32 {0}, std::domain_error);
    return boost::report_errors();
}
#elif SN_CASE == 2
// the same with the CAUTION line alone
int main()
{
    const u32 x {10U};
    BOOST_TEST_THROWS(x / u32 {0}, std::domain_error);
    return boost::report_errors();
}
#elif SN_CASE == 3
// a test function called once from main
static void test_division()
{
    const u32 x {10U};
    BOOST_TEST_EQ(static_cast<std::uint32_t>(x / u32 {2U}), 5U);
    BOOST_TEST_THROWS(x / u32 {0}, std::domain_error);
}
int main()
{
    test_division();
    return boost::report_errors();
}
#elif SN_CASE == 4
// application code in main: two divisions, the second by a constant zero
int main(int argc, char**)
{
    const u32 total {static_cast<std::uint32_t>(argc) * 100U};
    const u32 parts {static_cast<std::uint32_t>(argc)};
    const u32 each {total / parts};
    const u32 rest {total / u32 {0}};
    std::printf("%u %u\n", static_cast<std::uint32_t>(each), static_cast<std::uint32_t>(rest));
    return 0;
}
#elif SN_CASE == 5
// the same in a function called once from main
static u32 share(const u32 total, const u32 parts)
{
    const u32 each {total / parts};
    const u32 rest {total / u32 {0}};
    return each + rest;
}
int main(int argc, char**)
{
    std::printf("%u\n", static_cast<std::uint32_t>(share(u32 {static_cast<std::uint32_t>(argc) * 100U}, u32 {static_cast<std::uint32_t>(argc)})));
    return 0;
}
#elif SN_CASE == 6
// additions in main
int main(int argc, char**)
{
    const u8 a {static_cast<std::uint8_t>(argc)};
    const u8 b {a + a};
    const u8 c {u8 {200} + u8 {100}};
    std::printf("%u %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(b)), static_cast<unsigned>(static_cast<std::uint8_t>(c)));
    return 0;
}
#elif SN_CASE == 7
// shifts in main
int main(int argc, char**)
{
    const u32 a {static_cast<std::uint32_t>(argc)};
    const u32 b {a << u32 {3U}};
    const u32 c {u32 {1} << u32 {40}};
    std::printf("%u %u\n", static_cast<std::uint32_t>(b), static_cast<std::uint32_t>(c));
    return 0;
}
#elif SN_CASE == 8
// signed MIN / -1 in main next to a division
int main(int argc, char**)
{
    const i32 a {argc};
    const i32 b {a / i32 {3}};
    const i32 c {i32 {INT32_MIN} / i32 {-1}};
    std::printf("%d %d\n", static_cast<std::int32_t>(b), static_cast<std::int32_t>(c));
    return 0;
}
#elif SN_CASE == 9
// error path: a constant violation in a catch handler of an ordinary function
[[gnu::noinline]] u32 parse(const char* s) { if (s == nullptr) { throw std::invalid_argument("null"); } return u32 {static_cast<std::uint32_t>(s[0])}; }
u32 scaled(const char* s, const u32 d)
{
    try
    {
        return parse(s) / d;
    }
    catch (const std::invalid_argument&)
    {
        return u32 {100U} / u32 {0};
    }
}
int main(int argc, char** argv) { std::printf("%u\n", static_cast<std::uint32_t>(scaled(argv[0], u32 {static_cast<std::uint32_t>(argc)}))); return 0; }
#endif
