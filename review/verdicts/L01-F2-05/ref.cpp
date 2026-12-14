// L01-F2-05 validator reference check. No Boost.SafeNumbers header.
// What do the standard library and bare Boost.Charconv return for the same hex texts?
// Informational: prints a table and always exits 0.

#include <boost/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <system_error>

int main()
{
    const char* texts[] {"1p+0", "1p+3", "1p-1", "1.8p+0", "1.8", "0.8", "a", "1.3a2bp-10", "1.234p-10",
                         "1.fffffffffffffp+1023", "1p-1022"};

    for (const auto* text : texts)
    {
        const auto len {std::strlen(text)};

        const std::string c_text {std::string {"0x"} + text};
        const auto by_strtod {std::strtod(c_text.c_str(), nullptr)};

        double by_boost {7.5};
        const auto rb {boost::charconv::from_chars(text, text + len, by_boost, boost::charconv::chars_format::hex)};

        std::printf("%-24s strtod %.17g | boost.charconv %.17g (ec %d)", text, by_strtod, by_boost, static_cast<int>(rb.ec));

#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
        double by_std {7.5};
        const auto rs {std::from_chars(text, text + len, by_std, std::chars_format::hex)};
        std::printf(" | std::from_chars %.17g (ec %d)", by_std, static_cast<int>(rs.ec));
#else
        std::printf(" | std::from_chars for double not available");
#endif
        std::printf("\n");
    }

    return 0;
}
