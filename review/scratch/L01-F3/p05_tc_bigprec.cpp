// H3c: float to_chars with large precisions and heap buffers of exactly len, len - 1, len / 2 bytes (ASan).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

int main()
{
    const double dv[] {1.0, 0.1, 1.0 / 3.0, std::numeric_limits<double>::max(), std::numeric_limits<double>::denorm_min(), 123456.789, 0.0, -0.0, 9.5e22,
                       std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()};
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const char* fn[] {"general", "scientific", "fixed", "hex"};
    const int precs[] {1000, 5000, 20000, 100000, 1000000, 3000000};
    const std::size_t cap {4u * 1024u * 1024u};
    char* big {static_cast<char*>(std::malloc(cap))};
    long checks {0};
    for (const auto d : dv)
    {
        for (int fi {0}; fi < 4; ++fi)
        {
            for (const int prec : precs)
            {
                if (fi == 3 && d == 0.0)
                {
                    continue;
                }
                const f64 v {d};
                const auto full {boost::charconv::to_chars(big, big + cap, v, fmts[fi], prec)};
                if (full.ec != std::errc {})
                {
                    std::printf("NOTE: %a %s prec %d: 4 MiB buffer gives ec %d\n", d, fn[fi], prec, static_cast<int>(full.ec));
                    continue;
                }
                const auto len {static_cast<std::size_t>(full.ptr - big)};
                const std::size_t sizes[] {len, len - 1, len / 2, len + 1, len > 20 ? len - 20 : 0, 1, 0};
                for (const auto bs : sizes)
                {
                    char* block {static_cast<char*>(std::malloc(bs == 0 ? 1 : bs))};
                    char* first {bs == 0 ? block + 1 : block};
                    const auto r {boost::charconv::to_chars(first, first + bs, v, fmts[fi], prec)};
                    ++checks;
                    if (r.ec == std::errc {})
                    {
                        if (bs < len || r.ptr != first + len || std::memcmp(first, big, len) != 0)
                        {
                            std::printf("HIT: %a %s prec %d len %zu buf %zu: ok, ptr-first %td\n", d, fn[fi], prec, len, bs, r.ptr - first);
                        }
                    }
                    else if (bs >= len || r.ptr != first + bs)
                    {
                        std::printf("HIT: %a %s prec %d len %zu buf %zu: ec %d, ptr-first %td\n", d, fn[fi], prec, len, bs, static_cast<int>(r.ec), r.ptr - first);
                    }
                    std::free(block);
                }
            }
        }
    }
    std::printf("checks %ld\n", checks);
    std::free(big);
    return 0;
}
