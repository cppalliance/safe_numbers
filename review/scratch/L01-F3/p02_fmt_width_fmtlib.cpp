// H1b: the same width loop in int128/fmt_format.hpp through fmt::formatter<u128>
#define FMT_HEADER_ONLY
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <fmt/format.h>
#include <string>
#include <cstdio>
#include <stdexcept>
#include <new>

using namespace boost::safe_numbers;

template <typename T>
std::string probe(const char* spec, const T v)
{
    try
    {
        const auto s {fmt::format(fmt::runtime(spec), v)};
        return "ok size=" + std::to_string(s.size()) + (s.size() < 40 ? " [" + s + "]" : "");
    }
    catch (const fmt::format_error& e)
    {
        return std::string {"format_error: "} + e.what();
    }
    catch (const std::length_error& e)
    {
        return std::string {"length_error: "} + e.what();
    }
    catch (const std::bad_alloc& e)
    {
        return std::string {"bad_alloc: "} + e.what();
    }
    catch (const std::exception& e)
    {
        return std::string {"other: "} + e.what();
    }
}

int main()
{
    const char* specs[] = {"{:2147483647x}", "{:2147483648}", "{:4294967301}", "{:04294967301}", "{:18446744073709551621}"};
    for (const auto spec : specs)
    {
        const unsigned long long b {7};
        std::printf("%-28s ull : %s\n", spec, std::string {spec} == "{:2147483647x}" ? "skipped" : probe(spec, b).c_str());
        std::printf("%-28s u64 : %s\n", spec, std::string {spec} == "{:2147483647x}" ? "skipped" : probe(spec, u64 {7}).c_str());
        std::fflush(stdout);
        if (std::string {spec} != "{:2147483647x}")
        {
            std::printf("%-28s u128: %s\n", spec, probe(spec, u128 {7U}).c_str());
            std::fflush(stdout);
            std::printf("%-28s i128: %s\n", spec, probe(spec, i128 {-7}).c_str());
            std::fflush(stdout);
        }
    }
    return 0;
}
