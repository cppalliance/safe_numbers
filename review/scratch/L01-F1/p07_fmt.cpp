// Probe: std::format of safe integer types vs the builtin reference over a spec grid
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <fmt/format.h>
#include <string>
#include <cstdio>
#include <vector>
#include <map>

using namespace boost::safe_numbers;

template <class V>
std::string fmt_one(const std::string& spec, const V& v)
{
    try
    {
        return "\"" + fmt::vformat(spec, fmt::make_format_args(v)) + "\"";
    }
    catch (const fmt::format_error& e)
    {
        return std::string {"format_error"};
    }
    catch (const std::exception& e)
    {
        return std::string {"EXC:"} + e.what();
    }
}

long long total {0}, diffs {0};
std::map<std::string, int> cat {};

template <class Safe, class Ref, class Raw>
void one(const char* tn, const std::string& spec, Raw raw, const char* valname, const std::string& category)
{
    const Safe s {raw};
    const Ref r {static_cast<Ref>(raw)};
    const auto a {fmt_one(spec, s)};
    const auto b {fmt_one(spec, r)};
    ++total;
    if (a != b)
    {
        ++diffs;
        const auto kind {(a == "format_error" ? "safe-rejects " : b == "format_error" ? "safe-accepts " : "output-differs ") + category};
        if (cat[std::string {tn} + " " + kind]++ < 4)
        {
            std::printf("DIFF %s value=%s spec=%s : safe=%s ref=%s  [%s]\n", tn, valname, spec.c_str(), a.c_str(), b.c_str(), kind.c_str());
        }
    }
}

int main()
{
    std::vector<std::pair<std::string, std::string>> specs {};
    for (const char* fill : {"", "*", "0", " ", "#", "+"})
        for (const char* align : {"", "<", ">", "^"})
        {
            if (fill[0] != '\0' && align[0] == '\0') continue;
            for (const char* sign : {"", "+", "-", " "})
                for (const char* alt : {"", "#"})
                    for (const char* zero : {"", "0"})
                        for (const char* width : {"", "1", "5", "12", "45"})
                            for (const char* type : {"", "d", "x", "X", "o", "b", "B"})
                                specs.push_back({std::string {"{:"} + fill + align + sign + alt + zero + width + type + "}", "grid"});
        }
    for (const char* s : {"{}", "{:}", "{0}", "{0:}", "{:c}", "{:5c}", "{:L}", "{:Ld}", "{:10L}", "{:Lx}", "{:#Lx}", "{:s}", "{:.3}", "{:.3d}", "{:e}", "{:a}", "{:?}", "{:n}",
                          "{:\xc3\xa9>8}", "{:\xe2\x82\xac^9d}", "{:{<5}", "{:}<5}", "{:x<}", "{:<}", "{:^}", "{:>}", "{:00}", "{:05d}", "{:+#012X}", "{:0<8}", "{:-#o}", "{: #b}", "{:d }", "{:5 }", "{:<<5}", "{:>>5}", "{:^^5}", "{:1000}", "{:999999999999}"})
    {
        specs.push_back({s, "special"});
    }

    for (const auto& [spec, c] : specs)
    {
        for (unsigned long long x : {0ULL, 1ULL, 5ULL, 65ULL, 127ULL})
        {
            const auto n {std::to_string(x)};
            one<u8, std::uint8_t, std::uint8_t>("u8", spec, static_cast<std::uint8_t>(x), n.c_str(), c);
            one<i8, std::int8_t, std::int8_t>("i8", spec, static_cast<std::int8_t>(x), n.c_str(), c);
            one<u16, std::uint16_t, std::uint16_t>("u16", spec, static_cast<std::uint16_t>(x), n.c_str(), c);
            one<i32, std::int32_t, std::int32_t>("i32", spec, static_cast<std::int32_t>(x), n.c_str(), c);
            one<u64, std::uint64_t, std::uint64_t>("u64", spec, x, n.c_str(), c);
            one<u128, unsigned long long, boost::int128::uint128>("u128", spec, boost::int128::uint128 {x}, n.c_str(), c);
            one<i128, long long, boost::int128::int128>("i128", spec, boost::int128::int128 {static_cast<std::int64_t>(x)}, n.c_str(), c);
            one<bounded_uint<0U, 200U>, std::uint8_t, std::uint8_t>("bounded_uint<0,200>", spec, static_cast<std::uint8_t>(x), n.c_str(), c);
        }
        for (unsigned long long x : {255ULL, 200ULL})
        {
            const auto n {std::to_string(x)};
            one<u8, std::uint8_t, std::uint8_t>("u8", spec, static_cast<std::uint8_t>(x), n.c_str(), c);
            one<u128, unsigned long long, boost::int128::uint128>("u128", spec, boost::int128::uint128 {x}, n.c_str(), c);
        }
        for (long long x : {-1LL, -5LL, -128LL, -65LL})
        {
            const auto n {std::to_string(x)};
            one<i8, std::int8_t, std::int8_t>("i8", spec, static_cast<std::int8_t>(x), n.c_str(), c);
            one<i32, std::int32_t, std::int32_t>("i32", spec, static_cast<std::int32_t>(x), n.c_str(), c);
            one<i64, std::int64_t, std::int64_t>("i64", spec, x, n.c_str(), c);
            one<i128, long long, boost::int128::int128>("i128", spec, boost::int128::int128 {x}, n.c_str(), c);
            one<bounded_int<-128, 100>, std::int8_t, std::int8_t>("bounded_int<-128,100>", spec, static_cast<std::int8_t>(x), n.c_str(), c);
        }
        for (unsigned long long x : {0xffffffffffffffffULL, 0x8000000000000000ULL, 123456789012345ULL})
        {
            const auto n {std::to_string(x)};
            one<u64, std::uint64_t, std::uint64_t>("u64", spec, x, n.c_str(), c);
            one<u128, unsigned long long, boost::int128::uint128>("u128", spec, boost::int128::uint128 {x}, n.c_str(), c);
        }
        for (long long x : {INT64_MIN, INT64_MAX, -123456789012345LL})
        {
            const auto n {std::to_string(x)};
            one<i64, std::int64_t, std::int64_t>("i64", spec, x, n.c_str(), c);
            one<i128, long long, boost::int128::int128>("i128", spec, boost::int128::int128 {x}, n.c_str(), c);
        }
#ifdef __SIZEOF_INT128__
        {
            const boost::int128::uint128 umax {UINT64_MAX, UINT64_MAX};
            one<u128, unsigned __int128, boost::int128::uint128>("u128", spec, umax, "2^128-1", c);
            const boost::int128::uint128 big {0x123456789abcdefULL, 0xfedcba9876543210ULL};
            one<u128, unsigned __int128, boost::int128::uint128>("u128", spec, big, "big", c);
            const boost::int128::int128 imin {INT64_MIN, 0};
            one<i128, __int128, boost::int128::int128>("i128", spec, imin, "-2^127", c);
            const boost::int128::int128 imax {INT64_MAX, UINT64_MAX};
            one<i128, __int128, boost::int128::int128>("i128", spec, imax, "2^127-1", c);
            const boost::int128::int128 neg {-0x123456789abcdefLL, 0xfedcba9876543210ULL};
            one<i128, __int128, boost::int128::int128>("i128", spec, neg, "negbig", c);
        }
#endif
    }
    std::printf("total=%lld diffs=%lld\n", total, diffs);
    for (const auto& [k, n] : cat)
    {
        std::printf("  %-50s %d\n", k.c_str(), n);
    }
    return 0;
}
