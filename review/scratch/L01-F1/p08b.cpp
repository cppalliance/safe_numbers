// Probe: to_chars / from_chars round trip for policy forms and bounded types, all bases, at the bounds;
// plus constant evaluation vs runtime for the integer overloads.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <string>
#include <limits>

using namespace boost::safe_numbers;

struct h
{
    template <class T>
    constexpr auto on_error(error_kind, T fallback, const char*) const noexcept -> T { return fallback; }
};

long long total {0}, bad {0};

template <class T, class B>
void rt(const char* tn, const B raw)
{
    for (int base {2}; base <= 36; ++base)
    {
        const T x {raw};
        char buf[160];
        std::memset(buf, '#', sizeof(buf));
        const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), x, base)};
        char sbuf[160];
        const auto sr {std::to_chars(sbuf, sbuf + sizeof(sbuf), raw, base)};
        ++total;
        const std::string a {buf, static_cast<std::size_t>(r.ptr - buf)};
        const std::string b {sbuf, static_cast<std::size_t>(sr.ptr - sbuf)};
        if (r.ec != std::errc {} || a != b)
        {
            ++bad;
            std::printf("DIFF to_chars %s base %d: safe=\"%s\" std=\"%s\"\n", tn, base, a.c_str(), b.c_str());
        }
        // exact-size buffer and one-short buffer
        std::memset(buf, '#', sizeof(buf));
        const auto r2 {boost::charconv::to_chars(buf, buf + b.size(), x, base)};
        if (r2.ec != std::errc {} || std::string {buf, b.size()} != b || buf[b.size()] != '#')
        {
            ++bad;
            std::printf("DIFF to_chars exact buffer %s base %d\n", tn, base);
        }
        std::memset(buf, '#', sizeof(buf));
        const auto r3 {boost::charconv::to_chars(buf, buf + b.size() - 1, x, base)};
        if (r3.ec != std::errc::value_too_large || r3.ptr != buf + b.size() - 1 || buf[b.size() - 1] != '#')
        {
            ++bad;
            std::printf("DIFF to_chars short buffer %s base %d: ec=%d ptr=%td last=%c\n", tn, base, static_cast<int>(r3.ec), r3.ptr - buf, buf[b.size() - 1]);
        }
        // parse back, also uppercase
        for (int upper {0}; upper < 2; ++upper)
        {
            std::string t {b};
            if (upper)
            {
                for (auto& c : t) { if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A'); }
            }
            T y {raw};
            // start from a different in-domain value when possible: use the same, then check equality
            const auto fr {boost::charconv::from_chars(t.data(), t.data() + t.size(), y, base)};
            if (fr.ec != std::errc {} || fr.ptr != t.data() + t.size() || static_cast<B>(y) != raw)
            {
                ++bad;
                std::printf("DIFF from_chars %s base %d text=\"%s\"\n", tn, base, t.c_str());
            }
        }
    }
}

template <class T, class B>
void all(const char* tn, std::initializer_list<B> vals)
{
    for (const auto v : vals)
    {
        rt<T, B>(tn, v);
    }
}

// constant evaluation
template <class T, class B>
constexpr bool ce_roundtrip(const B raw, const int base, const B init = B {})
{
    char buf[140] {};
    const T x {raw};
    const auto r {boost::charconv::to_chars(buf, buf + 139, x, base)};
    if (r.ec != std::errc {})
    {
        return false;
    }
    T y {init};
    const auto fr {boost::charconv::from_chars(buf, r.ptr, y, base)};
    return fr.ec == std::errc {} && fr.ptr == r.ptr && static_cast<B>(y) == raw;
}

