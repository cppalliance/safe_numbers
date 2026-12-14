// Probe: {fmt} acceptance of specs for u128/i128 against the builtin, runtime format strings.
#define FMT_HEADER_ONLY
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <fmt/format.h>
#include <cstdio>
#include <string>
#include <typeinfo>
#include <stdexcept>

using namespace boost::safe_numbers;

template <typename S, typename B>
void cmp(const char* tname, const char* spec, const S s, const B b)
{
    std::string a, c, aw, cw;
    bool at {false}, ct {false};
    try { a = fmt::format(fmt::runtime(spec), s, 8); } catch (const fmt::format_error& e) { at = true; aw = std::string {"fmt::format_error: "} + e.what(); }
    catch (const std::exception& e) { at = true; aw = std::string {typeid(e).name()} + ": " + e.what(); }
    try { c = fmt::format(fmt::runtime(spec), b, 8); } catch (const fmt::format_error& e) { ct = true; cw = std::string {"fmt::format_error: "} + e.what(); }
    catch (const std::exception& e) { ct = true; cw = std::string {typeid(e).name()} + ": " + e.what(); }
    if (at != ct || (!at && a != c))
    {
        std::printf("%-8s %-12s: lib %s%s%s | builtin %s%s%s\n", tname, spec, at ? "THROWS (" : "\"", at ? aw.c_str() : a.c_str(), at ? ")" : "\"",
                    ct ? "THROWS (" : "\"", ct ? cw.c_str() : c.c_str(), ct ? ")" : "\"");
    }
    else
    {
        std::printf("%-8s %-12s: same (%s)\n", tname, spec, at ? "both throw" : a.c_str());
    }
}

int main()
{
    const u128 u {boost::int128::uint128 {0U, 65U}};
    const i128 s {boost::int128::int128 {65}};
    const u64 u6 {65ULL};
    for (const char* spec : {"{}", "{:d}", "{:x}", "{:#x}", "{:>10}", "{:*^10}", "{:010}", "{:L}", "{:c}", "{:{}}", "{0:{1}}", "{:+}", "{:b}", "{:#B}", "{:o}", "{:<{}x}"})
    {
        cmp("u128", spec, u, 65ULL);
        cmp("i128", spec, s, 65LL);
        cmp("u64", spec, u6, 65ULL);
    }
    return 0;
}
