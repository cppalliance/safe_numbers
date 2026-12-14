// L01-F3-01: std::vformat on u128 / i128 with a width of 2^31 or more.
// Expected: std::format_error, as for unsigned long long and unsigned __int128 with the same spec.
// Observed: signed integer overflow in the width parser (boost/int128/format.hpp:153); the wrapped
// width is then used (a 5 character field for "{:4294967301}"), or std::length_error is thrown.
// Under UBSan the overflow is reported and the program aborts before any VIOLATION line.
//
// Build with -DL01_F3_01_LITERAL to see the compile-time companion (a literal format string
// with the same width is rejected by the compiler).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <exception>
#include <format>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace
{

// Formats v with a runtime spec and describes the outcome.
template <typename T>
std::string outcome(const char* spec, const T v)
{
    try
    {
        const auto s {std::vformat(spec, std::make_format_args(v))};
        return "returned \"" + s + "\"";
    }
    catch (const std::format_error&)
    {
        return "std::format_error";
    }
    catch (const std::length_error&)
    {
        return "std::length_error";
    }
    catch (const std::exception& e)
    {
        return std::string {"another exception: "} + e.what();
    }
}

int violations {0};

template <typename T>
void row(const char* type_name, const char* spec, const T v)
{
    const unsigned long long control {7};
    const auto expected {outcome(spec, control)};
    const auto observed {outcome(spec, v)};

    if (expected == "std::format_error" && observed != "std::format_error")
    {
        std::printf("VIOLATION: std::vformat(\"%s\", %s): unsigned long long gives %s, the safe type %s\n",
                    spec, type_name, expected.c_str(), observed.c_str());
        ++violations;
    }
    else
    {
        std::printf("ok: std::vformat(\"%s\", %s): builtin %s, safe type %s\n", spec, type_name, expected.c_str(), observed.c_str());
    }
}

} // namespace

#ifdef L01_F3_01_LITERAL
// With a literal format string the parser runs in constant evaluation, so this line must not compile.
const auto literal_probe {std::format("{:4294967301}", u128 {7U})};
#endif

int main()
{
    // 4294967301 is 2^32 + 5, 18446744073709551621 is 2^64 + 5, 2147483648 is 2^31.
    // No row asks for a wrapped width above 5, so no large allocation takes place.
    const char* specs[] {"{:4294967301}", "{:04294967301x}", "{:*<4294967301}", "{:18446744073709551621}", "{:2147483648}"};

    // Controls: widths the standard accepts must give the builtin output for every type.
    if (outcome("{:5}", u128 {7U}) != "returned \"    7\"" || outcome("{:05x}", i128 {-7}) != "returned \"-0007\"")
    {
        std::printf("setup problem: a plain width does not format as expected\n");
        return 2;
    }

    for (const auto spec : specs)
    {
        row("u64{7}", spec, u64 {7U});
        row("u128{7}", spec, u128 {7U});
        row("i128{-7}", spec, i128 {-7});
    }

    return violations != 0 ? 1 : 0;
}
