// Side check (F1): float to_chars text against std::to_chars (libstdc++), big buffers.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

using namespace boost::safe_numbers;

template <typename T, typename F>
long run(const char* name, std::mt19937_64& gen, const long n)
{
    const boost::charconv::chars_format bf[] {boost::charconv::chars_format::general, boost::charconv::chars_format::scientific,
                                              boost::charconv::chars_format::fixed, boost::charconv::chars_format::hex};
    const std::chars_format sf[] {std::chars_format::general, std::chars_format::scientific, std::chars_format::fixed, std::chars_format::hex};
    const char* fn[] {"general", "scientific", "fixed", "hex"};
    static char a[4096];
    static char b[4096];
    long diffs {0};
    long counts[4][2] {};
    for (long i {0}; i < n; ++i)
    {
        F raw {};
        const auto r {gen()};
        if (i % 4 == 0)
        {
            raw = static_cast<F>(static_cast<double>(static_cast<std::int64_t>(r % 2000001) - 1000000) / 1000.0);
        }
        else if (i % 4 == 1)
        {
            raw = static_cast<F>(static_cast<double>(r % 100000) * 0.5);
        }
        else
        {
            if (sizeof(F) == 8) { std::memcpy(&raw, &r, 8); } else { const auto r32 {static_cast<std::uint32_t>(r)}; std::memcpy(&raw, &r32, 4); }
        }
        if (raw != raw || raw - raw != F {0})
        {
            continue;
        }
        const T v {raw};
        for (int fi {0}; fi < 4; ++fi)
        {
            for (int prec {-1}; prec <= 30; ++prec)
            {
                const auto x {prec < 0 ? boost::charconv::to_chars(a, a + sizeof(a), v, bf[fi]) : boost::charconv::to_chars(a, a + sizeof(a), v, bf[fi], prec)};
                const auto y {prec < 0 ? std::to_chars(b, b + sizeof(b), raw, sf[fi]) : std::to_chars(b, b + sizeof(b), raw, sf[fi], prec)};
                if (x.ec != std::errc {} || y.ec != std::errc {})
                {
                    continue;
                }
                const std::string sa {a, x.ptr};
                const std::string sb {b, y.ptr};
                if (sa != sb)
                {
                    ++diffs;
                    ++counts[fi][prec < 0 ? 0 : 1];
                    if (counts[fi][prec < 0 ? 0 : 1] <= 6)
                    {
                        std::printf("DIFF %s %a %s prec %d: boost [%s] std [%s]\n", name, static_cast<double>(raw), fn[fi], prec, sa.c_str(), sb.c_str());
                    }
                }
            }
        }
    }
    for (int fi {0}; fi < 4; ++fi)
    {
        std::printf("%s %s: diffs without precision %ld, with precision %ld\n", name, fn[fi], counts[fi][0], counts[fi][1]);
    }
    return diffs;
}

int main()
{
    std::mt19937_64 gen {20261212};
    run<f64, double>("f64", gen, 40000);
    run<f32, float>("f32", gen, 40000);
    return 0;
}
