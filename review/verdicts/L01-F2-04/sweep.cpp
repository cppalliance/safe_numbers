// L01-F2-04 validator scope check. The expected text comes from std::to_chars on the bare
// value (independent of Boost.Charconv). Only values where the library's text in a large
// buffer equals the std text are counted, so the output length is confirmed independently.
// Prints rejection counts for an exact-fit buffer; always exits 0.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <system_error>
#include <vector>

namespace {

using boost::safe_numbers::f32;
using boost::safe_numbers::f64;

struct tally
{
    long compared {0};
    long text_differs {0};
    long exact_rejected {0};
    long exact_wrong {0};
    std::size_t worst_gap {0};
};

// Converts a boost chars_format to the std one
auto to_std(const boost::charconv::chars_format fmt) -> std::chars_format
{
    switch (fmt)
    {
        case boost::charconv::chars_format::scientific: return std::chars_format::scientific;
        case boost::charconv::chars_format::fixed: return std::chars_format::fixed;
        case boost::charconv::chars_format::hex: return std::chars_format::hex;
        default: return std::chars_format::general;
    }
}

template <typename Safe, typename Basis>
void one(tally& t, const Basis v, const boost::charconv::chars_format fmt, const int precision)
{
    char ref[2048];
    const auto s {precision < 0 ? std::to_chars(ref, ref + sizeof(ref), v, to_std(fmt))
                                : std::to_chars(ref, ref + sizeof(ref), v, to_std(fmt), precision)};
    if (s.ec != std::errc {})
    {
        return;
    }
    const std::string expected {ref, s.ptr};

    char big[2048];
    const auto b {precision < 0 ? boost::charconv::to_chars(big, big + sizeof(big), Safe {v}, fmt)
                                : boost::charconv::to_chars(big, big + sizeof(big), Safe {v}, fmt, precision)};
    ++t.compared;
    if (b.ec != std::errc {} || std::string {big, b.ptr} != expected)
    {
        ++t.text_differs;
        return;
    }

    const auto n {expected.size()};
    std::vector<char> fit(n + 64, '#');
    const auto r {precision < 0 ? boost::charconv::to_chars(fit.data(), fit.data() + n, Safe {v}, fmt)
                                : boost::charconv::to_chars(fit.data(), fit.data() + n, Safe {v}, fmt, precision)};
    if (r.ec == std::errc::value_too_large)
    {
        ++t.exact_rejected;
        // Smallest accepted size, to report the largest gap
        for (std::size_t size {n + 1}; size <= n + 60; ++size)
        {
            std::vector<char> buf(size + 64, '#');
            const auto r2 {precision < 0 ? boost::charconv::to_chars(buf.data(), buf.data() + size, Safe {v}, fmt)
                                         : boost::charconv::to_chars(buf.data(), buf.data() + size, Safe {v}, fmt, precision)};
            if (r2.ec == std::errc {})
            {
                if (size - n > t.worst_gap)
                {
                    t.worst_gap = size - n;
                }
                break;
            }
        }
    }
    else if (r.ec != std::errc {} || r.ptr != fit.data() + n || std::string {fit.data(), n} != expected)
    {
        ++t.exact_wrong;
    }
}

template <typename Safe, typename Basis, typename Bits>
void sweep(const char* name)
{
    std::vector<Basis> values {};
    for (int i {0}; i <= 200; ++i)
    {
        values.push_back(static_cast<Basis>(i));
        values.push_back(static_cast<Basis>(i) / static_cast<Basis>(8));
        values.push_back(-static_cast<Basis>(i) / static_cast<Basis>(4));
    }
    for (int e {-30}; e <= 30; ++e)
    {
        Basis p {1};
        for (int k {0}; k < (e < 0 ? -e : e); ++k)
        {
            p = e < 0 ? p / static_cast<Basis>(10) : p * static_cast<Basis>(10);
        }
        values.push_back(p);
    }

    std::mt19937_64 rng {12345};
    for (int i {0}; i < 3000; ++i)
    {
        const auto bits {static_cast<Bits>(rng())};
        Basis v {};
        std::memcpy(&v, &bits, sizeof(v));
        if (v == v && v - v == static_cast<Basis>(0))
        {
            values.push_back(v);
        }
    }

    const boost::charconv::chars_format formats[] {boost::charconv::chars_format::general,
                                                   boost::charconv::chars_format::fixed,
                                                   boost::charconv::chars_format::scientific,
                                                   boost::charconv::chars_format::hex};
    const char* format_names[] {"general", "fixed", "scientific", "hex"};

    for (int f {0}; f < 4; ++f)
    {
        tally none {};
        tally with {};
        for (const auto v : values)
        {
            one<Safe, Basis>(none, v, formats[f], -1);
            for (const int precision : {0, 1, 3, 6, 9, 17})
            {
                one<Safe, Basis>(with, v, formats[f], precision);
            }
        }
        std::printf("%s %-10s no precision:   compared %ld, text differs from std %ld, exact-fit rejected %ld, exact-fit wrong %ld, largest extra bytes needed %zu\n",
                    name, format_names[f], none.compared, none.text_differs, none.exact_rejected, none.exact_wrong, none.worst_gap);
        std::printf("%s %-10s with precision: compared %ld, text differs from std %ld, exact-fit rejected %ld, exact-fit wrong %ld\n",
                    name, format_names[f], with.compared, with.text_differs, with.exact_rejected, with.exact_wrong);
    }
}

} // namespace

int main()
{
    sweep<f64, double, std::uint64_t>("f64");
    sweep<f32, float, std::uint32_t>("f32");
    return 0;
}
