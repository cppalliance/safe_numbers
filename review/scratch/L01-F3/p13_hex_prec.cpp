// Side check (F1): hex to_chars with a precision against std::to_chars, by value (strtod of both texts).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <random>
#include <string>

using namespace boost::safe_numbers;

double parse_hex(const std::string& s)
{
    std::string t {};
    std::size_t i {0};
    if (!s.empty() && s[0] == '-')
    {
        t = "-";
        i = 1;
    }
    t += "0x";
    t += s.substr(i);
    return std::strtod(t.c_str(), nullptr);
}

template <typename T, typename F>
void run(const char* name, std::mt19937_64& gen, const long n, const int maxprec)
{
    static char a[512];
    static char b[512];
    long total {0};
    long text_diff {0};
    long value_diff {0};
    long value_diff_negsub {0};
    for (long i {0}; i < n; ++i)
    {
        F raw {};
        const auto r {gen()};
        if (sizeof(F) == 8)
        {
            auto bits {r};
            if (i % 4 == 0) { bits &= 0x800FFFFFFFFFFFFFULL; }
            std::memcpy(&raw, &bits, 8);
        }
        else
        {
            auto bits {static_cast<std::uint32_t>(r)};
            if (i % 4 == 0) { bits &= 0x807FFFFFU; }
            std::memcpy(&raw, &bits, 4);
        }
        if (i % 16 == 3) { raw = static_cast<F>(static_cast<double>(r % 4096) / 16.0); }
        if (raw != raw || raw - raw != F {0} || raw == F {0})
        {
            continue;
        }
        const bool negsub {std::fabs(raw) < (std::numeric_limits<F>::min)() && raw < F {0}};
        const T v {raw};
        for (int prec {0}; prec <= maxprec; ++prec)
        {
            const auto x {boost::charconv::to_chars(a, a + sizeof(a), v, boost::charconv::chars_format::hex, prec)};
            const auto y {std::to_chars(b, b + sizeof(b), raw, std::chars_format::hex, prec)};
            if (x.ec != std::errc {} || y.ec != std::errc {})
            {
                continue;
            }
            ++total;
            const std::string sa {a, x.ptr};
            const std::string sb {b, y.ptr};
            if (sa == sb)
            {
                continue;
            }
            ++text_diff;
            const double va {parse_hex(sa)};
            const double vb {parse_hex(sb)};
            if (va != vb)
            {
                if (negsub)
                {
                    ++value_diff_negsub;
                    continue;
                }
                ++value_diff;
                if (value_diff <= 25)
                {
                    std::printf("VALUE DIFF %s %a prec %d: boost [%s] = %a, std [%s] = %a\n", name, static_cast<double>(raw), prec, sa.c_str(), va, sb.c_str(), vb);
                }
            }
        }
    }
    std::printf("%s: %ld calls, %ld text differences, value differences: %ld negative subnormal, %ld other\n", name, total, text_diff, value_diff_negsub, value_diff);
}

int main()
{
    std::mt19937_64 gen {20261213};
    run<f64, double>("f64", gen, 100000, 16);
    run<f32, float>("f32", gen, 100000, 9);
    return 0;
}
