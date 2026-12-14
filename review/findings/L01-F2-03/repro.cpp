// L01-F2-03: floating-point to_chars writes past `last` and returns success with ptr > last
// when the buffer is 1 to 4 bytes too small (C.CHARCONV.FLOAT.1 with C.CHARCONV.TO.1).
// Each call gets `size` bytes of a larger array; the bytes after `last` are canaries inside the
// same array, so the reproducer itself never touches memory it does not own.
// Exit 0: contract holds; 1: a byte outside [first, last) was written or ptr > last.
// With the argument "exact-heap" the program instead makes one call on a heap block of exactly
// `size` bytes, so that AddressSanitizer (config clang-asan) reports the write itself.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace {

int violations {0};

constexpr std::size_t canary_size {32};

// Runs to_chars(first, first + size, v, a...) and reports what happened outside [first, last)
template <typename T, typename... A>
void row(const char* what, const std::size_t size, const bool counted, const T v, const A... a)
{
    // Reference run in a large buffer: the text and its length
    std::vector<char> big(512, '#');
    const auto full {boost::charconv::to_chars(big.data(), big.data() + big.size(), v, a...)};
    const std::string text {big.data(), static_cast<std::size_t>(full.ptr - big.data())};

    std::vector<char> buf(canary_size + size + canary_size, '#');
    char* const first {buf.data() + canary_size};
    char* const last {first + size};

    const auto r {boost::charconv::to_chars(first, last, v, a...)};

    std::size_t past {0};
    for (std::size_t i {0}; i < canary_size; ++i)
    {
        if (last[i] != '#')
        {
            past = i + 1;
        }
    }

    bool before {false};
    for (std::size_t i {0}; i < canary_size; ++i)
    {
        if (buf[i] != '#')
        {
            before = true;
        }
    }

    const char* const ec {r.ec == std::errc {} ? "ok" : r.ec == std::errc::value_too_large ? "value_too_large" : "other"};
    const bool bad {past != 0 || before || r.ptr > last || r.ptr < first};

    if (bad)
    {
        if (counted)
        {
            ++violations;
        }
        std::printf("%s %s (output \"%s\", %zu chars) into %zu bytes: ec=%s, ptr=first+%td (last=first+%zu), %zu byte(s) written past last%s\n",
                    counted ? "VIOLATION:" : "control:  ", what, text.c_str(), text.size(), size, ec, r.ptr - first, size, past,
                    before ? ", bytes written before first" : "");
    }
    else
    {
        std::printf("%s %s (output \"%s\", %zu chars) into %zu bytes: ec=%s, ptr=first+%td, nothing written outside the buffer\n",
                    counted ? "ok:       " : "control:  ", what, text.c_str(), text.size(), size, ec, r.ptr - first);
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "exact-heap") == 0)
    {
        // Corroboration under ASan only: 1 byte block, "0p+0" needs 4
        const std::unique_ptr<char[]> block {new char[1]};
        const auto r {boost::charconv::to_chars(block.get(), block.get() + 1, f64 {0.0}, chars_format::hex)};
        std::printf("exact-heap: ec=%s, ptr=first+%td\n", r.ec == std::errc {} ? "ok" : "error", r.ptr - block.get());
        return 0;
    }

    // Controls: the integer overload and the precision overload report value_too_large
    row("u64 max, base 10", 19U, false, u64 {std::numeric_limits<std::uint64_t>::max()});
    row("f64 3.14, fixed, precision 2", 3U, false, f64 {3.14}, chars_format::fixed, 2);
    row("f64 1.2345678912345679e+08, scientific", 22U, false, f64 {1.2345678912345679e+08}, chars_format::scientific);

    // Zero in hex format: "0p+0" or "-0p+0" is copied whatever the buffer size (from 1 byte up)
    row("f64 0.0, hex", 3U, true, f64 {0.0}, chars_format::hex);
    row("f64 0.0, hex", 2U, true, f64 {0.0}, chars_format::hex);
    row("f64 0.0, hex", 1U, true, f64 {0.0}, chars_format::hex);
    row("f64 -0.0, hex", 1U, true, f64 {-0.0}, chars_format::hex);
    row("f32 0.0f, hex", 1U, true, f32 {0.0F}, chars_format::hex);
    row("f64 0.0, hex, precision 3", 1U, true, f64 {0.0}, chars_format::hex, 3);
    row("bounded_float<0.0, 1.0> 0.0, hex", 1U, true, bounded_float<0.0, 1.0> {0.0}, chars_format::hex);

    // Shortest scientific and general output with 17 (double) or 9 (float) significant digits
    row("f64 1.2345678912345679e+08, scientific", 21U, true, f64 {1.2345678912345679e+08}, chars_format::scientific);
    row("f64 1.2345678912345679e+08, scientific", 20U, true, f64 {1.2345678912345679e+08}, chars_format::scientific);
    row("f64 4.5308530756116623e+105, general", 22U, true, f64 {4.5308530756116623e+105});
    row("f64 4.5308530756116623e+105, scientific", 22U, true, f64 {4.5308530756116623e+105}, chars_format::scientific);
    row("f32 -2.7638008e+07f, scientific", 13U, true, f32 {-2.7638008e+07F}, chars_format::scientific);
    row("f32 1.11476983e+15f, general", 13U, true, f32 {1.11476983e+15F});

    if (violations != 0)
    {
        std::printf("%d violation(s): to_chars wrote outside [first, last)\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
