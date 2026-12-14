// Probe: float from_chars of f32/f64 against std::from_chars (libstdc++) on boundary and random text.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <map>
#include <random>
#include <string>
#include <vector>

using namespace boost::safe_numbers;

static const char* ec_name(std::errc e)
{
    if (e == std::errc {}) { return "ok"; }
    if (e == std::errc::invalid_argument) { return "invalid_argument"; }
    if (e == std::errc::result_out_of_range) { return "result_out_of_range"; }
    return "other";
}

std::map<std::string, std::pair<long, std::string>> hits;
long total {0};

template <typename S, typename B>
void cmp(const char* tname, const std::string& text, boost::charconv::chars_format bf, std::chars_format sf, const char* fname)
{
    ++total;
    S v {B {7.5}};
    B ref {7.5};
    const char* f {text.data()};
    const char* l {text.data() + text.size()};
    const auto r {boost::charconv::from_chars(f, l, v, bf)};
    const auto s {std::from_chars(f, l, ref, sf)};
    const B got {static_cast<B>(v)};
    std::string key;
    if (r.ec != s.ec)
    {
        key = std::string {tname} + " " + fname + ": ec lib=" + ec_name(r.ec) + " std=" + ec_name(s.ec);
    }
    else if (r.ec == std::errc {} && std::memcmp(&got, &ref, sizeof(B)) != 0 && !(got != got && ref != ref))
    {
        key = std::string {tname} + " " + fname + ": both ok, other value";
    }
    else if (r.ptr != s.ptr)
    {
        key = std::string {tname} + " " + fname + ": other ptr, ec=" + ec_name(r.ec);
    }
    if (!key.empty())
    {
        auto& h {hits[key]};
        if (h.first == 0)
        {
            char buf[400];
            std::snprintf(buf, sizeof(buf), "\"%.120s\" lib: %a ptr+%td; std: %a ptr+%td", text.c_str(), static_cast<double>(got), r.ptr - f,
                          static_cast<double>(ref), s.ptr - f);
            h.second = buf;
        }
        ++h.first;
    }
}

void all_fmt(const std::string& t)
{
    using bf = boost::charconv::chars_format;
    cmp<f64, double>("f64", t, bf::general, std::chars_format::general, "general");
    cmp<f32, float>("f32", t, bf::general, std::chars_format::general, "general");
    cmp<f64, double>("f64", t, bf::scientific, std::chars_format::scientific, "scientific");
    cmp<f32, float>("f32", t, bf::scientific, std::chars_format::scientific, "scientific");
    cmp<f64, double>("f64", t, bf::fixed, std::chars_format::fixed, "fixed");
    cmp<f32, float>("f32", t, bf::fixed, std::chars_format::fixed, "fixed");
    cmp<f64, double>("f64", t, bf::hex, std::chars_format::hex, "hex");
    cmp<f32, float>("f32", t, bf::hex, std::chars_format::hex, "hex");
}

