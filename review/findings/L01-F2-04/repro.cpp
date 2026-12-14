// L01-F2-04: floating-point to_chars (no precision argument) reports value_too_large for a
// buffer that is large enough for the characters it writes (C.CHARCONV.FLOAT.1, C.CHARCONV.TO.1).
// For each row the output length n comes from a run in a large buffer; the same call with a
// buffer of exactly n bytes must succeed with the same text.
// Exit 0: contract holds; 1: an exact-fit buffer was rejected.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <string>
#include <system_error>
#include <vector>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace {

int violations {0};

template <typename T, typename... A>
void row(const char* what, const bool counted, const T v, const A... a)
{
    std::vector<char> big(512, '#');
    const auto full {boost::charconv::to_chars(big.data(), big.data() + big.size(), v, a...)};

    if (full.ec != std::errc {})
    {
        std::printf("setup:     %s fails in a 512 byte buffer\n", what);
        return;
    }

    const auto n {static_cast<std::size_t>(full.ptr - big.data())};
    const std::string text {big.data(), n};

    // Exact fit
    std::vector<char> fit(n + 64, '#');
    const auto r {boost::charconv::to_chars(fit.data(), fit.data() + n, v, a...)};
    const bool exact_ok {r.ec == std::errc {} && r.ptr == fit.data() + n && std::string {fit.data(), n} == text};

    // Smallest buffer size that is accepted
    std::size_t smallest {0};
    for (std::size_t size {0}; size <= 256; ++size)
    {
        std::vector<char> buf(size + 64, '#');
        const auto r2 {boost::charconv::to_chars(buf.data(), buf.data() + size, v, a...)};
        if (r2.ec == std::errc {})
        {
            smallest = size;
            break;
        }
    }

    if (exact_ok)
    {
        std::printf("%s %s: \"%s\" (%zu chars) fits a %zu byte buffer\n", counted ? "ok:       " : "control:  ", what, text.c_str(), n, n);
        return;
    }

    if (counted)
    {
        ++violations;
    }

    std::printf("%s %s: \"%s\" (%zu chars) into a %zu byte buffer gives %s; the smallest buffer accepted is %zu bytes\n",
                counted ? "VIOLATION:" : "control:  ", what, text.c_str(), n, n,
                r.ec == std::errc::value_too_large ? "value_too_large" : "another result", smallest);
}

} // namespace

int main()
{
    // Controls: integers and the precision overload accept an exact-fit buffer
    row("u64 max, base 10", false, u64 {std::numeric_limits<std::uint64_t>::max()});
    row("i8 -128, base 2", false, i8 {std::numeric_limits<std::int8_t>::min()}, 2);
    row("f64 3.14, fixed, precision 2", false, f64 {3.14}, chars_format::fixed, 2);
    row("f64 3.14, scientific, precision 2", false, f64 {3.14}, chars_format::scientific, 2);
    row("f64 1.7976931348623157e308, general", false, f64 {std::numeric_limits<double>::max()});

    row("f64 1.0, general (default)", true, f64 {1.0});
    row("f64 1.5, general", true, f64 {1.5}, chars_format::general);
    row("f64 123456.0, general", true, f64 {123456.0}, chars_format::general);
    row("f64 0.0, fixed", true, f64 {0.0}, chars_format::fixed);
    row("f64 1.5, fixed", true, f64 {1.5}, chars_format::fixed);
    row("f64 1.0, scientific", true, f64 {1.0}, chars_format::scientific);
    row("f64 1e22, scientific", true, f64 {1e22}, chars_format::scientific);
    row("f64 1.0, hex", true, f64 {1.0}, chars_format::hex);
    row("f64 1.5, hex", true, f64 {1.5}, chars_format::hex);
    row("f32 1.0f, general (default)", true, f32 {1.0F});
    row("f32 1.5f, fixed", true, f32 {1.5F}, chars_format::fixed);
    row("f32 1.0f, scientific", true, f32 {1.0F}, chars_format::scientific);
    row("f32 1.0f, hex", true, f32 {1.0F}, chars_format::hex);
    row("bounded_float<0.0, 10.0> 1.5, general (default)", true, bounded_float<0.0, 10.0> {1.5});

    // The same thing as a user would meet it: 16 bytes are not enough for "1"
    {
        char buffer[16] {};
        const auto r {boost::charconv::to_chars(buffer, buffer + sizeof(buffer), f64 {1.0})};
        if (r.ec != std::errc {})
        {
            ++violations;
            std::printf("VIOLATION: to_chars(buffer, buffer + 16, f64{1.0}) gives %s\n",
                        r.ec == std::errc::value_too_large ? "value_too_large" : "another error");
        }
        else
        {
            std::printf("ok:        to_chars(buffer, buffer + 16, f64{1.0}) succeeds\n");
        }
    }

    if (violations != 0)
    {
        std::printf("%d violation(s): value_too_large for a buffer that is large enough\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
