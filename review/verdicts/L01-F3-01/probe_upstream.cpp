// The same specs on boost::int128::uint128 and on the builtin unsigned __int128, with no safe_numbers header.
#include <boost/int128.hpp>
#include <boost/int128/format.hpp>
#include <cstdio>
#include <format>
#include <stdexcept>
#include <string>

namespace
{

template <typename T>
std::string run(const char* spec, const T v)
{
    try
    {
        return "\"" + std::vformat(spec, std::make_format_args(v)) + "\"";
    }
    catch (const std::format_error& e)
    {
        return std::string {"format_error("} + e.what() + ")";
    }
    catch (const std::length_error&)
    {
        return "length_error";
    }
    catch (...)
    {
        return "other";
    }
}

} // namespace

int main()
{
    const boost::int128::uint128 up {7U};
    const unsigned __int128 native {7U};
    const unsigned long long ull {7U};

    for (const char* spec : {"{:4294967301}", "{:04294967301x}", "{:*<4294967301}", "{:18446744073709551621}", "{:2147483648}"})
    {
        std::printf("%-26s ull: %s | unsigned __int128: %s | int128::uint128: %s\n", spec,
                    run(spec, ull).c_str(), run(spec, native).c_str(), run(spec, up).c_str());
    }

    return 0;
}