// base2: static_assert(ce_roundtrip<u8, std::uint8_t>(255, 2));
static_assert(ce_roundtrip<u8, std::uint8_t>(255, 10));
// base2: static_assert(ce_roundtrip<i8, std::int8_t>(-128, 2));
static_assert(ce_roundtrip<i8, std::int8_t>(-128, 10));
static_assert(ce_roundtrip<u16, std::uint16_t>(65535, 16));
static_assert(ce_roundtrip<i32, std::int32_t>(INT32_MIN, 10));
static_assert(ce_roundtrip<i32, std::int32_t>(INT32_MIN, 36));
static_assert(ce_roundtrip<u64, std::uint64_t>(UINT64_MAX, 10));
// base2: static_assert(ce_roundtrip<u64, std::uint64_t>(UINT64_MAX, 2));
static_assert(ce_roundtrip<i64, std::int64_t>(INT64_MIN, 10));
static_assert(ce_roundtrip<i64, std::int64_t>(INT64_MIN, 3));
static_assert(ce_roundtrip<u128, boost::int128::uint128>(boost::int128::uint128 {UINT64_MAX, UINT64_MAX}, 10));
// base2: static_assert(ce_roundtrip<u128, boost::int128::uint128>(boost::int128::uint128 {UINT64_MAX, UINT64_MAX}, 2));
static_assert(ce_roundtrip<u128, boost::int128::uint128>(boost::int128::uint128 {UINT64_MAX, UINT64_MAX}, 36));
static_assert(ce_roundtrip<i128, boost::int128::int128>(boost::int128::int128 {INT64_MIN, 0}, 10));
// base2: static_assert(ce_roundtrip<i128, boost::int128::int128>(boost::int128::int128 {INT64_MIN, 0}, 2));
static_assert(ce_roundtrip<i128, boost::int128::int128>(boost::int128::int128 {INT64_MIN, 0}, 7));
static_assert(ce_roundtrip<i128, boost::int128::int128>(boost::int128::int128 {INT64_MAX, UINT64_MAX}, 16));
// static_assert(ce_roundtrip<bounded_uint<10U, 20U>, std::uint8_t>(20, 2, 10));
static_assert(ce_roundtrip<bounded_int<-5, 5>, std::int8_t>(-5, 10));
static_assert(ce_roundtrip<sat_i64, std::int64_t>(INT64_MIN, 10));

int main()
{
    all<sat_u8, std::uint8_t>("sat_u8", {0, 1, 127, 128, 255});
    all<strict_u8, std::uint8_t>("strict_u8", {0, 255});
    all<basic_u8<h>, std::uint8_t>("basic_u8<h>", {0, 255});
    all<sat_i8, std::int8_t>("sat_i8", {-128, -127, -1, 0, 1, 127});
    all<strict_i8, std::int8_t>("strict_i8", {-128, 127});
    all<basic_i8<h>, std::int8_t>("basic_i8<h>", {-128, 127});
    all<sat_u16, std::uint16_t>("sat_u16", {0, 65535});
    all<sat_i16, std::int16_t>("sat_i16", {-32768, 32767});
    all<sat_u32, std::uint32_t>("sat_u32", {0, 4294967295U});
    all<strict_i32, std::int32_t>("strict_i32", {INT32_MIN, -1, 0, INT32_MAX});
    all<sat_u64, std::uint64_t>("sat_u64", {0, UINT64_MAX});
    all<basic_i64<h>, std::int64_t>("basic_i64<h>", {INT64_MIN, -1, 0, INT64_MAX});
    all<u8, std::uint8_t>("u8", {0, 1, 9, 10, 35, 36, 255});
    all<i8, std::int8_t>("i8", {-128, -36, -1, 0, 127});
    all<i64, std::int64_t>("i64", {INT64_MIN, INT64_MIN + 1, -1, 0, INT64_MAX});
    all<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10,20>", {10, 15, 20});
    all<bounded_uint<0U, 255U>, std::uint8_t>("bounded_uint<0,255>", {0, 255});
    all<bounded_uint<256U, 65535U>, std::uint16_t>("bounded_uint<256,65535>", {256, 65535});
    all<bounded_uint<1U, 4294967295U>, std::uint32_t>("bounded_uint<1,2^32-1>", {1, 4294967295U});
    all<bounded_uint<1ULL, 18446744073709551615ULL>, std::uint64_t>("bounded_uint<1,2^64-1>", {1, UINT64_MAX});
    all<bounded_int<-128, 127>, std::int8_t>("bounded_int<-128,127>", {-128, 127});
    all<bounded_int<-5, 5>, std::int8_t>("bounded_int<-5,5>", {-5, 0, 5});
    all<bounded_int<-32768, 32767>, std::int16_t>("bounded_int<-32768,32767>", {-32768, 32767});
    all<bounded_int<INT64_MIN, INT64_MAX>, std::int64_t>("bounded_int<min64,max64>", {INT64_MIN, INT64_MAX});
    std::printf("total=%lld bad=%lld\n", total, bad);
    return bad != 0;
}
