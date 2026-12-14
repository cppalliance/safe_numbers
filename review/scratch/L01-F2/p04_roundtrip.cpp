// Probe: operator<< then operator>> with the same flags. A failure counts only when the
// builtin control of the same value round-trips.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstdint>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <limits>

using namespace boost::safe_numbers;

struct fl
{
    int base;       // 10, 16, 8
    bool showbase, upper, showpos;
    int adj;        // 0 none, 1 setw(50) right ' ', 2 setw(50) internal '0', 3 setw(50) left ' '
};

template <typename S>
void apply(S& s, const fl& f)
{
    if (f.base == 16) { s << std::hex; }
    else if (f.base == 8) { s << std::oct; }
    else { s << std::dec; }
    if (f.showbase) { s << std::showbase; }
    if (f.upper) { s << std::uppercase; }
    if (f.showpos) { s << std::showpos; }
}

template <typename S>
void apply_in(S& s, const fl& f)
{
    if (f.base == 16) { s >> std::hex; }
    else if (f.base == 8) { s >> std::oct; }
    else { s >> std::dec; }
}

std::string describe(const fl& f)
{
    std::string d {f.base == 16 ? "hex" : f.base == 8 ? "oct" : "dec"};
    if (f.showbase) { d += "|showbase"; }
    if (f.upper) { d += "|uppercase"; }
    if (f.showpos) { d += "|showpos"; }
    if (f.adj == 1) { d += "|setw right"; }
    if (f.adj == 2) { d += "|setw internal fill 0"; }
    if (f.adj == 3) { d += "|setw left"; }
    return d;
}

// returns: 0 round trip ok; 1 fail bit; 2 other value; 3 exception
template <typename T>
int rt(const T v, const fl& f, std::string& text)
{
    std::ostringstream os;
    apply(os, f);
    if (f.adj == 1) { os << std::setw(50); }
    if (f.adj == 2) { os << std::setw(50) << std::setfill('0') << std::internal; }
    if (f.adj == 3) { os << std::setw(50) << std::left; }
    os << v;
    text = os.str();
    std::istringstream is {text};
    apply_in(is, f);
    T r {v};
    try
    {
        is >> r;
    }
    catch (...)
    {
        return 3;
    }
    if (is.fail()) { return 1; }
    return r == v ? 0 : 2;
}

std::map<std::string, std::pair<long, std::string>> hits;
long total {0};

template <typename T, typename C>
void one(const char* tname, const T v, const C cv, const bool has_control)
{
    for (int base : {10, 16, 8})
    for (int sb = 0; sb < 2; ++sb)
    for (int up = 0; up < 2; ++up)
    for (int sp = 0; sp < 2; ++sp)
    for (int adj = 0; adj < 4; ++adj)
    {
        const fl f {base, sb != 0, up != 0, sp != 0, adj};
        std::string text, ctext;
        const int a {rt(v, f, text)};
        ++total;
        if (a == 0) { continue; }
        int c {-1};
        if (has_control) { c = rt(cv, f, ctext); }
        if (has_control && c != 0) { continue; }   // builtin does not round trip either
        const std::string key {std::string {tname} + " " + describe(f) + (a == 1 ? " -> fail bit" : a == 2 ? " -> other value" : " -> exception")
                               + (has_control ? "" : " (no builtin control)")};
        auto& h {hits[key]};
        if (h.first == 0) { h.second = "\"" + text + "\"" + (has_control ? " control \"" + ctext + "\"" : ""); }
        ++h.first;
    }
}

int main()
{
    // 8 and 16 bit: every value; control is the 16/32-bit builtin... use same-width builtin semantics via wider type
    for (int x = 0; x <= 255; ++x)
    {
        one("u8", u8 {static_cast<std::uint8_t>(x)}, static_cast<std::uint16_t>(x), true);
        one("sat_u8", sat_u8 {static_cast<std::uint8_t>(x)}, static_cast<std::uint16_t>(x), true);
    }
    for (int x = -128; x <= 127; ++x)
    {
        one("i8", i8 {static_cast<std::int8_t>(x)}, static_cast<std::int16_t>(x), true);
    }
    for (int x = 0; x <= 65535; x += 7)
    {
        one("u16", u16 {static_cast<std::uint16_t>(x)}, static_cast<std::uint16_t>(x), true);
    }
    one("u16", u16 {std::uint16_t {65535}}, std::uint16_t {65535}, true);
    for (int x = -32768; x <= 32767; x += 7)
    {
        one("i16", i16 {static_cast<std::int16_t>(x)}, static_cast<std::int16_t>(x), true);
    }
    one("i16", i16 {std::int16_t {32767}}, std::int16_t {32767}, true);
    for (std::uint32_t x : {0U, 1U, 9U, 10U, 255U, 65535U, 65536U, 2147483647U, 2147483648U, 4294967295U})
    {
        one("u32", u32 {x}, x, true);
    }
    for (std::int32_t x : {0, 1, -1, 9, 10, -10, 255, 65536, 2147483647, -2147483647 - 1})
    {
        one("i32", i32 {x}, x, true);
    }
    for (std::uint64_t x : {0ULL, 1ULL, 10ULL, 4294967296ULL, 9223372036854775807ULL, 9223372036854775808ULL, 18446744073709551615ULL})
    {
        one("u64", u64 {x}, x, true);
        one("u128 (64-bit value)", u128 {boost::int128::uint128 {0U, x}}, x, true);
        one("bounded_uint on u64", bounded_uint<0ULL, 18446744073709551615ULL> {x}, x, true);
    }
    for (std::int64_t x : {std::int64_t {0}, std::int64_t {1}, std::int64_t {-1}, std::int64_t {10}, std::int64_t {-10}, std::int64_t {4294967296LL},
                           std::numeric_limits<std::int64_t>::max(), std::numeric_limits<std::int64_t>::min()})
    {
        one("i64", i64 {x}, x, true);
        one("i128 (64-bit value)", i128 {boost::int128::int128 {x}}, x, true);
    }
    // 128-bit values with no builtin control
    const boost::int128::uint128 big[] {
        boost::int128::uint128 {1U, 0U}, boost::int128::uint128 {0x7fffffffffffffffULL, 0xffffffffffffffffULL},
        boost::int128::uint128 {0x8000000000000000ULL, 0U}, boost::int128::uint128 {0xffffffffffffffffULL, 0xffffffffffffffffULL},
        boost::int128::uint128 {0x0123456789abcdefULL, 0xfedcba9876543210ULL}};
    for (const auto b : big)
    {
        one("u128", u128 {b}, 0, false);
    }
    const boost::int128::int128 sbig[] {
        boost::int128::int128 {1, 0U}, boost::int128::int128 {-1, 0U}, (std::numeric_limits<boost::int128::int128>::max)(),
        (std::numeric_limits<boost::int128::int128>::min)(), boost::int128::int128 {-0x0123456789abcdefLL, 0xfedcba9876543210ULL}};
    for (const auto b : sbig)
    {
        one("i128", i128 {b}, 0, false);
    }

    std::printf("total round trips: %ld\n", total);
    for (const auto& [k, h] : hits)
    {
        std::printf("%6ld  %s   e.g. %s\n", h.first, k.c_str(), h.second.c_str());
    }
    return 0;
}
