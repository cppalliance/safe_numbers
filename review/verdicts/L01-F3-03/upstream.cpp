// L01-F3-03 check: is the wrapper's result the same as bare Boost.Charconv on the double?
// Prints both results for the failing call. Returns 0 when they agree (the defect is upstream).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>

int main()
{
    using boost::charconv::chars_format;
    const std::size_t cap {2147487744U};
    char* const b1 {static_cast<char*>(std::malloc(cap))};
    char* const b2 {static_cast<char*>(std::malloc(cap))};
    if (b1 == nullptr || b2 == nullptr)
    {
        std::printf("setup problem: no memory\n");
        return 2;
    }

    int differ {0};
    const chars_format fmts[] {chars_format::scientific, chars_format::fixed};
    const int precs[] {INT_MAX, INT_MAX - 5};
    for (const auto fmt : fmts)
    {
        for (const auto p : precs)
        {
            const auto w {boost::charconv::to_chars(b1, b1 + cap, boost::safe_numbers::f64 {1.5}, fmt, p)};
            const auto u {boost::charconv::to_chars(b2, b2 + cap, 1.5, fmt, p)};
            const auto wl {static_cast<long long>(w.ptr - b1)};
            const auto ul {static_cast<long long>(u.ptr - b2)};
            std::printf("fmt=%d prec=%d wrapper: ec=%d len=%lld  bare double: ec=%d len=%lld\n",
                        static_cast<int>(fmt), p, static_cast<int>(w.ec), wl, static_cast<int>(u.ec), ul);
            if (w.ec != u.ec || wl != ul)
            {
                ++differ;
            }
            else if (w.ec == std::errc {} && std::memcmp(b1, b2, static_cast<std::size_t>(wl)) != 0)
            {
                ++differ;
            }
        }
    }

    std::free(b1);
    std::free(b2);
    std::printf("differ=%d\n", differ);
    return differ != 0 ? 1 : 0;
}
