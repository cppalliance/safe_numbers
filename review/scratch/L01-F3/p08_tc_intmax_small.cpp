// H3e: precision near INT_MAX with small buffers: which calls return ok, and with what text?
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
    const double dv[] {1.5, 0.1, 1e300, 1e-300, 123456.789, 0.6, 5e-324, 0.0};
    const chars_format fmts[] {chars_format::scientific, chars_format::fixed};
    const char* fn[] {"scientific", "fixed"};
    for (const auto d : dv)
    {
        for (int fi {0}; fi < 2; ++fi)
        {
            for (int k {0}; k < 400; ++k)
            {
                const int prec {INT_MAX - k};
                for (const std::size_t bs : {std::size_t {0}, std::size_t {1}, std::size_t {6}, std::size_t {7}, std::size_t {8}, std::size_t {64}, std::size_t {700}})
                {
                    char* block {static_cast<char*>(std::malloc(bs + 64))};
                    std::memset(block, '#', bs + 64);
                    char* first {block + 32};
                    const f64 v {d};
                    const auto r {boost::charconv::to_chars(first, first + bs, v, fmts[fi], prec)};
                    if (r.ec == std::errc {})
                    {
                        std::printf("OK: %g %s prec INT_MAX-%d buf %zu: ptr-first %td text [%.*s]\n", d, fn[fi], k, bs, r.ptr - first,
                                    static_cast<int>(r.ptr - first > 0 && r.ptr - first < 60 ? r.ptr - first : 0), first);
                    }
                    std::free(block);
                }
            }
        }
    }
    std::printf("done\n");
    return 0;
}
