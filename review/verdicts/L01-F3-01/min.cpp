// L01-F3-01 minimized: std::vformat on u128 with a width of 2^31 or more.
// Literal expectations only; no harness headers.
// Exit 0: both specs are rejected with std::format_error. Exit 1: they are not.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdio>
#include <format>
#include <stdexcept>
#include <string>

namespace
{

// Returns "format_error", "length_error", "other" or the formatted text in quotes.
template <typename T>
std::string run(const char* spec, const T v)
{
    try
    {
        return "\"" + std::vformat(spec, std::make_format_args(v)) + "\"";
    }
    catch (const std::format_error&)
    {
        return "format_error";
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
    using boost::safe_numbers::u128;
    using boost::safe_numbers::u64;

    const u128 wide {7U};
    const u64 narrow {7U};
    const unsigned long long builtin {7U};
    int rc {0};

    // Sanity: an ordinary width behaves.
    if (run("{:5}", wide) != "\"    7\"")
    {
        std::printf("setup problem\n");
        return 2;
    }

    // 4294967301 == 2^32 + 5, 2147483648 == 2^31.
    for (const char* spec : {"{:4294967301}", "{:2147483648}"})
    {
        const auto b {run(spec, builtin)};
        const auto n {run(spec, narrow)};
        const auto w {run(spec, wide)};
        std::printf("%-16s unsigned long long: %s | u64: %s | u128: %s\n", spec, b.c_str(), n.c_str(), w.c_str());

        if (b != "format_error" || n != "format_error")
        {
            std::printf("setup problem: the reference does not reject the spec\n");
            return 2;
        }

        if (w != "format_error")
        {
            std::printf("VIOLATION: u128 with %s gives %s, expected format_error\n", spec, w.c_str());
            rc = 1;
        }
    }

    return rc;
}
