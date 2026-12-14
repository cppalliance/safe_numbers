// L01-F3-04 side checks (validator): where the rejection comes from and how far it reaches.
// Prints observations only; the exit code is always 0.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <exception>
#include <format>
#include <locale>
#include <string>

using namespace boost::safe_numbers;

namespace
{

template <typename T>
std::string fmt_rt(const char* spec, const T v)
{
    const int width {6};
    try
    {
        return "[" + std::vformat(spec, std::make_format_args(v, width)) + "]";
    }
    catch (const std::format_error& e)
    {
        return std::string {"std::format_error: "} + e.what();
    }
    catch (const std::exception& e)
    {
        return std::string {"other exception: "} + e.what();
    }
}

template <typename T>
void show(const char* name, const T v)
{
    const char* specs[] {"{:d}", "{:L}", "{:#Lx}", "{:{}}", "{0:>{1}}", "{:c}"};

    for (const auto spec : specs)
    {
        std::printf("%-28s %-10s %s\n", name, spec, fmt_rt(spec, v).c_str());
    }
}

} // namespace

int main()
{
    show("unsigned long long", 65ULL);
    show("unsigned __int128 (builtin)", static_cast<unsigned __int128>(65));
    show("__int128 (builtin)", static_cast<__int128>(65));
    show("boost::int128::uint128", boost::int128::uint128 {65U});
    show("boost::int128::int128", boost::int128::int128 {65});
    show("u64", u64 {65U});
    show("u128", u128 {65U});
    show("i128", i128 {65});

    // Grouping locale, as in the doc example for u32
    try
    {
        std::locale::global(std::locale {"en_US.UTF-8"});
        std::printf("en_US u32  {:L} %s\n", fmt_rt("{:L}", u32 {1234567U}).c_str());
        std::printf("en_US u64  {:L} %s\n", fmt_rt("{:L}", u64 {1234567U}).c_str());
        std::printf("en_US u128 {:L} %s\n", fmt_rt("{:L}", u128 {1234567U}).c_str());
    }
    catch (const std::exception& e)
    {
        std::printf("locale en_US.UTF-8 not available: %s\n", e.what());
    }

    return 0;
}
