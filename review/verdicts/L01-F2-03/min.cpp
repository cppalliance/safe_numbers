// L01-F2-03 validator minimization (no harness headers).
// Every call below passes a buffer shorter than the text, so the documented result is
// ec == value_too_large, ptr == last, and no byte at or after `last` changed.
// Default mode: the buffer is the front of a 64 byte array of '#', so nothing here is UB.
// Mode "heap": one call on a heap block of exactly 21 bytes, for AddressSanitizer.
// Exit 0: contract holds; 1: violated.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <memory>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace {

int violations {0};

// `text_len` is the literal length of the full text; `size` < `text_len` always
template <typename T, typename... A>
void too_small(const char* what, const int text_len, const int size, const bool counted, const T v, const A... a)
{
    char buf[64];
    std::memset(buf, '#', sizeof(buf));
    char* const last {buf + size};

    const auto r {boost::charconv::to_chars(buf, last, v, a...)};

    auto past {0};
    for (auto i {size}; i < 64; ++i)
    {
        if (buf[i] != '#')
        {
            past = i - size + 1;
        }
    }

    const bool ok {r.ec == std::errc::value_too_large && r.ptr == last && past == 0};
    if (!ok && counted)
    {
        ++violations;
    }

    std::printf("%s %s: %d chars into %d bytes: ec=%s ptr=first+%d bytes_past_last=%d\n",
                ok ? "ok:       " : counted ? "VIOLATION:" : "upstream: ", what, text_len, size,
                r.ec == std::errc {} ? "success" : r.ec == std::errc::value_too_large ? "value_too_large" : "other",
                static_cast<int>(r.ptr - buf), past);
}

} // namespace

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "heap") == 0)
    {
        // "3.0000000000000004e-01" is 22 chars; the block is 21
        const std::unique_ptr<char[]> block {new char[21]};
        const auto r {boost::charconv::to_chars(block.get(), block.get() + 21, f64 {0.1} + f64 {0.2}, chars_format::scientific)};
        std::printf("heap: ec=%s ptr=first+%d\n", r.ec == std::errc {} ? "success" : "error", static_cast<int>(r.ptr - block.get()));
        return 0;
    }

    // Controls that must print "ok"
    too_small("u64 18446744073709551615, base 10", 20, 19, true, u64 {UINT64_C(18446744073709551615)});
    too_small("f64 3.14, fixed, precision 2 (3.14)", 4, 3, true, f64 {3.14}, chars_format::fixed, 2);
    too_small("f64 0.1 + 0.2, scientific (3.0000000000000004e-01)", 22, 20, true, f64 {0.1} + f64 {0.2}, chars_format::scientific);

    // Hex zero: "0p+0"
    too_small("f64 0.0, hex (0p+0)", 4, 1, true, f64 {0.0}, chars_format::hex);
    too_small("f32 0.0, hex (0p+0)", 4, 3, true, f32 {0.0F}, chars_format::hex);

    // Shortest scientific, 17 digits: "3.0000000000000004e-01"
    too_small("f64 0.1 + 0.2, scientific (3.0000000000000004e-01)", 22, 21, true, f64 {0.1} + f64 {0.2}, chars_format::scientific);

    // Shortest general with a three digit exponent: "4.5308530756116623e+105"
    too_small("f64 4.5308530756116623e+105, general", 23, 22, true, f64 {4.5308530756116623e+105});

    // Shortest scientific, float: "-2.7638008e+07"
    too_small("f32 -2.7638008e+07, scientific", 14, 13, true, f32 {-2.7638008e+07F}, chars_format::scientific);

    // Same calls on the bare underlying type: shows where the defect lives (not counted)
    too_small("double 0.0, hex (0p+0)", 4, 1, false, 0.0, chars_format::hex);
    too_small("double 0.1 + 0.2, scientific", 22, 21, false, 0.1 + 0.2, chars_format::scientific);

    if (violations != 0)
    {
        std::printf("%d violation(s)\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
