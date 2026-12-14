// L02-F2-02 validator minimization.
// format.adoc:15-16 and :110-118 document the locale modifier L for every safe integer type.
// Expected texts are literals. No harness header is used.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <format>
#include <locale>
#include <string>

using namespace boost::safe_numbers;

// Groups digits in threes with ',' so that L has a visible effect in any environment
struct group3 : std::numpunct<char>
{
    char do_thousands_sep() const override { return ','; }
    std::string do_grouping() const override { return "\3"; }
};

// Formats one value with a runtime spec; a std::format_error becomes a marked string
template <class T>
std::string fmt_rt(const std::locale& loc, const char* spec, const T& value)
{
    try
    {
        return std::vformat(loc, spec, std::make_format_args(value));
    }
    catch (const std::format_error& e)
    {
        return std::string {"<std::format_error: "} + e.what() + ">";
    }
}

static int failures {0};
static int control_failures {0};

void check(const bool is_control, const char* what, const std::string& got, const char* want)
{
    if (got == want)
    {
        std::printf("ok        %-28s -> \"%s\"\n", what, got.c_str());
        return;
    }
    if (is_control)
    {
        ++control_failures;
        std::printf("CONTROL-BROKEN %-23s -> \"%s\" (want \"%s\")\n", what, got.c_str(), want);
        return;
    }
    ++failures;
    std::printf("VIOLATION: %-27s -> %s (want \"%s\")\n", what, got.c_str(), want);
}

int main()
{
    const std::locale c_loc {std::locale::classic()};
    const std::locale g_loc {std::locale::classic(), new group3};

    const u32 a32 {1234567U};
    const u64 a64 {1234567ULL};
    const i64 s64 {-1234567LL};
    const u128 a128 {boost::int128::uint128 {1234567ULL}};
    const i128 s128 {boost::int128::int128 {-1234567LL}};
    const u128 big {boost::int128::uint128 {1ULL, 0ULL}}; // 2^64

    // Controls: L works for the narrower types, and u128 / i128 format without L
    check(true, "u32  {:L}  classic", fmt_rt(c_loc, "{:L}", a32), "1234567");
    check(true, "u32  {:L}  grouping", fmt_rt(g_loc, "{:L}", a32), "1,234,567");
    check(true, "u64  {:L}  grouping", fmt_rt(g_loc, "{:L}", a64), "1,234,567");
    check(true, "i64  {:L}  grouping", fmt_rt(g_loc, "{:L}", s64), "-1,234,567");
    check(true, "u64  {:12L} classic", fmt_rt(c_loc, "{:12L}", a64), "     1234567");
    check(true, "u128 {}", fmt_rt(c_loc, "{}", a128), "1234567");
    check(true, "i128 {}", fmt_rt(c_loc, "{}", s128), "-1234567");
    check(true, "u128 {} 2^64", fmt_rt(c_loc, "{}", big), "18446744073709551616");
    check(true, "u128 {:>12}", fmt_rt(c_loc, "{:>12}", a128), "     1234567");

    // Subject: the documented L modifier on the 128-bit types
    check(false, "u128 {:L}  classic", fmt_rt(c_loc, "{:L}", a128), "1234567");
    check(false, "i128 {:L}  classic", fmt_rt(c_loc, "{:L}", s128), "-1234567");
    check(false, "u128 {:L}  grouping", fmt_rt(g_loc, "{:L}", a128), "1,234,567");
    check(false, "i128 {:L}  grouping", fmt_rt(g_loc, "{:L}", s128), "-1,234,567");
    check(false, "u128 {:L}  2^64 classic", fmt_rt(c_loc, "{:L}", big), "18446744073709551616");
    check(false, "u128 {:L}  2^64 grouping", fmt_rt(g_loc, "{:L}", big), "18,446,744,073,709,551,616");
    check(false, "u128 {:12L} classic", fmt_rt(c_loc, "{:12L}", a128), "     1234567");
    check(false, "u128 {:Ld} classic", fmt_rt(c_loc, "{:Ld}", a128), "1234567");

    // Root cause probe (informational): the bare Boost.Int128 type behaves the same
    const boost::int128::uint128 raw {1234567ULL};
    std::printf("info      bare uint128 {:L}          -> %s\n", fmt_rt(c_loc, "{:L}", raw).c_str());

    if (control_failures != 0)
    {
        std::printf("test is broken: %d control(s) failed\n", control_failures);
        return 2;
    }
    return failures == 0 ? 0 : 1;
}
