// L01-F3-03 check: with buffers a user can plausibly have, is every result in contract?
// Exact-size heap buffers, so an instrumented Boost.Charconv (clang-asan) reports any overrun.
// Each call must give value_too_large with ptr == last: every text here needs over 2^31 - 400 characters.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <system_error>

int main()
{
    using boost::charconv::chars_format;
    using boost::safe_numbers::f32;
    using boost::safe_numbers::f64;

    const double values[] {1.5, -1.5, 0.0, 0.5, 9.5, 9.999999999999999e22, 1e-5, 4.9e-324, 2.2250738585072014e-308,
                           1.7976931348623157e308, -1.7976931348623157e308, 123456789.125, 0.1, 1e100, 1e-100};
    const chars_format fmts[] {chars_format::scientific, chars_format::fixed};
    const std::size_t sizes[] {1, 2, 3, 4, 5, 6, 7, 8, 16, 17, 24, 25, 31, 32, 33, 64, 128, 310, 311, 312, 320, 400, 512, 768, 1024, 4096};

    long long calls {0};
    long long bad {0};
    for (const auto size : sizes)
    {
        char* const buf {static_cast<char*>(std::malloc(size))};
        if (buf == nullptr)
        {
            return 2;
        }
        for (const auto fmt : fmts)
        {
            for (int k {0}; k <= 400; ++k)
            {
                const int p {INT_MAX - k};
                for (const auto d : values)
                {
                    const auto r {boost::charconv::to_chars(buf, buf + size, f64 {d}, fmt, p)};
                    ++calls;
                    if (r.ec != std::errc::value_too_large || r.ptr != buf + size)
                    {
                        if (bad < 10)
                        {
                            std::printf("VIOLATION: f64 %g fmt=%d prec=INT_MAX-%d size=%zu: ec=%d len=%lld\n", d, static_cast<int>(fmt), k, size,
                                        static_cast<int>(r.ec), static_cast<long long>(r.ptr - buf));
                        }
                        ++bad;
                    }
                    // Range test on the double first: an out-of-range double to float conversion is undefined.
                    constexpr double fmax {static_cast<double>((std::numeric_limits<float>::max)())};
                    if (d <= fmax && d >= -fmax)
                    {
                        const auto fv {static_cast<float>(d)};
                        const auto rf {boost::charconv::to_chars(buf, buf + size, f32 {fv}, fmt, p)};
                        ++calls;
                        if (rf.ec != std::errc::value_too_large || rf.ptr != buf + size)
                        {
                            if (bad < 10)
                            {
                                std::printf("VIOLATION: f32 %g fmt=%d prec=INT_MAX-%d size=%zu: ec=%d len=%lld\n", static_cast<double>(fv),
                                            static_cast<int>(fmt), k, size, static_cast<int>(rf.ec), static_cast<long long>(rf.ptr - buf));
                            }
                            ++bad;
                        }
                    }
                }
            }
        }
        std::free(buf);
    }

    std::printf("calls=%lld bad=%lld\n", calls, bad);
    return bad != 0 ? 1 : 0;
}
