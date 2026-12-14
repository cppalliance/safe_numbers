// Side check (F1): does the hex text written by to_chars denote the value? (strtod of "0x" + text)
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
void run(const char* name, std::mt19937_64& gen, const long n)
{
    static char a[512];
    long wrong {0};
    long wrong_neg_sub {0};
    long wrong_other {0};
    long total {0};
    for (long i {0}; i < n; ++i)
    {
        F raw {};
        const auto r {gen()};
        if (sizeof(F) == 8)
        {
            auto bits {r};
            if (i % 2 == 0) { bits &= 0x800FFFFFFFFFFFFFULL; }           // subnormal or zero
            if (i % 8 == 1) { bits = (bits & 0x8000000000000000ULL) | 0x0010000000000000ULL | (r & 0xF); } // just above min normal
            std::memcpy(&raw, &bits, 8);
        }
        else
        {
            auto bits {static_cast<std::uint32_t>(r)};
            if (i % 2 == 0) { bits &= 0x807FFFFFU; }
            if (i % 8 == 1) { bits = (bits & 0x80000000U) | 0x00800000U | (static_cast<std::uint32_t>(r >> 40) & 0xF); }
            std::memcpy(&raw, &bits, 4);
        }
        if (raw != raw || raw - raw != F {0})
        {
            continue;
        }
        const T v {raw};
        const auto x {boost::charconv::to_chars(a, a + sizeof(a), v, boost::charconv::chars_format::hex)};
        if (x.ec != std::errc {})
        {
            continue;
        }
        ++total;
        const std::string sa {a, x.ptr};
        const double back {parse_hex(sa)};
        if (back != static_cast<double>(raw) || std::signbit(back) != std::signbit(raw))
        {
            ++wrong;
            const bool sub {std::fabs(raw) < (std::numeric_limits<F>::min)() && raw != F {0}};
            if (sub && raw < F {0}) { ++wrong_neg_sub; } else { ++wrong_other; }
            if (wrong <= 8 || (!(sub && raw < F {0}) && wrong_other <= 8))
            {
                std::printf("WRONG %s value %a: to_chars hex [%s] denotes %a\n", name, static_cast<double>(raw), sa.c_str(), back);
            }
        }
    }
    std::printf("%s: %ld values, %ld wrong (%ld negative subnormal, %ld other)\n", name, total, wrong, wrong_neg_sub, wrong_other);
}

int main()
{
    std::mt19937_64 gen {20261212};
    run<f64, double>("f64", gen, 400000);
    run<f32, float>("f32", gen, 400000);
    return 0;
}
