// L01-F3-02 validator check: where does the wrong text come from?
// Compares the safe_numbers wrapper, bare Boost.Charconv, std::to_chars and printf("%a") on the same double.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <string>

int main()
{
    for (const double d : {-0x0.0000000000001p-1022, -0x0.8p-1022, -1e-310, 0x0.8p-1022, -0x1p-1022})
    {
        char a[64] {};
        char b[64] {};
        char c[64] {};
        const auto ra {boost::charconv::to_chars(a, a + sizeof(a), boost::safe_numbers::f64 {d}, boost::charconv::chars_format::hex)};
        const auto rb {boost::charconv::to_chars(b, b + sizeof(b), d, boost::charconv::chars_format::hex)};
        const auto rc {std::to_chars(c, c + sizeof(c), d, std::chars_format::hex)};
        std::printf("%-24a wrapper \"%s\"  bare charconv \"%s\"  std::to_chars \"%s\"\n", d,
                    std::string {a, ra.ptr}.c_str(), std::string {b, rb.ptr}.c_str(), std::string {c, rc.ptr}.c_str());
    }
    return 0;
}
