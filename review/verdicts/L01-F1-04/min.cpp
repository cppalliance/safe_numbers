// L01-F1-04 minimized (validator). C.CHARCONV.TO.1: integer to_chars "is constexpr".
// Base 2 with every bit of the type used is not a constant expression on Clang.
// A build failure of this TU is the violation. With -DMIN_RUNTIME_ONLY the failing
// assertions are removed and only the runtime output is checked against literals.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;

// Number of characters to_chars writes for value in base 2, or -1 on error
template <class T>
constexpr auto len2(const T value) -> int
{
    char buf[16] {};
    const auto r {boost::charconv::to_chars(buf, buf + 16, value, 2)};
    return r.ec == std::errc {} ? static_cast<int>(r.ptr - buf) : -1;
}

// Controls: top bit clear
static_assert(len2(u8 {std::uint8_t {127}}) == 7);
static_assert(len2(i8 {std::int8_t {-127}}) == 8);
static_assert(len2(std::uint8_t {127}) == 7);

#ifndef MIN_RUNTIME_ONLY
// Every bit used: 8 digits into Boost.Charconv's internal char buffer[8]
static_assert(len2(u8 {std::uint8_t {128}}) == 8);
static_assert(len2(i8 {std::int8_t {-128}}) == 9);
// The bare underlying type fails the same way, so the cause is upstream of safe_numbers
static_assert(len2(std::uint8_t {128}) == 8);
#endif

// Runtime: compares the characters written with a literal
template <class T>
auto check_runtime(const char* what, const T value, const char* want) -> int
{
    char buf[16] {};
    const auto r {boost::charconv::to_chars(buf, buf + 15, value, 2)};
    const auto want_len {std::strlen(want)};

    if (r.ec != std::errc {} || static_cast<std::size_t>(r.ptr - buf) != want_len || std::memcmp(buf, want, want_len) != 0)
    {
        std::printf("VIOLATION: runtime to_chars(%s, base 2) wrote \"%s\", expected \"%s\"\n", what, buf, want);
        return 1;
    }

    std::printf("ok: runtime to_chars(%s, base 2) wrote \"%s\"\n", what, buf);
    return 0;
}

int main()
{
    // volatile keeps the inputs out of the optimizer's sight
    volatile std::uint8_t u_top {128};
    volatile std::uint8_t u_all {255};
    volatile std::uint8_t u_ctl {127};
    volatile std::int8_t i_min {-128};

    auto bad {0};
    bad |= check_runtime("u8{127}", u8 {std::uint8_t {u_ctl}}, "1111111");
    bad |= check_runtime("u8{128}", u8 {std::uint8_t {u_top}}, "10000000");
    bad |= check_runtime("u8{255}", u8 {std::uint8_t {u_all}}, "11111111");
    bad |= check_runtime("i8{-128}", i8 {std::int8_t {i_min}}, "-10000000");
    bad |= check_runtime("uint8_t{128}", std::uint8_t {u_top}, "10000000");

    return bad;
}
