// Probe: std::vformat on u128/i128 against the builtin of the same value, over the std-format-spec grammar.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <cstdint>
#include <format>
#include <map>
#include <string>
#include <vector>

using namespace boost::safe_numbers;

std::map<std::string, std::pair<long, std::string>> hits;
long total {0};

void note(const std::string& key, const std::string& ex)
{
    auto& h {hits[key]};
    if (h.first == 0) { h.second = ex; }
    ++h.first;
}

template <typename S, typename B>
void cmp(const char* tname, const std::string& fmt, const S s, const B b, const std::string& klass)
{
    ++total;
    std::string a, c;
    bool at {false}, ct {false};
    std::string aw, cw;
    try { a = std::vformat(fmt, std::make_format_args(s, static_cast<const int&>(8))); } catch (const std::format_error& e) { at = true; aw = e.what(); }
    try { c = std::vformat(fmt, std::make_format_args(b, static_cast<const int&>(8))); } catch (const std::format_error& e) { ct = true; cw = e.what(); }
    if (at && !ct)
    {
        note(std::string {tname} + ": REJECTED, builtin accepts [" + klass + "]", "\"" + fmt + "\" builtin gives \"" + c + "\"; error: " + aw);
    }
    else if (!at && ct)
    {
        note(std::string {tname} + ": accepted, builtin rejects [" + klass + "]", "\"" + fmt + "\" gives \"" + a + "\"; builtin error: " + cw);
    }
    else if (!at && a != c)
    {
        note(std::string {tname} + ": other output [" + klass + "]", "\"" + fmt + "\" gives \"" + a + "\", builtin \"" + c + "\"");
    }
}

int main()
{
    const std::vector<std::string> fills {"", "*", "0", " ", "+", "#", "L", "x"};
    const std::vector<std::string> aligns {"", "<", ">", "^"};
    const std::vector<std::string> signs {"", "+", "-", " "};
    const std::vector<std::string> alts {"", "#"};
    const std::vector<std::string> zeros {"", "0"};
    const std::vector<std::string> widths {"", "1", "5", "12", "{1}"};
    const std::vector<std::string> locs {"", "L"};
    const std::vector<std::string> types {"", "d", "x", "X", "o", "b", "B", "c"};

    const int ival {65};
    const unsigned long long uv {65ULL};
    const long long sv {65LL};
    const long long nv {-65LL};
    const u128 u {boost::int128::uint128 {0U, 65U}};
    const i128 sp {boost::int128::int128 {65}};
    const i128 sn {boost::int128::int128 {-65}};
    const u64 u64v {65ULL};
    static_cast<void>(ival);

    for (const auto& f : fills)
    for (const auto& al : aligns)
    {
        if (!f.empty() && al.empty()) { continue; }
        for (const auto& sg : signs)
        for (const auto& alt : alts)
        for (const auto& z : zeros)
        for (const auto& w : widths)
        for (const auto& l : locs)
        for (const auto& t : types)
        {
            const std::string spec {f + al + sg + alt + z + w + l + t};
            const std::string fmt {"{0:" + spec + "}"};
            std::string klass;
            if (!l.empty()) { klass += "L "; }
            if (w == "{1}") { klass += "dynamic-width "; }
            if (t == "c") { klass += "type-c "; }
            if (klass.empty()) { klass = "plain"; }
            cmp("u128", fmt, u, uv, klass);
            cmp("i128(+)", fmt, sp, sv, klass);
            cmp("i128(-)", fmt, sn, nv, klass);
            cmp("u64", fmt, u64v, uv, klass);
        }
    }
    // a few specs outside the grid
    for (const char* extra : {"{}", "{:}", "{0}", "{0:}", "{:d}", "{:5}", "{:{}}", "{:<{}}", "{:L}", "{:c}", "{:#010x}", "{:.3}", "{:e}", "{:s}", "{:?}", "{:5L}", "{:Ld}", "{:\xc3\xa9>5}"})
    {
        cmp("u128", extra, u, uv, "extra");
        cmp("i128(+)", extra, sp, sv, "extra");
        cmp("u64", extra, u64v, uv, "extra");
    }
    std::printf("comparisons: %ld\n", total);
    for (const auto& [k, h] : hits)
    {
        std::printf("%6ld  %s   e.g. %s\n", h.first, k.c_str(), h.second.c_str());
    }
    return 0;
}
