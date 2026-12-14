// Parse-only probe: what width does each formatter store or reject, with no formatting at all.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/int128/format.hpp>
#include <cstdio>
#include <format>
#include <string_view>

namespace
{

// Parses spec (text after the colon, with the closing brace) with the formatter of T.
template <typename T>
const char* parse_only(const std::string_view spec)
{
    try
    {
        std::formatter<T> f {};
        std::format_parse_context ctx {spec};
        static_cast<void>(f.parse(ctx));
        return "accepted";
    }
    catch (const std::format_error&)
    {
        return "format_error";
    }
}

// Stored width of the 128-bit formatters (padding_digits is a public member upstream).
template <typename T>
int stored_width(const std::string_view spec)
{
    std::formatter<T> f {};
    std::format_parse_context ctx {spec};
    static_cast<void>(f.parse(ctx));
    return f.padding_digits;
}

} // namespace

int main()
{
    using namespace boost::safe_numbers;

    for (const std::string_view spec : {"65535}", "65536}", "2147483647}", "2147483648}", "4294967301}", "18446744073709551621}", "99999999999999999999}"})
    {
        std::printf("%-22.*s ull: %-12s u64: %-12s unsigned __int128: %-12s | stored: u128 %d, i128 %d, int128::uint128 %d\n",
                    static_cast<int>(spec.size()), spec.data(),
                    parse_only<unsigned long long>(spec), parse_only<u64>(spec), parse_only<unsigned __int128>(spec),
                    stored_width<u128>(spec), stored_width<i128>(spec), stored_width<boost::int128::uint128>(spec));
    }

    return 0;
}
