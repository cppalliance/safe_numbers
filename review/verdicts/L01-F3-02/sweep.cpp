// L01-F3-02 validator sweep: which values does to_chars(hex) misprint?
// Random bit patterns, half forced subnormal. Oracle: C strtod/strtof of "0x" + text gives the value back.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace
{

std::uint64_t state {0x9E3779B97F4A7C15ULL};

std::uint64_t next()
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

struct counts
{
    long neg_sub {0};
    long neg_sub_bad {0};
    long pos_sub {0};
    long pos_sub_bad {0};
    long normal {0};
    long normal_bad {0};
};

template <typename Safe, typename Real, typename Bits>
counts sweep(const long n, const Bits exp_mask, const Bits sign_mask)
{
    counts c {};
    for (long i {0}; i < n; ++i)
    {
        auto u {static_cast<Bits>(next())};
        if ((i & 1) != 0)
        {
            u = static_cast<Bits>(u & ~exp_mask);
        }
        Real d {};
        std::memcpy(&d, &u, sizeof(d));
        if (!std::isfinite(d) || d == 0)
        {
            continue;
        }

        char buf[64] {};
        const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), Safe {d}, chars_format::hex)};
        if (r.ec != std::errc {})
        {
            std::printf("setup problem: to_chars error\n");
            std::exit(2);
        }
        const std::string text {buf, r.ptr};
        const auto neg {text[0] == '-'};
        const auto c_text {(neg ? "-0x" : "0x") + text.substr(neg ? 1 : 0)};
        const auto back {sizeof(Real) == sizeof(float) ? static_cast<Real>(std::strtof(c_text.c_str(), nullptr))
                                                       : static_cast<Real>(std::strtod(c_text.c_str(), nullptr))};
        const auto bad {std::memcmp(&back, &d, sizeof(d)) != 0};

        const auto subnormal {(u & exp_mask) == 0};
        const auto negative {(u & sign_mask) != 0};
        if (subnormal && negative)
        {
            ++c.neg_sub;
            c.neg_sub_bad += bad ? 1 : 0;
        }
        else if (subnormal)
        {
            ++c.pos_sub;
            c.pos_sub_bad += bad ? 1 : 0;
        }
        else
        {
            ++c.normal;
            c.normal_bad += bad ? 1 : 0;
        }
    }
    return c;
}

void report(const char* name, const counts& c)
{
    std::printf("%s: negative subnormal %ld bad of %ld; positive subnormal %ld bad of %ld; normal %ld bad of %ld\n",
                name, c.neg_sub_bad, c.neg_sub, c.pos_sub_bad, c.pos_sub, c.normal_bad, c.normal);
}

} // namespace

int main()
{
    const auto c64 {sweep<f64, double, std::uint64_t>(400000, 0x7FF0000000000000ULL, 0x8000000000000000ULL)};
    const auto c32 {sweep<f32, float, std::uint32_t>(400000, 0x7F800000U, 0x80000000U)};
    report("f64", c64);
    report("f32", c32);
    return 0;
}
