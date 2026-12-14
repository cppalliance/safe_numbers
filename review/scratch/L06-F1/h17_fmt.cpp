// H17: {fmt} formatting of bounded types against fmt on the underlying value
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <fmt/format.h>
#include <cstdio>
#include <string>

using namespace boost::safe_numbers;
using boost::int128::uint128;
using boost::int128::int128;
static int failures {};

template <class T, class U>
static void chk(const U v, const char* spec)
{
    const T x {v};
    const std::string got {fmt::format(fmt::runtime(spec), x)};
    const std::string want {fmt::format(fmt::runtime(spec), v)};
    if (got != want) { ++failures; std::printf("VIOLATION: spec %s got [%s] want [%s]\n", spec, got.c_str(), want.c_str()); }
}

int main()
{
    for (const char* spec : {"{}", "{:x}", "{:#x}", "{:b}", "{:08}", "{:>12}", "{:*^12}", "{:d}"})
    {
        for (const unsigned v : {0U, 1U, 65U, 100U, 255U}) { chk<bounded_uint<0U, 255U>, std::uint8_t>(static_cast<std::uint8_t>(v), spec); }
        for (const unsigned v : {256U, 40000U, 65535U}) { chk<bounded_uint<256U, 65535U>, std::uint16_t>(static_cast<std::uint16_t>(v), spec); }
        for (const std::uint64_t v : {5ULL, 4294967296ULL, UINT64_MAX}) { chk<bounded_uint<5ULL, UINT64_MAX>, std::uint64_t>(v, spec); }
        for (const int v : {-128, -1, 0, 65, 127}) { chk<bounded_int<-128, 127>, std::int8_t>(static_cast<std::int8_t>(v), spec); }
        for (const std::int64_t v : {INT64_MIN, std::int64_t {-1}, INT64_MAX}) { chk<bounded_int<INT64_MIN, INT64_MAX>, std::int64_t>(v, spec); }
    }
    for (const char* spec : {"{}", "{:x}", "{:>45}"})
    {
        chk<bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>, uint128>(uint128 {UINT64_MAX, UINT64_MAX}, spec);
        chk<bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>, uint128>(uint128 {1, 0}, spec);
        chk<bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>, int128>(int128 {INT64_MIN, 0}, spec);
        chk<bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>, int128>(int128 {-1}, spec);
    }
    for (const char* spec : {"{}", "{:.3f}", "{:e}", "{:10.4g}", "{:a}"})
    {
        for (const double v : {0.0, -0.0, 0.1, 1.0, -1.0, 0.30000000000000004}) { chk<bounded_float<-1.0, 1.0>, double>(v, spec); }
        for (const float v : {0.0f, 0.1f, 1.0f, -1.0f}) { chk<bounded_float<-1.0f, 1.0f>, float>(v, spec); }
    }
    // the values themselves, independent of fmt on the underlying type
    if (fmt::format("{}", bounded_uint<0U, 255U> {std::uint8_t {65}}) != "65") { ++failures; std::printf("VIOLATION: u8 basis does not print 65\n"); }
    if (fmt::format("{}", bounded_int<-128, 127> {std::int8_t {-128}}) != "-128") { ++failures; std::printf("VIOLATION: i8 basis does not print -128\n"); }
    if (fmt::format("{}", bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}> {uint128 {1, 0}}) != "18446744073709551616") { ++failures; std::printf("VIOLATION: u128 basis\n"); }
    std::printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
