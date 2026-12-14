// H3b: float to_chars, special and frontier values, every exact-size heap buffer 0..len+1.
// Masks L01-F2-03: hex zero; no-precision scientific/general 1 or 2 short.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <system_error>
#include <vector>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

static long checks {0};
static long bad {0};

template <typename T, typename F>
void sweep(const char* tn, const F raw)
{
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const char* fn[] {"general", "scientific", "fixed", "hex"};
    const int precs[] {-99, 0, 1, 2, 5, 6, 16, 17, 18, 20, 50, 100, 350, 767, 800, 1100, -1};
    static char big[16384];
    const T v {raw};
    for (int fi {0}; fi < 4; ++fi)
    {
        for (const int prec : precs)
        {
            const bool with {prec != -99};
            if (fmts[fi] == chars_format::hex && raw == F {0})
            {
                continue;
            }
            const auto full {with ? boost::charconv::to_chars(big, big + sizeof(big), v, fmts[fi], prec)
                                  : boost::charconv::to_chars(big, big + sizeof(big), v, fmts[fi])};
            if (full.ec != std::errc {})
            {
                std::printf("NOTE: %s %a %s prec %d: big buffer gives ec %d\n", tn, static_cast<double>(raw), fn[fi], prec, static_cast<int>(full.ec));
                continue;
            }
            const auto len {static_cast<std::size_t>(full.ptr - big)};
            for (std::size_t bs {0}; bs <= len + 1; ++bs)
            {
                if (!with && (fi == 0 || fi == 1) && bs < len && bs + 2 >= len)
                {
                    continue;
                }
                char* block {static_cast<char*>(std::malloc(bs == 0 ? 1 : bs))};
                char* first {bs == 0 ? block + 1 : block};
                char* last {first + bs};
                const auto r {with ? boost::charconv::to_chars(first, last, v, fmts[fi], prec) : boost::charconv::to_chars(first, last, v, fmts[fi])};
                ++checks;
                std::string why {};
                if (r.ec == std::errc {})
                {
                    if (r.ptr < first || r.ptr > last)
                    {
                        why = "ok with ptr outside";
                    }
                    else if (static_cast<std::size_t>(r.ptr - first) != len || std::memcmp(first, big, len) != 0)
                    {
                        why = "ok with other text";
                    }
                }
                else if (r.ec != std::errc::value_too_large || r.ptr != last)
                {
                    why = "bad failure result";
                }
                else if (bs >= len && with)
                {
                    why = "too_large although it fits (with precision)";
                }
                if (!why.empty())
                {
                    ++bad;
                    if (bad < 60)
                    {
                        std::printf("HIT: %s bits-as-double %a %s prec %d len %zu buf %zu: %s (ptr-first %td) text [%.*s]\n", tn, static_cast<double>(raw), fn[fi], prec, len, bs,
                                    why.c_str(), r.ptr - first, static_cast<int>(len > 60 ? 60 : len), big);
                    }
                }
                std::free(block);
            }
        }
    }
}

int main()
{
    std::vector<double> dv {0.0, -0.0, 1.0, -1.0, 0.5, 0.6, 0.95, 9.5, 9.999, 99.99999, 0.05, 0.049999, 1e21, 1e22, 1e-7, 1e-5, 123456789.125,
                            std::numeric_limits<double>::max(), std::numeric_limits<double>::min(), std::numeric_limits<double>::denorm_min(),
                            -std::numeric_limits<double>::max(), 5e-324, 2.5, 3.5, 0.125, 1e15, 1e16, 1e17, 999999999999999.9, 0.1, 1.0 / 3.0,
                            std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(),
                            std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::quiet_NaN(),
                            std::numeric_limits<double>::signaling_NaN(), -std::numeric_limits<double>::signaling_NaN(), 9.9999999999999999e22, 1.7976931348623157e308, 4.9406564584124654e-324, 2.2250738585072009e-308};
    for (const auto d : dv)
    {
        sweep<f64, double>("f64", d);
    }
    std::vector<float> fv {0.0f, -0.0f, 1.0f, -1.0f, 0.5f, 0.6f, 0.95f, 9.5f, 9.999f, 0.05f, 1e21f, 1e-7f, 16777216.0f, std::numeric_limits<float>::max(),
                           std::numeric_limits<float>::min(), std::numeric_limits<float>::denorm_min(), 0.1f, 1.0f / 3.0f, 1e10f, 99999.99f,
                           std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN(),
                           -std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::signaling_NaN(), -std::numeric_limits<float>::signaling_NaN()};
    for (const auto f : fv)
    {
        sweep<f32, float>("f32", f);
    }
    std::printf("checks %ld, hits %ld\n", checks, bad);
    return 0;
}
