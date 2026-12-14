// H3: precision near INT_MAX (and INT_MIN) in float to_chars: result and sanitizer reports.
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
    const double dv[] {1.5, 0.1, 1e300, 1e-300, 0.0, 123456.789, 0.6, 5e-324, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()};
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const char* fn[] {"general", "scientific", "fixed", "hex"};
    long checks {0};
    long odd {0};
    for (const auto d : dv)
    {
        for (int fi {0}; fi < 4; ++fi)
        {
            if (fi == 3 && d == 0.0) { continue; }
            for (int k {0}; k < 700; ++k)
            {
                for (const int prec : {INT_MAX - k, INT_MIN + k})
                {
                    for (const std::size_t bs : {std::size_t {0}, std::size_t {1}, std::size_t {8}, std::size_t {64}, std::size_t {700}})
                    {
                        char* block {static_cast<char*>(std::malloc(bs == 0 ? 1 : bs))};
                        char* first {bs == 0 ? block + 1 : block};
                        const f64 v {d};
                        const auto r {boost::charconv::to_chars(first, first + bs, v, fmts[fi], prec)};
                        ++checks;
                        const bool too_large {r.ec == std::errc::value_too_large && r.ptr == first + bs};
                        const bool ok_in {r.ec == std::errc {} && r.ptr >= first && r.ptr <= first + bs};
                        // a positive precision near INT_MAX can only fit for inf / nan / (general: trailing zeros removed?)
                        if (!(too_large || ok_in))
                        {
                            ++odd;
                            if (odd < 40)
                            {
                                std::printf("HIT: %g %s prec %d buf %zu: ec %d ptr-first %td\n", d, fn[fi], prec, bs, static_cast<int>(r.ec), r.ptr - first);
                            }
                        }
                        else if (ok_in && prec > 0 && k % 100 == 0 && bs == 700)
                        {
                            std::printf("note: %g %s prec %d buf %zu: ok, %td chars [%.*s]\n", d, fn[fi], prec, bs, r.ptr - first,
                                        static_cast<int>(r.ptr - first > 40 ? 40 : r.ptr - first), first);
                        }
                        std::free(block);
                    }
                }
            }
        }
    }
    std::printf("checks %ld, odd %ld\n", checks, odd);
    return 0;
}
