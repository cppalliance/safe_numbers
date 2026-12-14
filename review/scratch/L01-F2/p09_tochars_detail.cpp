// Probe: detail of float to_chars with tight buffers. Heap buffer of exactly the given size so ASan sees any overrun.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <memory>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

template <typename T, typename... A>
void show(const char* what, const T v, const A... a)
{
    char big[512];
    const auto r {boost::charconv::to_chars(big, big + sizeof(big), v, a...)};
    const auto n {static_cast<std::size_t>(r.ptr - big)};
    std::printf("%s: full output \"%.*s\" (%zu chars)\n", what, static_cast<int>(n), big, n);
    for (std::size_t size = n + 3; size + 6 > n && size <= n + 3; --size)
    {
        // guarded region: size bytes for to_chars, then 16 canary bytes
        std::unique_ptr<char[]> buf {new char[size + 16]};
        std::memset(buf.get(), '#', size + 16);
        const auto r2 {boost::charconv::to_chars(buf.get(), buf.get() + size, v, a...)};
        std::size_t past {0};
        for (std::size_t i = 0; i < 16; ++i) { if (buf[size + i] != '#') { past = i + 1; } }
        std::printf("    buffer %2zu: ec=%-16s ptr=first+%td  bytes written past last: %zu  content \"%.*s\"\n", size,
                    r2.ec == std::errc {} ? "ok" : r2.ec == std::errc::value_too_large ? "value_too_large" : "other", r2.ptr - buf.get(), past,
                    static_cast<int>(size + past), buf.get());
        if (size == 0) { break; }
    }
}

int main()
{
    show("f64 1.0 general", f64 {1.0});
    show("f64 1.5 general", f64 {1.5});
    show("f64 0.0 fixed", f64 {0.0}, chars_format::fixed);
    show("f64 1.0 scientific", f64 {1.0}, chars_format::scientific);
    show("f64 1.2345678912345679e+08 scientific", f64 {1.2345678912345679e+08}, chars_format::scientific);
    show("f64 4.5308530756116623e+105 general", f64 {4.5308530756116623e+105});
    show("f64 0.0 hex", f64 {0.0}, chars_format::hex);
    show("f64 1.0 hex", f64 {1.0}, chars_format::hex);
    show("f32 0.0 hex", f32 {0.0f}, chars_format::hex);
    show("f32 0.0 hex prec 5", f32 {0.0f}, chars_format::hex, 5);
    show("f32 1.5 hex prec 5", f32 {1.5f}, chars_format::hex, 5);
    show("f64 1.5 hex prec 5", f64 {1.5}, chars_format::hex, 5);
    show("f32 -2.7638008e+07 scientific", f32 {-2.7638008e+07f}, chars_format::scientific);
    show("f32 1.11476983e+15 general", f32 {1.11476983e+15f});
    show("f64 3.14 fixed prec 2", f64 {3.14}, chars_format::fixed, 2);
    show("f64 3.14 scientific prec 2", f64 {3.14}, chars_format::scientific, 2);
    show("f64 3.14 general prec 3", f64 {3.14}, chars_format::general, 3);
    return 0;
}
