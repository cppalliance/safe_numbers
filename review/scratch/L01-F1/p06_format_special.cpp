// Probe: special format specs, one line per spec, u128/i128 vs builtin
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <format>
#include <string>
#include <cstdio>
#include <locale>

using namespace boost::safe_numbers;

template <class... V>
std::string fmt_one(const std::string& spec, const V&... v)
{
    try
    {
        return "\"" + std::vformat(spec, std::make_format_args(v...)) + "\"";
    }
    catch (const std::format_error& e)
    {
        return std::string {"format_error("} + e.what() + ")";
    }
}

int main()
{
    const u128 a {boost::int128::uint128 {65}};
    const i128 b {boost::int128::int128 {-65}};
    const unsigned long long ra {65};
    const long long rb {-65};
    const u64 c {65};
    const int w {7};
    for (const char* s : {"{}", "{:}", "{0}", "{0:}", "{:c}", "{:5c}", "{:L}", "{:Ld}", "{:10L}", "{:Lx}", "{:#Lx}", "{:s}", "{:.3}", "{:.3d}", "{:e}", "{:a}", "{:?}", "{:n}",
                          "{:\xc3\xa9>8}", "{:\xe2\x82\xac^9d}", "{:{<5}", "{:}<5}", "{:x<}", "{:<}", "{:^}", "{:>}", "{:00}", "{:05d}", "{:+#012X}", "{:0<8}", "{:-#o}", "{: #b}", "{:d }", "{:5 }", "{:<<5}", "{:>>5}", "{:^^5}", "{:300}", "{:99999999999}", "{:{}}", "{:{}d}", "{0:{1}}", "{:*^{}x}", "{:#}", "{:+}", "{:0}", "{:#0}", "{:#010}", "{:#010d}"})
    {
        const std::string sp {s};
        const auto has_dyn {sp.find("{}", 2) != std::string::npos || sp.find("{1}") != std::string::npos};
        std::string x1, x2, x3, x4, x5;
        if (has_dyn)
        {
            x1 = fmt_one(sp, a, w); x2 = fmt_one(sp, ra, w); x3 = fmt_one(sp, b, w); x4 = fmt_one(sp, rb, w); x5 = fmt_one(sp, c, w);
        }
        else
        {
            x1 = fmt_one(sp, a); x2 = fmt_one(sp, ra); x3 = fmt_one(sp, b); x4 = fmt_one(sp, rb); x5 = fmt_one(sp, c);
        }
        if (x1.size() > 90) x1 = x1.substr(0, 40) + "...(" + std::to_string(x1.size()) + ")";
        if (x2.size() > 90) x2 = x2.substr(0, 40) + "...(" + std::to_string(x2.size()) + ")";
        if (x3.size() > 90) x3 = x3.substr(0, 40) + "...(" + std::to_string(x3.size()) + ")";
        if (x4.size() > 90) x4 = x4.substr(0, 40) + "...(" + std::to_string(x4.size()) + ")";
        std::printf("%-16s u128=%s | ull=%s%s\n%-16s i128=%s | ll=%s%s   [u64 %s]\n", s, x1.c_str(), x2.c_str(), x1 == x2 ? "" : "   <-- DIFF", "", x3.c_str(), x4.c_str(), x3 == x4 ? "" : "   <-- DIFF", x5 == x2 ? "same" : "DIFF");
    }
    return 0;
}
