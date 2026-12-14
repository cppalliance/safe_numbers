// L01-F3-04: std::format of u128 / i128 rejects format specs that the docs list and that the
// standard formatter accepts for every other integer type: the locale modifier L (format.adoc,
// "Locale Modifier" and "Format Specifier Order"), a width taken from an argument, and type c.
// Reference: the same spec on unsigned long long / long long and on u64 / i64 with the same value.
//
// Build with -DL01_F3_04_LITERAL to see that a literal format string with L does not compile.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <exception>
#include <format>
#include <string>

using namespace boost::safe_numbers;

namespace
{

int violations {0};

// Formats v (and a width argument, used only by specs with a nested field) with a runtime spec.
template <typename T>
std::string outcome(const char* spec, const T v)
{
    const int width {6};
    try
    {
        return "\"" + std::vformat(spec, std::make_format_args(v, width)) + "\"";
    }
    catch (const std::format_error& e)
    {
        return std::string {"std::format_error("} + e.what() + ")";
    }
    catch (const std::exception& e)
    {
        return std::string {"another exception: "} + e.what();
    }
}

template <typename Safe64, typename Safe128, typename Builtin>
void row(const char* name64, const char* name128, const char* spec, const Builtin raw)
{
    const auto expected {outcome(spec, raw)};
    const auto got64 {outcome(spec, Safe64 {raw})};
    const auto got128 {outcome(spec, Safe128 {raw})};

    if (expected.front() != '"' || got64 != expected)
    {
        std::printf("setup problem: spec %s: builtin gives %s, %s gives %s\n", spec, expected.c_str(), name64, got64.c_str());
        std::exit(2);
    }

    if (got128 != expected)
    {
        std::printf("VIOLATION: std::vformat(\"%s\", %s{%lld}): builtin and %s give %s, %s gives %s\n", spec, name128, static_cast<long long>(raw),
                    name64, expected.c_str(), name128, got128.c_str());
        ++violations;
    }
    else
    {
        std::printf("ok: \"%s\" on %s gives %s\n", spec, name128, got128.c_str());
    }
}

} // namespace

#ifdef L01_F3_04_LITERAL
const auto literal_probe {std::format("{:L}", u128 {65U})};
#endif

int main()
{
    // Controls: documented specs that work for the 128-bit types
    row<u64, u128, unsigned long long>("u64", "u128", "{:#x}", 65ULL);
    row<i64, i128, long long>("i64", "i128", "{:>6}", -65LL);

    if (violations != 0)
    {
        std::printf("setup problem: a control row failed\n");
        return 2;
    }

    // Documented: locale modifier, alone and in the documented position [width][L][type]
    const char* specs[] {"{:L}", "{:Ld}", "{:6L}", "{:#Lx}", "{:{}}", "{0:>{1}}", "{:c}"};

    for (const auto spec : specs)
    {
        row<u64, u128, unsigned long long>("u64", "u128", spec, 65ULL);
        row<i64, i128, long long>("i64", "i128", spec, 65LL);
    }

    return violations != 0 ? 1 : 0;
}
