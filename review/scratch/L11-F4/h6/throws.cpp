// The CAUTION of compile_time_checks.adoc: a test such as
//   BOOST_TEST_THROWS(x / u32{0}, std::domain_error)
// "constructs a constant zero divisor, so it becomes a build error". SN_LINES such lines in main.
#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
#if SN_OP == 1
    const u32 x {10U};
    BOOST_TEST_THROWS(x / u32{0}, std::domain_error);
#  if SN_LINES >= 2
    BOOST_TEST_THROWS(x % u32{0}, std::domain_error);
    BOOST_TEST_THROWS(u32{7U} / u32{0}, std::domain_error);
#  endif
#  if SN_LINES >= 4
    BOOST_TEST_THROWS(u32{8U} / u32{0}, std::domain_error);
    BOOST_TEST_THROWS(u32{9U} % u32{0}, std::domain_error);
#  endif
#elif SN_OP == 2
    const u8 x {static_cast<std::uint8_t>(200)};
    BOOST_TEST_THROWS(x + u8{100}, std::overflow_error);
#  if SN_LINES >= 2
    BOOST_TEST_THROWS(x + x, std::overflow_error);
#  endif
#  if SN_LINES >= 4
    BOOST_TEST_THROWS(u8{255} + u8{1}, std::overflow_error);
    BOOST_TEST_THROWS(u8{128} + u8{128}, std::overflow_error);
#  endif
#elif SN_OP == 3
    const u32 x {1U};
    BOOST_TEST_THROWS(x << u32{40}, std::overflow_error);
#  if SN_LINES >= 2
    BOOST_TEST_THROWS(x << u32{32}, std::overflow_error);
#  endif
#  if SN_LINES >= 4
    BOOST_TEST_THROWS(u32{3U} << u32{31}, std::overflow_error);
    BOOST_TEST_THROWS(u32{0xFFU} << u32{28}, std::overflow_error);
#  endif
#elif SN_OP == 4
    const i32 x {INT32_MIN};
    BOOST_TEST_THROWS(x / i32{-1}, std::overflow_error);
#  if SN_LINES >= 2
    BOOST_TEST_THROWS(x / i32{0}, std::domain_error);
#  endif
#  if SN_LINES >= 4
    BOOST_TEST_THROWS(i32{5} / i32{0}, std::domain_error);
    BOOST_TEST_THROWS(i32{INT32_MIN} / i32{-1}, std::overflow_error);
#  endif
#endif
    return boost::report_errors();
}
