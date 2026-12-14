// Probe: hex-format float from_chars, plain Boost.Charconv vs the safe wrapper vs std::from_chars vs strtod("0x...").
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace boost::safe_numbers;

static const char* ec_name(std::errc e)
{
    if (e == std::errc {}) { return "ok"; }
    if (e == std::errc::invalid_argument) { return "invalid_argument"; }
    if (e == std::errc::result_out_of_range) { return "result_out_of_range"; }
    return "other";
}

int main()
{
    for (const char* t : {"1.5", "1.8", "1.8p0", "1.8p3", "1p3", "a", "ff", "ff.8", "0.8", "1.5000000000000000000000000000000000000001", "1.fffffffffffffp1023",
                          "1p-1074", "1p-1075", "1p-1022", "0.8p-1022", "1p1024", "0x10", ".", "inf", "nan", "1.0", "10", "1.", "0.1", "1.00000001", "123.456p-3",
                          "1.fffffffffffff8p0", "1.fffffffffffff7p0", "1.921fb54442d18p1", "1.921fb54442d18p+1", "1P3", "1.8P3", "abc.defp5", "ABC.DEFP5"})
    {
        const auto len {std::strlen(t)};
        double plain {7.5};
        const auto rp {boost::charconv::from_chars(t, t + len, plain, boost::charconv::chars_format::hex)};
        f64 safe {7.5};
        const auto rs {boost::charconv::from_chars(t, t + len, safe, boost::charconv::chars_format::hex)};
        const std::string c {std::string {"0x"} + t};
        char* end {};
        const double st {std::strtod(c.c_str(), &end)};
        std::printf("%-46s boost(double): %-19s %-24a +%td | safe f64: %-19s %-24a | strtod(0x..): %-24a +%td", t, ec_name(rp.ec), plain, rp.ptr - t,
                    ec_name(rs.ec), static_cast<double>(safe), st, end - c.c_str() - 2);
#if defined(__GLIBCXX__)
        double sd {7.5};
        const auto r3 {std::from_chars(t, t + len, sd, std::chars_format::hex)};
        std::printf(" | std: %-19s %a +%td", ec_name(r3.ec), sd, r3.ptr - t);
#endif
        std::printf("\n");
    }
    return 0;
}
