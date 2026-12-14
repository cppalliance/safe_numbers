// Probe: to_chars with a buffer of exactly the output length must succeed with the same characters;
// one byte short must give value_too_large with ptr == last and write nothing past the end.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

std::map<std::string, std::pair<long, std::string>> hits;
long total {0};

void note(const std::string& key, const std::string& ex)
{
    auto& h {hits[key]};
    if (h.first == 0) { h.second = ex; }
    ++h.first;
}

template <typename T, typename... A>
void fit(const char* tname, const T v, const std::string& desc, const A... a)
{
    ++total;
    char big[2048];
    std::memset(big, '#', sizeof(big));
    const auto r {boost::charconv::to_chars(big, big + sizeof(big), v, a...)};
    if (r.ec != std::errc {})
    {
        note(std::string {tname} + " " + desc + ": fails in a 2048 byte buffer", "");
        return;
    }
    const auto n {static_cast<std::size_t>(r.ptr - big)};
    const std::string full {big, n};

    // exact fit, canaries around
    std::vector<char> buf(n + 16, '#');
    const auto r2 {boost::charconv::to_chars(buf.data() + 8, buf.data() + 8 + n, v, a...)};
    bool canary_ok {true};
    for (std::size_t i = 0; i < 8; ++i) { canary_ok = canary_ok && buf[i] == '#' && buf[8 + n + i] == '#'; }
    if (r2.ec != std::errc {})
    {
        note(std::string {tname} + " " + desc + ": exact-fit buffer reports an error", "\"" + full + "\" (" + std::to_string(n) + " chars)");
    }
    else if (std::string {buf.data() + 8, n} != full || r2.ptr != buf.data() + 8 + n)
    {
        note(std::string {tname} + " " + desc + ": exact-fit buffer gives other text", "\"" + full + "\" vs \"" + std::string {buf.data() + 8, n} + "\"");
    }
    if (!canary_ok)
    {
        note(std::string {tname} + " " + desc + ": exact-fit run wrote outside the buffer", "\"" + full + "\"");
    }

    // one short
    if (n >= 1)
    {
        std::vector<char> b2(n + 16, '#');
        const auto r3 {boost::charconv::to_chars(b2.data() + 8, b2.data() + 8 + n - 1, v, a...)};
        bool c2 {true};
        for (std::size_t i = 0; i < 8; ++i) { c2 = c2 && b2[i] == '#' && b2[8 + n - 1 + i] == '#'; }
        if (r3.ec != std::errc::value_too_large)
        {
            note(std::string {tname} + " " + desc + ": one-short buffer does not report value_too_large", "\"" + full + "\" ec=" + std::to_string(static_cast<int>(r3.ec)));
        }
        else if (r3.ptr != b2.data() + 8 + n - 1)
        {
            note(std::string {tname} + " " + desc + ": one-short buffer, ptr != last", "\"" + full + "\"");
        }
        if (!c2)
        {
            note(std::string {tname} + " " + desc + ": one-short run wrote outside the buffer", "\"" + full + "\"");
        }
    }
}

int main()
{
    std::mt19937_64 rng {777};

    // 128-bit integers, all bases
    std::vector<boost::int128::uint128> uv {boost::int128::uint128 {0U, 0U}, boost::int128::uint128 {0U, 1U}, boost::int128::uint128 {0U, UINT64_MAX},
                                            boost::int128::uint128 {1U, 0U}, boost::int128::uint128 {UINT64_MAX, UINT64_MAX},
                                            boost::int128::uint128 {0x8000000000000000ULL, 0U}, boost::int128::uint128 {0x7fffffffffffffffULL, UINT64_MAX}};
    for (int i = 0; i < 300; ++i)
    {
        const int sh {static_cast<int>(rng() % 128)};
        boost::int128::uint128 x {rng(), rng()};
        x >>= sh;
        uv.push_back(x);
    }
    for (int base = 2; base <= 36; ++base)
    {
        for (const auto x : uv)
        {
            fit("u128", u128 {x}, "base " + std::to_string(base), base);
            fit("i128", i128 {static_cast<boost::int128::int128>(x)}, "base " + std::to_string(base), base);
            fit("u64", u64 {static_cast<std::uint64_t>(x.low)}, "base " + std::to_string(base), base);
            fit("i64", i64 {static_cast<std::int64_t>(x.low)}, "base " + std::to_string(base), base);
            fit("i8", i8 {static_cast<std::int8_t>(x.low)}, "base " + std::to_string(base), base);
        }
    }

    // floats
    std::vector<double> dv {0.0, -0.0, 1.0, -1.0, 1.5, 0.1, 0.5, 1e-5, 1e-4, 1e-7, 123456.0, 1e15, 1e16, 1e17, 1e21, 1e22, 1e23, 1e100, 1e300, 1e-300,
                            std::numeric_limits<double>::max(), std::numeric_limits<double>::min(), std::numeric_limits<double>::denorm_min(),
                            std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(),
                            3.141592653589793, 2.718281828459045, 9.999999999999999e22, 0.3, 1.0 / 3.0, 123456789.123456789, 9007199254740993.0, 5e-324, 1.7976931348623157e308,
                            999999.5, 9.5, 0.05, 99.99, 1e-10, 12345678901234567890.0};
    for (int i = 0; i < 3000; ++i)
    {
        std::uint64_t b {rng()};
        double d;
        std::memcpy(&d, &b, sizeof(d));
        dv.push_back(d);
        dv.push_back(static_cast<double>(static_cast<std::int64_t>(rng() % 2000000) - 1000000) / 1000.0);
    }
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const char* fnames[] {"general", "scientific", "fixed", "hex"};
    for (const double d : dv)
    {
        const auto fv {static_cast<float>(d)};
        for (int f = 0; f < 4; ++f)
        {
            fit("f64", f64 {d}, fnames[f], fmts[f]);
            fit("f32", f32 {fv}, fnames[f], fmts[f]);
            for (int prec : {0, 1, 2, 5, 6, 10, 15, 17, 20, 30, 50, 100})
            {
                fit("f64", f64 {d}, std::string {fnames[f]} + " with precision", fmts[f], prec);
                fit("f32", f32 {fv}, std::string {fnames[f]} + " with precision", fmts[f], prec);
            }
        }
    }

    std::printf("cases: %ld\n", total);
    for (const auto& [k, h] : hits)
    {
        std::printf("%6ld  %s   e.g. %s\n", h.first, k.c_str(), h.second.c_str());
    }
    return 0;
}
