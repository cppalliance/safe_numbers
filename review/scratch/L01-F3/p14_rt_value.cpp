// Side check (F1): to_chars without precision (general, fixed, scientific) must read back as the value
// (strtod / strtof as the independent reader; from_chars of the library as a second reader).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <random>
#include <string>

using namespace boost::safe_numbers;

template <typename T, typename F>
void run(const char* name, std::mt19937_64& gen, const long n)
{
    const boost::charconv::chars_format bf[] {boost::charconv::chars_format::general, boost::charconv::chars_format::scientific, boost::charconv::chars_format::fixed};
    const char* fn[] {"general", "scientific", "fixed"};
    static char a[2048];
    long wrong[3] {};
    long wrong_lib[3] {};
    long total {0};
    for (long i {0}; i < n; ++i)
    {
        F raw {};
        const auto r {gen()};
        if (sizeof(F) == 8)
        {
            auto bits {r};
            if (i % 8 == 0) { bits &= 0x800FFFFFFFFFFFFFULL; }
            std::memcpy(&raw, &bits, 8);
        }
        else
        {
            auto bits {static_cast<std::uint32_t>(r)};
            if (i % 8 == 0) { bits &= 0x807FFFFFU; }
            std::memcpy(&raw, &bits, 4);
        }
        if (i % 8 == 1) { raw = static_cast<F>(static_cast<double>(static_cast<std::int64_t>(r % 200000001) - 100000000) / 1000.0); }
        if (i % 8 == 2) { raw = static_cast<F>(std::ldexp(static_cast<double>(r % 1000), static_cast<int>((r >> 20) % 120))); }
        if (raw != raw || raw - raw != F {0})
        {
            continue;
        }
        const T v {raw};
        ++total;
        for (int fi {0}; fi < 3; ++fi)
        {
            const auto x {boost::charconv::to_chars(a, a + sizeof(a) - 1, v, bf[fi])};
            if (x.ec != std::errc {})
            {
                continue;
            }
            *x.ptr = '\0';
            const F back {sizeof(F) == 8 ? static_cast<F>(std::strtod(a, nullptr)) : static_cast<F>(std::strtof(a, nullptr))};
            if (back != raw || std::signbit(back) != std::signbit(raw))
            {
                if (++wrong[fi] <= 6)
                {
                    std::printf("WRONG %s %s value %a: text [%s] reads back as %a\n", name, fn[fi], static_cast<double>(raw), a, static_cast<double>(back));
                }
            }
            T lib {};
            const auto fr {boost::charconv::from_chars(a, x.ptr, lib, bf[fi])};
            if (fr.ec != std::errc {} || fr.ptr != x.ptr || static_cast<F>(lib) != raw)
            {
                if (++wrong_lib[fi] <= 6)
                {
                    std::printf("LIB RT %s %s value %a: text [%s] from_chars ec %d consumed %td value %a\n", name, fn[fi], static_cast<double>(raw), a,
                                static_cast<int>(fr.ec), fr.ptr - a, static_cast<double>(static_cast<F>(lib)));
                }
            }
        }
    }
    for (int fi {0}; fi < 3; ++fi)
    {
        std::printf("%s %s: %ld values, strtod mismatch %ld, library round trip mismatch %ld\n", name, fn[fi], total, wrong[fi], wrong_lib[fi]);
    }
}

int main()
{
    std::mt19937_64 gen {20261214};
    run<f64, double>("f64", gen, 600000);
    run<f32, float>("f32", gen, 600000);
    return 0;
}
