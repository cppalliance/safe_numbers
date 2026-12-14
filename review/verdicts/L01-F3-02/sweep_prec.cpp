// L01-F3-02 validator sweep for the precision overload.
// Oracle: sign symmetry. to_chars(-x, hex, p) must be "-" followed by to_chars(x, hex, p).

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

std::uint64_t state {0xD1B54A32D192ED03ULL};

std::uint64_t next()
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

template <typename Safe, typename Real>
std::string text(const Real d, const int precision)
{
    char buf[96] {};
    const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), Safe {d}, chars_format::hex, precision)};
    if (r.ec != std::errc {})
    {
        std::printf("setup problem: to_chars error\n");
        std::exit(2);
    }
    return std::string {buf, r.ptr};
}

template <typename Safe, typename Real, typename Bits>
void sweep(const char* name, const long n, const Bits exp_mask, const Bits sign_mask, const int max_precision)
{
    long sub_calls {0};
    long sub_bad {0};
    long normal_calls {0};
    long normal_bad {0};
    for (long i {0}; i < n; ++i)
    {
        auto u {static_cast<Bits>(next())};
        u = static_cast<Bits>(u & ~sign_mask);
        if ((i & 1) != 0)
        {
            u = static_cast<Bits>(u & ~exp_mask);
        }
        Real x {};
        std::memcpy(&x, &u, sizeof(x));
        if (!std::isfinite(x) || x == 0)
        {
            continue;
        }
        const auto subnormal {(u & exp_mask) == 0};
        for (int p {0}; p <= max_precision; ++p)
        {
            const auto bad {text<Safe, Real>(-x, p) != "-" + text<Safe, Real>(x, p)};
            if (subnormal)
            {
                ++sub_calls;
                sub_bad += bad ? 1 : 0;
            }
            else
            {
                ++normal_calls;
                normal_bad += bad ? 1 : 0;
            }
        }
    }
    std::printf("%s: subnormal magnitude %ld asymmetric of %ld calls; normal magnitude %ld asymmetric of %ld calls\n",
                name, sub_bad, sub_calls, normal_bad, normal_calls);
}

} // namespace

int main()
{
    sweep<f64, double, std::uint64_t>("f64 precision 0..16", 100000, 0x7FF0000000000000ULL, 0x8000000000000000ULL, 16);
    sweep<f32, float, std::uint32_t>("f32 precision 0..9", 100000, 0x7F800000U, 0x80000000U, 9);
    return 0;
}
