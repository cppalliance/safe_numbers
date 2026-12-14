#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <format>
#include <cstdio>
#include <string>
#include <locale>

using namespace boost::safe_numbers;

template <class T>
std::string try_fmt(const char* spec, const T& v, int width = -1)
{
    try
    {
        if (width >= 0)
        {
            return "\"" + std::vformat(spec, std::make_format_args(v, width)) + "\"";
        }
        return "\"" + std::vformat(spec, std::make_format_args(v)) + "\"";
    }
    catch (const std::format_error& e)
    {
        return std::string {"format_error("} + e.what() + ")";
    }
    catch (const std::exception& e)
    {
        return std::string {"exception("} + e.what() + ")";
    }
}

int main()
{
    const unsigned long long b {1234567ULL};
    const long long sb {-1234567LL};
    const u64 a64 {1234567ULL};
    const u128 a128 {boost::int128::uint128 {1234567ULL}};
    const i128 s128 {boost::int128::int128 {-1234567LL}};
    const i64 s64 {-1234567LL};
    for (const char* spec : {"{}", "{:L}", "{:Ld}", "{:10L}", "{:#Lx}", "{:>12L}", "{:+L}", "{:c}", "{:x}", "{:#b}", "{:^20}", "{:020}", "{: }", "{:+}"})
    {
        std::printf("%-8s builtin=%s u64=%s u128=%s | i64=%s i128=%s\n", spec, try_fmt(spec, b).c_str(), try_fmt(spec, a64).c_str(), try_fmt(spec, a128).c_str(), try_fmt(spec, s64).c_str(), try_fmt(spec, s128).c_str());
    }
    for (const char* spec : {"{:{}}", "{0:{1}}", "{:>{}x}"})
    {
        std::printf("%-8s builtin=%s u64=%s u128=%s | i64=%s i128=%s\n", spec, try_fmt(spec, b, 12).c_str(), try_fmt(spec, a64, 12).c_str(), try_fmt(spec, a128, 12).c_str(), try_fmt(spec, s64, 12).c_str(), try_fmt(spec, s128, 12).c_str());
    }
    return 0;
}