int main()
{
    std::vector<std::string> texts {
        "0", "-0", "0.0", "-0.0", "1", "-1", "1.5", ".5", "5.", "-.5", "1e5", "1E5", "1e+5", "1e-5", "1.e5", "1e", "1e+", "1e-", "1.5e", "e5", ".e5", ".",
        "+1", "+1.5", " 1", "0x10", "0x1p3", "1p3", "1.8p3", "inf", "INF", "Inf", "infinity", "INFINITY", "-inf", "infinit", "nan", "NaN", "NAN", "-nan",
        "nan(123)", "nan(abc)", "nan()", "nan(", "nan(ind)", "nan(snan)", "1,5", "1_000", "1'000", "00001.5", "1.5000000000000000000000000000000000000001",
        "1.7976931348623157e308", "1.7976931348623158e308", "1.7976931348623159e308", "1.797693134862315807e308", "1.797693134862315808e308", "1.8e308", "1e308", "1e309",
        "179769313486231570000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
        "4.9406564584124654e-324", "4.9e-324", "5e-324", "2.5e-324", "2.4703282292062328e-324", "2.4703282292062327e-324", "2.4e-324", "1e-323", "1e-310", "1e-320",
        "2.2250738585072014e-308", "2.2250738585072011e-308", "2.2250738585072012e-308", "2.225073858507201e-308", "1e-400", "1e-5000", "1e5000", "1e99999999999999999999",
        "1e-99999999999999999999", "0e99999999999999999999", "0e-99999999999999999999", "0.0e5000",
        "3.4028235e38", "3.4028234e38", "3.4028236e38", "3.40282356e38", "3.40282357e38", "3.4028235677973366e38", "3.4028235677973367e38", "3.5e38", "1e38", "1e39",
        "1.4e-45", "1e-45", "7.1e-46", "7.006492321624085e-46", "7.006492321624086e-46", "7e-46", "1e-40", "1e-44", "1.17549435e-38", "1.17549421e-38", "1e-46",
        "16777217", "16777216", "9007199254740993", "9007199254740992", "0.1", "0.3", "123456789012345678901234567890", "1.00000005960464477539062", "1.00000005960464477539063",
        "1p-1074", "1p-1075", "1.8p-1075", "1p-1076", "1.fffffffffffffp1023", "1.fffffffffffff8p1023", "1p1024", "1p-149", "1p-150", "1.8p-150", "1.fffffep127", "1.ffffffp127", "1p128",
        "abc", "", "-", "+", "--1", "-+1", "1e5e5", "1.5.5", "0e0", "0x", "p3", "1p", "1p+", "a", "f", "1.8", "ff.8p1",
    };
    // compensating exponent texts
    texts.push_back("0." + std::string(400, '0') + "1e401");
    texts.push_back("1" + std::string(400, '0') + "e-400");
    texts.push_back("0." + std::string(400, '0') + "1e400");
    texts.push_back("1" + std::string(400, '0') + "e-399");
    texts.push_back(std::string(400, '0') + "1.5");
    texts.push_back("1." + std::string(1000, '0') + "1");
    texts.push_back("0." + std::string(330, '0') + "1");
    texts.push_back("1" + std::string(310, '0'));
    texts.push_back("0." + std::string(50, '0') + "1");
    texts.push_back("1" + std::string(40, '0'));
    for (const auto& t : texts)
    {
        all_fmt(t);
        all_fmt("-" + t);
    }

    // random decimal text around the frontiers
    std::mt19937_64 rng {12345};
    auto digits = [&](int n) { std::string d; for (int i = 0; i < n; ++i) { d += static_cast<char>('0' + rng() % 10); } return d; };
    for (int i = 0; i < 400000; ++i)
    {
        std::string t;
        if (rng() % 2) { t += '-'; }
        t += static_cast<char>('1' + rng() % 9);
        t += '.';
        t += digits(static_cast<int>(rng() % 20));
        static const int exps[] {308, 307, -307, -308, -309, -315, -320, -323, -324, -325, 38, 39, 37, -37, -38, -39, -44, -45, -46, -47, 0, 1, -1, 15, 16, 22, 23};
        t += (rng() % 2) ? "e" : "E";
        t += std::to_string(exps[rng() % (sizeof(exps) / sizeof(exps[0]))]);
        using bf = boost::charconv::chars_format;
        cmp<f64, double>("f64", t, bf::general, std::chars_format::general, "general(random)");
        cmp<f32, float>("f32", t, bf::general, std::chars_format::general, "general(random)");
    }
    // exact frontier neighbours
    for (int i = 0; i < 100000; ++i)
    {
        static const char* stems[] {"1.797693134862315", "4.94065645841246", "2.47032822920623", "2.225073858507201", "3.402823", "1.40129846", "7.0064923", "1.1754943"};
        static const char* exps[] {"e308", "e-324", "e-324", "e-308", "e38", "e-45", "e-46", "e-38"};
        const auto k {rng() % 8};
        std::string t {stems[k]};
        t += digits(static_cast<int>(rng() % 8));
        t += exps[k];
        using bf = boost::charconv::chars_format;
        cmp<f64, double>("f64", t, bf::general, std::chars_format::general, "general(frontier)");
        cmp<f32, float>("f32", t, bf::general, std::chars_format::general, "general(frontier)");
    }

    std::printf("comparisons: %ld\n", total);
    for (const auto& [k, h] : hits)
    {
        std::printf("%6ld  %s   e.g. %s\n", h.first, k.c_str(), h.second.c_str());
    }
    return 0;
}
