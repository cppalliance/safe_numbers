// L01-F3-01, {fmt} companion (not run by run.sh; needs {fmt}, see claim.md).
// The same width loop is in boost/int128/fmt_format.hpp:151, reached through
// <boost/safe_numbers/fmt_format.hpp>.

#define FMT_HEADER_ONLY
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <fmt/format.h>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace
{

template <typename T>
std::string outcome(const char* spec, const T v)
{
    try
    {
        return "returned \"" + fmt::format(fmt::runtime(spec), v) + "\"";
    }
    catch (const fmt::format_error&)
    {
        return "fmt::format_error";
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

} // namespace

int main()
{
    int violations {0};
    const char* specs[] {"{:4294967301}", "{:2147483648}"};

    for (const auto spec : specs)
    {
        const unsigned long long control {7};
        const auto expected {outcome(spec, control)};
        const auto observed {outcome(spec, u128 {7U})};

        if (expected == "fmt::format_error" && observed != "fmt::format_error")
        {
            std::printf("VIOLATION: fmt::format(fmt::runtime(\"%s\"), u128{7}): unsigned long long gives %s, the safe type %s\n",
                        spec, expected.c_str(), observed.c_str());
            ++violations;
        }
    }

    return violations != 0 ? 1 : 0;
}
