// L01-F3-03 check: do hex and general share the overflow? Small exact-size heap buffers.
// general clamps the precision, so a short text is right there; hex must give value_too_large.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <system_error>

int main()
{
    using boost::charconv::chars_format;
    using boost::safe_numbers::f64;
    const double values[] {1.5, -1.5, 0.5, 4.9e-324, 1.7976931348623157e308, 0.1};
    const std::size_t sizes[] {1, 8, 24, 64, 400, 1024};
    long long calls {0};
    long long hex_bad {0};
    long long general_bad {0};
    for (const auto size : sizes)
    {
        char* const buf {static_cast<char*>(std::malloc(size))};
        if (buf == nullptr)
        {
            return 2;
        }
        for (int k {0}; k <= 40; ++k)
        {
            for (const auto d : values)
            {
                const auto h {boost::charconv::to_chars(buf, buf + size, f64 {d}, chars_format::hex, INT_MAX - k)};
                const auto g {boost::charconv::to_chars(buf, buf + size, f64 {d}, chars_format::general, INT_MAX - k)};
                calls += 2;
                if (h.ec != std::errc::value_too_large || h.ptr != buf + size)
                {
                    ++hex_bad;
                }
                if (g.ptr < buf || g.ptr > buf + size || (g.ec != std::errc {} && g.ec != std::errc::value_too_large))
                {
                    ++general_bad;
                }
            }
        }
        std::free(buf);
    }
    std::printf("calls=%lld hex_bad=%lld general_bad=%lld\n", calls, hex_bad, general_bad);
    return (hex_bad != 0 || general_bad != 0) ? 1 : 0;
}
