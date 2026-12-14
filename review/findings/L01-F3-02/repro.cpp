// L01-F3-02: to_chars with chars_format::hex writes another number for a negative subnormal value.
// Oracles (both independent of Boost.Charconv):
//   1. std::strtod of the written text (with the "0x" prefix C requires) must give the value back.
//   2. The text of -x must be "-" followed by the text of x.
// Controls: positive subnormals, negative normal values and the decimal formats of the same values.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace
{

int violations {0};

// Text written by to_chars; precision -2 means "call the overload without a precision".
template <typename T>
std::string text_of(const T v, const chars_format fmt, const int precision)
{
    char buf[128] {};
    const auto r {precision == -2 ? boost::charconv::to_chars(buf, buf + sizeof(buf), v, fmt)
                                  : boost::charconv::to_chars(buf, buf + sizeof(buf), v, fmt, precision)};
    if (r.ec != std::errc {})
    {
        std::printf("setup problem: to_chars failed in a 128 byte buffer\n");
        std::exit(2);
    }
    return std::string {buf, r.ptr};
}

// Value of a hexadecimal floating-point text without prefix, as C reads it.
double value_of_hex(const std::string& s)
{
    const bool neg {!s.empty() && s[0] == '-'};
    const std::string t {(neg ? "-0x" : "0x") + s.substr(neg ? 1 : 0)};
    return std::strtod(t.c_str(), nullptr);
}

template <typename T, typename F>
void row(const char* type_name, const F magnitude, const bool expect_ok_control)
{
    const T pos {magnitude};
    const T neg {-magnitude};

    // 1. shortest hex text: must read back as the value
    const auto tp {text_of(pos, chars_format::hex, -2)};
    const auto tn {text_of(neg, chars_format::hex, -2)};
    const auto bp {value_of_hex(tp)};
    const auto bn {value_of_hex(tn)};

    if (bp != static_cast<double>(magnitude))
    {
        std::printf("VIOLATION: %s{%a} hex text \"%s\" denotes %a\n", type_name, static_cast<double>(magnitude), tp.c_str(), bp);
        ++violations;
    }
    if (bn != -static_cast<double>(magnitude))
    {
        std::printf("VIOLATION: %s{%a} hex text \"%s\" denotes %a (%g instead of %g)%s\n", type_name, -static_cast<double>(magnitude), tn.c_str(), bn,
                    bn, -static_cast<double>(magnitude), expect_ok_control ? " [control row]" : "");
        ++violations;
    }
    else
    {
        std::printf("ok: %s{%a} hex text \"%s\"\n", type_name, -static_cast<double>(magnitude), tn.c_str());
    }

    // 2. sign symmetry, shortest and with precisions 0, 3 and 13
    for (const int precision : {-2, 0, 3, 13})
    {
        const auto p {text_of(pos, chars_format::hex, precision)};
        const auto n {text_of(neg, chars_format::hex, precision)};
        if (n != "-" + p)
        {
            std::printf("VIOLATION: %s hex precision %s: +x gives \"%s\", -x gives \"%s\"\n", type_name,
                        precision == -2 ? "none" : std::to_string(precision).c_str(), p.c_str(), n.c_str());
            ++violations;
        }
    }

    // control: the decimal formats of the same negative value are sign-symmetric
    for (const auto fmt : {chars_format::scientific, chars_format::general})
    {
        if (text_of(neg, fmt, -2) != "-" + text_of(pos, fmt, -2))
        {
            std::printf("setup problem: a decimal format is not sign-symmetric\n");
            std::exit(2);
        }
    }
}

} // namespace

int main()
{
    // Controls: negative normal values (the smallest normal, 1.5)
    row<f64, double>("f64", (std::numeric_limits<double>::min)(), true);
    row<f64, double>("f64", 1.5, true);
    row<f32, float>("f32", (std::numeric_limits<float>::min)(), true);

    if (violations != 0)
    {
        std::printf("setup problem: a control row failed\n");
        return 2;
    }

    // Subnormal magnitudes: the smallest, the largest, and two in between
    row<f64, double>("f64", std::numeric_limits<double>::denorm_min(), false);                 // 0x0.0000000000001p-1022
    row<f64, double>("f64", 0x0.fffffffffffffp-1022, false);
    row<f64, double>("f64", 0x0.8p-1022, false);
    row<f64, double>("f64", 1e-310, false);
    row<f32, float>("f32", std::numeric_limits<float>::denorm_min(), false);                   // 0x0.000002p-126
    row<f32, float>("f32", 0x0.fffffep-126f, false);
    row<f32, float>("f32", 1e-40f, false);
    row<bounded_float<-1.0, 1.0>, double>("bounded_float<-1.0, 1.0>", 1e-310, false);

    return violations != 0 ? 1 : 0;
}
