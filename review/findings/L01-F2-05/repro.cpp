// L01-F2-05: from_chars with chars_format::hex does not read hexadecimal floating-point
// notation. The text that to_chars(hex) writes for a value is read back as another value
// (no error) or rejected as out of range.
// Oracles: (1) round trip through the library's own to_chars(hex); (2) std::strtod on "0x" + text,
// which parses C99 hexadecimal floating-point notation.
// Exit 0: every row reads back the right value; 1: a wrong value or a spurious error.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace {

int violations {0};

auto ec_name(const std::errc e) -> const char*
{
    if (e == std::errc {})
    {
        return "ok";
    }
    if (e == std::errc::invalid_argument)
    {
        return "invalid_argument";
    }
    if (e == std::errc::result_out_of_range)
    {
        return "result_out_of_range";
    }
    return "other";
}

// T: safe float type, B: its builtin type. Write x with to_chars(fmt), read the text back with from_chars(fmt).
template <typename T, typename B>
void round_trip(const char* tname, const B x, const chars_format fmt, const char* fname, const bool counted)
{
    char buffer[128] {};
    const auto w {boost::charconv::to_chars(buffer, buffer + sizeof(buffer), T {x}, fmt)};
    if (w.ec != std::errc {})
    {
        std::printf("setup:     to_chars failed for %a\n", static_cast<double>(x));
        return;
    }

    T back {B {7.5}};
    const auto r {boost::charconv::from_chars(buffer, w.ptr, back, fmt)};
    const B got {static_cast<B>(back)};
    const std::string text {buffer, static_cast<std::size_t>(w.ptr - buffer)};

    if (r.ec == std::errc {} && got == x)
    {
        std::printf("%s %s %s: %.17g -> \"%s\" -> %.17g\n", counted ? "ok:       " : "control:  ", tname, fname,
                    static_cast<double>(x), text.c_str(), static_cast<double>(got));
        return;
    }

    if (counted)
    {
        ++violations;
    }

    if (r.ec == std::errc {})
    {
        std::printf("%s %s %s: %.17g -> \"%s\" -> %.17g with ec ok (silent wrong value)\n", counted ? "VIOLATION:" : "control:  ", tname, fname,
                    static_cast<double>(x), text.c_str(), static_cast<double>(got));
    }
    else
    {
        std::printf("%s %s %s: %.17g -> \"%s\" -> ec=%s (the value is representable)\n", counted ? "VIOLATION:" : "control:  ", tname, fname,
                    static_cast<double>(x), text.c_str(), ec_name(r.ec));
    }
}

// Parse hand-written hex text; expected value from std::strtod("0x" + text)
void parse(const char* text)
{
    const std::string c_text {std::string {"0x"} + text};
    const double expected {std::strtod(c_text.c_str(), nullptr)};

    f64 v {7.5};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v, chars_format::hex)};
    const double got {static_cast<double>(v)};

    if (r.ec == std::errc {} && got == expected)
    {
        std::printf("ok:        f64 from_chars(\"%s\", hex) = %.17g\n", text, got);
        return;
    }

    ++violations;

    if (r.ec == std::errc {})
    {
        std::printf("VIOLATION: f64 from_chars(\"%s\", hex) = %.17g with ec ok, hexadecimal floating-point value is %.17g\n", text, got, expected);
    }
    else
    {
        std::printf("VIOLATION: f64 from_chars(\"%s\", hex) gives ec=%s, hexadecimal floating-point value is %.17g\n", text, ec_name(r.ec), expected);
    }
}

} // namespace

int main()
{
    // Controls: the same values round trip in the default format
    round_trip<f64, double>("f64", 0.5, chars_format::general, "general", false);
    round_trip<f64, double>("f64", 3.141592653589793, chars_format::general, "general", false);
    round_trip<f64, double>("f64", std::numeric_limits<double>::max(), chars_format::scientific, "scientific", false);

    // Round trip in hex
    round_trip<f64, double>("f64", 1.0, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", 0.5, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", 2.0, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", 8.0, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", 1.5, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", -0.75, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", 3.141592653589793, chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", std::numeric_limits<double>::max(), chars_format::hex, "hex", true);
    round_trip<f64, double>("f64", std::numeric_limits<double>::min(), chars_format::hex, "hex", true);
    round_trip<f32, float>("f32", 0.5F, chars_format::hex, "hex", true);
    round_trip<f32, float>("f32", 1.5F, chars_format::hex, "hex", true);
    round_trip<f32, float>("f32", std::numeric_limits<float>::max(), chars_format::hex, "hex", true);
    round_trip<bounded_float<0.0, 10000.0>, double>("bounded_float<0.0, 10000.0>", 8.0, chars_format::hex, "hex", true);

    // Hand-written hexadecimal floating-point text
    parse("a");
    parse("ff");
    parse("1p3");
    parse("1.8p3");
    parse("1.8");
    parse("0.8");
    parse("1p-1");
    parse("1.fffffffffffffp1023");
    parse("1p-1022");

    if (violations != 0)
    {
        std::printf("%d violation(s): chars_format::hex text is not read as hexadecimal floating-point notation\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
