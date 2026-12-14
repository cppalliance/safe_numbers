// H1: width overflow in the 128-bit std::formatter parse (int128/format.hpp:153)
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <format>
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
        const auto s {std::vformat(spec, std::make_format_args(v))};
        return "ok size=" + std::to_string(s.size()) + (s.size() < 40 ? " [" + s + "]" : "");
    }
    catch (const std::format_error& e)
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

int main(int argc, char** argv)
{
    const char* specs[] = {"{:2147483647}", "{:2147483648}", "{:4294967296}", "{:4294967301}", "{:4294967301x}", "{:04294967301}", "{:*<4294967301}",
                           "{:99999999999999999999}", "{:18446744073709551621}", "{:00000000005}", "{:6442450944}"};
    const int from {argc > 1 ? std::atoi(argv[1]) : 1};
    for (int i {from}; i < static_cast<int>(sizeof(specs) / sizeof(specs[0])); ++i)
    {
        const auto spec {specs[i]};
        const unsigned long long b {7};
        const unsigned __int128 b128 {7};
        std::printf("%-28s ull : %s\n", spec, probe(spec, b).c_str());
        std::printf("%-28s u128b: %s\n", spec, probe(spec, b128).c_str());
        std::printf("%-28s u64 : %s\n", spec, probe(spec, u64 {7}).c_str());
        std::fflush(stdout);
        std::printf("%-28s u128: %s\n", spec, probe(spec, u128 {7U}).c_str());
        std::fflush(stdout);
        std::printf("%-28s i128: %s\n", spec, probe(spec, i128 {-7}).c_str());
        std::fflush(stdout);
    }
    return 0;
}
