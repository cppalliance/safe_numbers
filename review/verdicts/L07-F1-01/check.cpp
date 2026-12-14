// L07-F1-01 (validator): independent check of the expected values with cpp_int.
// No safe_numbers header. Each literal is compared with cpp_int built from the double,
// and then against the i64 range. Exit 0 when every statement in the verdict holds.

#include <boost/multiprecision/cpp_int.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>

using boost::multiprecision::cpp_int;

static int bad {0};

static void expect(const char* what, const double x, const char* decimal, const bool fits_expected)
{
    const cpp_int from_double {x};
    const cpp_int from_text {std::string {decimal}};
    const auto fits {from_double >= cpp_int {std::numeric_limits<std::int64_t>::min()} &&
                     from_double <= cpp_int {std::numeric_limits<std::int64_t>::max()}};
    const auto ok {from_double == from_text && fits == fits_expected};
    if (!ok)
    {
        ++bad;
    }
    std::printf("%-28s = %s  fits i64: %s  %s\n", what, from_double.str().c_str(), fits ? "yes" : "no", ok ? "ok" : "MISMATCH");
}

int main()
{
    expect("0x1p53", 0x1p53, "9007199254740992", true);
    expect("0x1.fffffffffffffp62", 0x1.fffffffffffffp62, "9223372036854774784", true);
    expect("-0x1p63", -0x1p63, "-9223372036854775808", true);
    expect("(double)0x1.fffffep62F", static_cast<double>(0x1.fffffep62F), "9223371487098961920", true);

    expect("0x1p63", 0x1p63, "9223372036854775808", false);
    expect("-0x1.0000000000001p63", -0x1.0000000000001p63, "-9223372036854777856", false);
    expect("1e30", 1e30, "1000000000000000019884624838656", false);
    expect("-1e30", -1e30, "-1000000000000000019884624838656", false);
    expect("(double)0x1p63F", static_cast<double>(0x1p63F), "9223372036854775808", false);
    expect("(double)-1e30F", static_cast<double>(-1e30F), "-1000000015047466219876688855040", false);
    expect("(double)-0x1.000002p63F", static_cast<double>(-0x1.000002p63F), "-9223373136366403584", false);
    return bad == 0 ? 0 : 1;
}
