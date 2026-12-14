// L01-F2-03 validator: independent oracle, no Boost at all.
// std::to_chars on the underlying type gives the text length and the too-small-buffer behavior
// that the contract (C.CHARCONV.TO.1 via C.CHARCONV.FLOAT.1) describes.

#include <charconv>
#include <cstdio>
#include <cstring>
#include <string>
#include <system_error>

namespace {

template <typename T>
void probe(const char* what, const T v, const std::chars_format fmt, const int size)
{
    char big[64];
    const auto full {std::to_chars(big, big + sizeof(big), v, fmt)};
    const std::string text {big, static_cast<std::size_t>(full.ptr - big)};

    char buf[64];
    std::memset(buf, '#', sizeof(buf));
    const auto r {std::to_chars(buf, buf + size, v, fmt)};

    auto past {0};
    for (auto i {size}; i < 64; ++i)
    {
        if (buf[i] != '#')
        {
            past = i - size + 1;
        }
    }

    std::printf("%s: text \"%s\" (%zu chars); into %d bytes: ec=%s ptr=first+%d bytes_past_last=%d\n",
                what, text.c_str(), text.size(), size,
                r.ec == std::errc {} ? "success" : r.ec == std::errc::value_too_large ? "value_too_large" : "other",
                static_cast<int>(r.ptr - buf), past);
}

} // namespace

int main()
{
    probe("double 0.0 hex", 0.0, std::chars_format::hex, 1);
    probe("float 0.0 hex", 0.0F, std::chars_format::hex, 3);
    probe("double 0.1 + 0.2 scientific", 0.1 + 0.2, std::chars_format::scientific, 21);
    probe("double 4.5308530756116623e+105 general", 4.5308530756116623e+105, std::chars_format::general, 22);
    probe("float -2.7638008e+07 scientific", -2.7638008e+07F, std::chars_format::scientific, 13);
    probe("double 1.2345678912345679e+08 scientific", 1.2345678912345679e+08, std::chars_format::scientific, 21);
    return 0;
}
