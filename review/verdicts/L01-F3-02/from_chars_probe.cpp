// L01-F3-02 validator side probe. Not part of the finding.
// Shows why a to_chars then from_chars(hex) round trip was not used as an oracle in min.cpp.
// Reference: C strtod of "0x" + text.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

int main()
{
    for (const char* s : {"1p+0", "1.8p+0", "1p-1022", "0.8p-1022", "0.0000000000001p-1022"})
    {
        boost::safe_numbers::f64 a {1.0};
        double b {1.0};
        const auto ra {boost::charconv::from_chars(s, s + std::strlen(s), a, boost::charconv::chars_format::hex)};
        const auto rb {boost::charconv::from_chars(s, s + std::strlen(s), b, boost::charconv::chars_format::hex)};
        const auto ref {std::strtod((std::string {"0x"} + s).c_str(), nullptr)};
        std::printf("%-24s wrapper ec=%d value=%a | bare charconv ec=%d value=%a | strtod %a\n", s,
                    static_cast<int>(ra.ec), static_cast<double>(a), static_cast<int>(rb.ec), b, ref);
    }
    return 0;
}
