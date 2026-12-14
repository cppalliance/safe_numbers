// L01-F3-04 minimized: std::format rejects the documented locale modifier L for u128 and i128.
// Expected strings are literals: in the default "C" locale {:L} of 65 is "65" and {:8L} is "      65".
// Build with -DMIN_LITERAL to see that a literal format string does not compile.
// No harness oracle headers are used.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <format>
#include <string>

using namespace boost::safe_numbers;

namespace
{

// Formats v with a runtime spec; a format_error becomes a visible marker string
template <typename T>
std::string fmt_rt(const char* spec, const T v)
{
    try
    {
        return std::vformat(spec, std::make_format_args(v));
    }
    catch (const std::format_error& e)
    {
        return std::string {"THROWS std::format_error: "} + e.what();
    }
}

int failures {0};
int setup_errors {0};

void check(const char* what, const std::string& got, const char* expected, const bool is_control)
{
    const bool ok {got == expected};
    std::printf("%s %s: got [%s], expected [%s]\n", ok ? "ok:" : (is_control ? "SETUP:" : "VIOLATION:"), what, got.c_str(), expected);

    if (!ok)
    {
        if (is_control)
        {
            ++setup_errors;
        }
        else
        {
            ++failures;
        }
    }
}

} // namespace

#ifdef MIN_LITERAL
// The doc example is std::format("{:L}", u32{1234567}); this is the same call with u128
const auto literal_probe {std::format("{:L}", u128 {65U})};
#endif

int main()
{
    // Controls: the builtin, a 64-bit safe type with L, and u128 / i128 without L
    check("{:L} unsigned long long", fmt_rt("{:L}", 65ULL), "65", true);
    check("{:L} u32", fmt_rt("{:L}", u32 {65U}), "65", true);
    check("{:L} u64", fmt_rt("{:L}", u64 {65U}), "65", true);
    check("{:L} i64", fmt_rt("{:L}", i64 {65}), "65", true);
    check("{:d} u128", fmt_rt("{:d}", u128 {65U}), "65", true);
    check("{:8d} i128", fmt_rt("{:8d}", i128 {65}), "      65", true);

    // The documented locale modifier on the 128-bit types
    check("{:L} u128", fmt_rt("{:L}", u128 {65U}), "65", false);
    check("{:L} i128", fmt_rt("{:L}", i128 {65}), "65", false);
    check("{:8L} u128", fmt_rt("{:8L}", u128 {65U}), "      65", false);
    check("{:8Ld} i128", fmt_rt("{:8Ld}", i128 {65}), "      65", false);

    if (setup_errors != 0)
    {
        return 2;
    }

    return failures != 0 ? 1 : 0;
}
