// Validator check for L01-F1-04: runtime output of the claimed rows against hand-built strings.
// Inputs are compile-time constants on purpose, so the optimizer sees the whole call.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <cstdio>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;

template <class T>
auto check(const char* what, const T value, const std::string& want) -> int
{
    char buf[140] {};
    const auto r {boost::charconv::to_chars(buf, buf + 139, value, 2)};
    const std::string got {buf, r.ec == std::errc {} ? static_cast<std::size_t>(r.ptr - buf) : 0U};

    if (got != want)
    {
        std::printf("VIOLATION: runtime %s wrote \"%s\", expected \"%s\"\n", what, got.c_str(), want.c_str());
        return 1;
    }

    std::printf("ok: runtime %s (%zu characters)\n", what, got.size());
    return 0;
}

// Exact-fit buffer: the last digit lands on last - 1
template <class T>
auto check_exact_fit(const char* what, const T value, const std::string& want) -> int
{
    char buf[140] {};
    buf[want.size()] = '#';
    const auto r {boost::charconv::to_chars(buf, buf + want.size(), value, 2)};
    const std::string got {buf, r.ec == std::errc {} ? static_cast<std::size_t>(r.ptr - buf) : 0U};

    if (got != want || buf[want.size()] != '#')
    {
        std::printf("VIOLATION: exact-fit %s wrote \"%s\"\n", what, got.c_str());
        return 1;
    }

    std::printf("ok: exact-fit %s\n", what);
    return 0;
}

int main()
{
    using raw_u128 = boost::int128::uint128;
    using raw_i128 = boost::int128::int128;

    auto bad {0};
    bad |= check("u8{255}", u8 {std::uint8_t {255}}, std::string(8, '1'));
    bad |= check("u16{32768}", u16 {std::uint16_t {32768}}, "1" + std::string(15, '0'));
    bad |= check("i16{-32768}", i16 {std::int16_t {-32768}}, "-1" + std::string(15, '0'));
    bad |= check("u32{0x80000000}", u32 {std::uint32_t {0x80000000U}}, "1" + std::string(31, '0'));
    bad |= check("i32{INT32_MIN}", i32 {std::int32_t {INT32_MIN}}, "-1" + std::string(31, '0'));
    bad |= check("u64{UINT64_MAX}", u64 {std::uint64_t {UINT64_MAX}}, std::string(64, '1'));
    bad |= check("i64{INT64_MIN}", i64 {std::int64_t {INT64_MIN}}, "-1" + std::string(63, '0'));
    bad |= check("u128{2^128-1}", u128 {raw_u128 {UINT64_MAX, UINT64_MAX}}, std::string(128, '1'));
    bad |= check("i128{-2^127}", i128 {raw_i128 {INT64_MIN, 0}}, "-1" + std::string(127, '0'));
    bad |= check("sat_u8{200}", sat_u8 {std::uint8_t {200}}, "11001000");
    bad |= check_exact_fit("u8{255}", u8 {std::uint8_t {255}}, std::string(8, '1'));
    bad |= check_exact_fit("u128{2^128-1}", u128 {raw_u128 {UINT64_MAX, UINT64_MAX}}, std::string(128, '1'));

    return bad;
}
