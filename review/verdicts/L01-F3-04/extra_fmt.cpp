// L01-F3-04 side check (validator): the same specs through {fmt}, header-only mode.
// Prints observations only; the exit code is always 0.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <cstdio>
#include <exception>
#include <stdexcept>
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
        return "[" + fmt::format(fmt::runtime(spec), v, width) + "]";
    }
    catch (const fmt::format_error& e)
    {
        return std::string {"fmt::format_error: "} + e.what();
    }
    catch (const std::logic_error& e)
    {
        return std::string {"std::logic_error (not fmt::format_error): "} + e.what();
    }
    catch (const std::exception& e)
    {
        return std::string {"other exception: "} + e.what();
    }
}

template <typename T>
void show(const char* name, const T v)
{
    const char* specs[] {"{:d}", "{:L}", "{:{}}", "{:c}"};

    for (const auto spec : specs)
    {
        std::printf("%-22s %-8s %s\n", name, spec, fmt_rt(spec, v).c_str());
    }
}

} // namespace

int main()
{
    std::printf("FMT_VERSION %d\n", FMT_VERSION);
    show("unsigned long long", 65ULL);
    show("u64", u64 {65U});
    show("u128", u128 {65U});
    show("i128", i128 {65});
    return 0;
}
