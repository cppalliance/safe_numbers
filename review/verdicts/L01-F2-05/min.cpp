// L01-F2-05 validator minimization.
// from_chars(..., chars_format::hex) into f64 must read hexadecimal floating-point notation
// (doc/modules/ROOT/pages/charconv.adoc:216). Expected values are C++17 hexfloat literals.
// Exit 0: every check holds; 1: at least one check fails.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <limits>
#include <system_error>

using boost::safe_numbers::f64;
using boost::charconv::chars_format;

namespace {

int failures {0};

// Parse text as hex into f64 and compare with the literal expected value
void expect_value(const char* text, const double expected)
{
    f64 v {7.5};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v, chars_format::hex)};
    const auto got {static_cast<double>(v)};

    // Same call on the bare double, to tell the wrapper from Boost.Charconv
    double raw {7.5};
    const auto rr {boost::charconv::from_chars(text, text + std::strlen(text), raw, chars_format::hex)};

    const bool ok {r.ec == std::errc {} && got == expected};
    if (!ok)
    {
        ++failures;
    }

    std::printf("%s \"%s\": expected %.17g, f64 got %.17g (ec %d), bare double got %.17g (ec %d)\n",
                ok ? "ok:       " : "VIOLATION:", text, expected, got, static_cast<int>(r.ec), raw, static_cast<int>(rr.ec));
}

} // namespace

int main()
{
    // Step 1: the text that the library's own to_chars(hex) writes is hexfloat notation
    char buffer[64] {};
    const auto w {boost::charconv::to_chars(buffer, buffer + sizeof(buffer), f64 {8.0}, chars_format::hex)};
    if (w.ec != std::errc {} || static_cast<std::size_t>(w.ptr - buffer) != 4U || std::memcmp(buffer, "1p+3", 4U) != 0)
    {
        std::printf("setup: to_chars(f64{8.0}, hex) did not write \"1p+3\"\n");
        return 2;
    }

    // Step 2: reading that notation back
    expect_value("1p+0", 0x1p+0);                    // control: 1.0 on any reading
    expect_value("1p+3", 0x1p+3);                    // 8.0
    expect_value("1p-1", 0x1p-1);                    // 0.5
    expect_value("1.8p+0", 0x1.8p+0);                // 1.5
    expect_value("1.fffffffffffffp+1023", 0x1.fffffffffffffp+1023);  // DBL_MAX

    if (0x1.fffffffffffffp+1023 != std::numeric_limits<double>::max() || 0x1p+3 != 8.0 || 0x1.8p+0 != 1.5 || 0x1p-1 != 0.5)
    {
        std::printf("setup: the hexfloat literals do not have the values assumed\n");
        return 2;
    }

    if (failures != 0)
    {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
