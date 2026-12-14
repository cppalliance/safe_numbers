// Probe: smallest buffer for which float to_chars succeeds, against the output length. Also std::to_chars as control.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

template <typename T, typename B, typename... A>
void minbuf(const char* what, const B raw, std::chars_format sf, const A... a)
{
    const T v {raw};
    char big[1024];
    const auto r {boost::charconv::to_chars(big, big + sizeof(big), v, a...)};
    const auto n {static_cast<std::size_t>(r.ptr - big)};
    std::size_t min_ok {0};
    std::size_t max_over {0};
    for (std::size_t size = 0; size <= 1000; ++size)
    {
        char buf[1024];
        std::memset(buf, '#', sizeof(buf));
        const auto r2 {boost::charconv::to_chars(buf, buf + size, v, a...)};
        std::size_t past {0};
        for (std::size_t i = 0; i < 20; ++i) { if (buf[size + i] != '#') { past = i + 1; } }
        if (past > max_over) { max_over = past; }
        if (r2.ec == std::errc {} && past == 0)
        {
            min_ok = size;
            break;
        }
    }
    // std control: exact fit
    char sb[1024];
    const auto s {std::to_chars(sb, sb + sizeof(sb), raw, sf)};
    const auto sn {static_cast<std::size_t>(s.ptr - sb)};
    const auto s2 {std::to_chars(sb, sb + sn, raw, sf)};
    std::printf("%-34s output \"%.*s\" (%zu chars): smallest buffer that succeeds in bounds = %zu; most bytes written past last = %zu; std::to_chars exact fit (%zu) %s\n",
                what, static_cast<int>(n), big, n, min_ok, max_over, sn, s2.ec == std::errc {} ? "ok" : "fails");
}

int main()
{
    for (double d : {1.0, 0.0, -0.0, 1.5, 0.1, 100.0, 123456.0, 3.14, 1e10, 1e22, 1e-7, 1.2345678912345679e+08, 4.5308530756116623e+105, 1.7976931348623157e308, 5e-324})
    {
        char name[64];
        std::snprintf(name, sizeof(name), "f64 %g general", d);
        minbuf<f64, double>(name, d, std::chars_format::general, chars_format::general);
        std::snprintf(name, sizeof(name), "f64 %g scientific", d);
        minbuf<f64, double>(name, d, std::chars_format::scientific, chars_format::scientific);
        std::snprintf(name, sizeof(name), "f64 %g fixed", d);
        minbuf<f64, double>(name, d, std::chars_format::fixed, chars_format::fixed);
        std::snprintf(name, sizeof(name), "f64 %g hex", d);
        minbuf<f64, double>(name, d, std::chars_format::hex, chars_format::hex);
    }
    for (float d : {1.0f, 0.0f, 1.5f, 0.1f, 3.14f, 1e10f, -2.7638008e+07f, 3.4028235e38f})
    {
        char name[64];
        std::snprintf(name, sizeof(name), "f32 %g general", static_cast<double>(d));
        minbuf<f32, float>(name, d, std::chars_format::general, chars_format::general);
        std::snprintf(name, sizeof(name), "f32 %g scientific", static_cast<double>(d));
        minbuf<f32, float>(name, d, std::chars_format::scientific, chars_format::scientific);
        std::snprintf(name, sizeof(name), "f32 %g fixed", static_cast<double>(d));
        minbuf<f32, float>(name, d, std::chars_format::fixed, chars_format::fixed);
        std::snprintf(name, sizeof(name), "f32 %g hex", static_cast<double>(d));
        minbuf<f32, float>(name, d, std::chars_format::hex, chars_format::hex);
    }
    return 0;
}
