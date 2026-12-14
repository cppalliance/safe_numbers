// L01-F3-02 validator minimization.
// to_chars(hex) on a negative subnormal safe float reports success and writes the text of another number.
// No harness headers. Expected values are literals. Exit 1 on violation, 0 if the contract holds.
// A to_chars then from_chars(hex) round trip is not used: from_chars(hex) rejects subnormal text anyway.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace
{

int failures {0};

void check(const bool ok, const char* what, const std::string& got, const char* expected)
{
    std::printf("%s: %s  got \"%s\"  expected \"%s\"\n", ok ? "ok       " : "VIOLATION", what, got.c_str(), expected);
    if (!ok)
    {
        ++failures;
    }
}

template <typename T>
std::string hex_text(const T v)
{
    char buf[64] {};
    const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), v, chars_format::hex)};
    if (r.ec != std::errc {})
    {
        std::printf("setup problem: to_chars reported an error\n");
        std::exit(2);
    }
    return std::string {buf, r.ptr};
}

template <typename T>
std::string hex_text(const T v, const int precision)
{
    char buf[64] {};
    const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), v, chars_format::hex, precision)};
    if (r.ec != std::errc {})
    {
        std::printf("setup problem: to_chars reported an error\n");
        std::exit(2);
    }
    return std::string {buf, r.ptr};
}

// Bit pattern of a double, to compare without any floating-point comparison subtlety
unsigned long long bits_of(const double d)
{
    unsigned long long u {};
    std::memcpy(&u, &d, sizeof(u));
    return u;
}

} // namespace

int main()
{
    // Controls. Positive subnormal, negative smallest normal, negative ordinary value.
    check(hex_text(f64 {0x0.0000000000001p-1022}) == "0.0000000000001p-1022", "f64 +denorm_min        ", hex_text(f64 {0x0.0000000000001p-1022}), "0.0000000000001p-1022");
    check(hex_text(f64 {-0x1p-1022}) == "-1p-1022", "f64 -min (normal)      ", hex_text(f64 {-0x1p-1022}), "-1p-1022");
    check(hex_text(f64 {-1.5}) == "-1.8p+0", "f64 -1.5               ", hex_text(f64 {-1.5}), "-1.8p+0");
    check(hex_text(f32 {0x0.000002p-126f}) == "0.000002p-126", "f32 +denorm_min        ", hex_text(f32 {0x0.000002p-126f}), "0.000002p-126");
    if (failures != 0)
    {
        std::printf("setup problem: a control failed\n");
        return 2;
    }

    // 1. Text check. The expected text is "-" followed by the text the library writes for +x.
    check(hex_text(f64 {-0x0.0000000000001p-1022}) == "-0.0000000000001p-1022", "f64 -denorm_min        ", hex_text(f64 {-0x0.0000000000001p-1022}), "-0.0000000000001p-1022");
    check(hex_text(f64 {-0x0.8p-1022}) == "-0.8p-1022", "f64 -0x0.8p-1022       ", hex_text(f64 {-0x0.8p-1022}), "-0.8p-1022");
    check(hex_text(f32 {-0x0.000002p-126f}) == "-0.000002p-126", "f32 -denorm_min        ", hex_text(f32 {-0x0.000002p-126f}), "-0.000002p-126");
    check(hex_text(bounded_float<-1.0, 1.0> {-0x0.8p-1022}) == "-0.8p-1022", "bounded_float -0x0.8p-1022", hex_text(bounded_float<-1.0, 1.0> {-0x0.8p-1022}), "-0.8p-1022");
    check(hex_text(f64 {-0x0.8p-1022}, 3) == "-0.800p-1022", "f64 -0x0.8p-1022 prec 3", hex_text(f64 {-0x0.8p-1022}, 3), "-0.800p-1022");

    // 2. Value check that does not depend on the spelling: C strtod must read the text back as the value.
    {
        const auto text {hex_text(f64 {-0x0.8p-1022})};
        const auto c_text {"-0x" + text.substr(1)};
        const auto back {std::strtod(c_text.c_str(), nullptr)};
        const auto ok {bits_of(back) == 0x8008000000000000ULL};
        std::printf("%s: strtod(\"%s\") bits %016llx  expected 8008000000000000 (-0x0.8p-1022)\n", ok ? "ok       " : "VIOLATION", c_text.c_str(), bits_of(back));
        if (!ok)
        {
            ++failures;
        }
    }

    return failures != 0 ? 1 : 0;
}
