// Probe: from_chars at the overflow frontier with leading zeros, mixed case, trailing junk, all bases, all ten types
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "oracle/adapt.hpp"
#include <cstdio>
#include <string>
#include <random>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

std::string ref_to_chars(big v, const int base, const bool upper)
{
    if (v == 0)
    {
        return "0";
    }
    const auto neg {v < 0};
    if (neg)
    {
        v = -v;
    }
    std::string s {};
    while (v > 0)
    {
        const auto d {static_cast<int>(v % base)};
        s.insert(s.begin(), (upper ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ" : "0123456789abcdefghijklmnopqrstuvwxyz")[d]);
        v /= base;
    }
    return neg ? "-" + s : s;
}

int digit_of(const char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return 99;
}

struct ref_parse { std::errc ec; std::size_t consumed; big value; };

ref_parse ref_from_chars(const std::string& s, const so::int_type t, const int base)
{
    std::size_t i {0};
    auto neg {false};
    if (t.is_signed && i < s.size() && s[i] == '-') { neg = true; ++i; }
    const auto start {i};
    big v {0};
    while (i < s.size() && digit_of(s[i]) < base) { v = v * base + digit_of(s[i]); ++i; }
    if (i == start) return {std::errc::invalid_argument, 0, 0};
    if (neg) v = -v;
    const big lo {t.is_signed ? big {-(big {1} << (t.bits - 1))} : big {0}};
    const big hi {(big {1} << (t.is_signed ? t.bits - 1 : t.bits)) - 1};
    if (v < lo || v > hi) return {std::errc::result_out_of_range, i, 0};
    return {std::errc {}, i, v};
}

long long total {0}, bad {0};

template <class T>
void check(const char* tn, const std::string& text, const int base)
{
    constexpr auto t {so::int_type_of<T>()};
    const auto ref {ref_from_chars(text, t, base)};
    const big sentinel {t.is_signed ? big {-7} : big {7}};
    auto value {so::from_z<T>(sentinel)};
    const auto res {boost::charconv::from_chars(text.data(), text.data() + text.size(), value, base)};
    const auto consumed {static_cast<std::size_t>(res.ptr - text.data())};
    const auto want_ptr {ref.ec == std::errc::invalid_argument ? std::size_t {0} : ref.consumed};
    ++total;
    if (res.ec != ref.ec || consumed != want_ptr || (ref.ec == std::errc {} && so::to_z(value) != ref.value))
    {
        ++bad;
        if (bad < 40)
        {
            std::printf("DIFF %s base %d \"%s\": ec %d ptr %zu value %s; expected ec %d ptr %zu value %s\n", tn, base, text.c_str(),
                        static_cast<int>(res.ec), consumed, so::to_z(value).str().c_str(), static_cast<int>(ref.ec), want_ptr, ref.value.str().c_str());
        }
    }
}

template <class T>
void run(const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    const big lo {t.is_signed ? big {-(big {1} << (t.bits - 1))} : big {0}};
    const big hi {(big {1} << (t.is_signed ? t.bits - 1 : t.bits)) - 1};
    std::mt19937_64 rng {12345};
    for (int base {2}; base <= 36; ++base)
    {
        for (int delta {-40}; delta <= 40; ++delta)
        {
            for (const big& edge : {hi, lo, big {hi / base}, big {hi * base}, big {(hi + 1) * base - 1}})
            {
                const big v {edge + delta};
                for (int upper {0}; upper < 2; ++upper)
                {
                    auto s {ref_to_chars(v, base, upper != 0)};
                    for (int zeros : {0, 1, 2, 5, 19, 20, 38, 39, 40, 64, 127, 128, 129, 200})
                    {
                        std::string z {s};
                        const auto pos {z[0] == '-' ? 1U : 0U};
                        z.insert(pos, static_cast<std::size_t>(zeros), '0');
                        check<T>(tn, z, base);
                        if (zeros < 3)
                        {
                            check<T>(tn, z + "z", base);
                            check<T>(tn, z + " ", base);
                            check<T>(tn, z + "0", base);
                            check<T>(tn, z + std::string(1, "0123456789abcdefghijklmnopqrstuvwxyz"[base - 1]), base);
                            check<T>(tn, "+" + z, base);
                            check<T>(tn, " " + z, base);
                            check<T>(tn, "-" + z, base);
                            check<T>(tn, "0x" + z, base);
                        }
                    }
                }
            }
        }
        // random digit strings of every length up to digits + 3
        for (int n {0}; n < 3000; ++n)
        {
            const auto len {1 + rng() % 135};
            std::string s {};
            if (t.is_signed && (rng() & 1)) s += '-';
            for (std::size_t i {0}; i < len; ++i)
            {
                s += "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"[rng() % (i == 0 ? 62 : static_cast<unsigned>(base))];
            }
            // bias: truncate to near the type's digit count
            check<T>(tn, s, base);
        }
    }
}

int main()
{
    run<u8>("u8"); run<u16>("u16"); run<u32>("u32"); run<u64>("u64"); run<u128>("u128");
    run<i8>("i8"); run<i16>("i16"); run<i32>("i32"); run<i64>("i64"); run<i128>("i128");
    std::printf("total=%lld bad=%lld\n", total, bad);
    return bad != 0;
}
