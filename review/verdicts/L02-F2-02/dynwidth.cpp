// L02-F2-02 validator side check: the secondary symptom (nested width field). Informational only.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <format>
#include <string>

using namespace boost::safe_numbers;

template <class T>
std::string fmt_rt(const char* spec, const T& value, const int width)
{
    try
    {
        return std::string {"\""} + std::vformat(spec, std::make_format_args(value, width)) + "\"";
    }
    catch (const std::format_error& e)
    {
        return std::string {"<std::format_error: "} + e.what() + ">";
    }
}

int main()
{
    const int width {12};
    const u64 a64 {1234567ULL};
    const u128 a128 {boost::int128::uint128 {1234567ULL}};
    const boost::int128::uint128 raw {1234567ULL};

    for (const char* spec : {"{:{}}", "{0:>{1}}", "{:12}"})
    {
        std::printf("%-10s u64 %s | u128 %s | bare uint128 %s\n", spec, fmt_rt(spec, a64, width).c_str(),
                    fmt_rt(spec, a128, width).c_str(), fmt_rt(spec, raw, width).c_str());
    }
    return 0;
}
