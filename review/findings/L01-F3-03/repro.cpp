// L01-F3-03: float to_chars with a precision close to INT_MAX.
// Boost.Charconv computes the required size in int (floff.hpp:1530 "precision + 1" and six more
// sites), which overflows: undefined behavior. With a UBSan-instrumented Boost.Charconv (config
// clang-fuzz) the overflow is reported. In the other configs the consequence is visible when the
// buffer really is big enough: scientific format of 1.5 with precision INT_MAX needs 2^31 + 5
// characters ("1.", INT_MAX digits, "e+00"); the call must fill them, and it returns
// value_too_large (GCC build of Boost.Charconv) or success with the 7 characters "1.5e+00"
// (Clang build).
//
// The program allocates 2^31 + 4096 bytes. Row B (the control) writes about 2 GiB.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

namespace
{

std::string describe(const boost::charconv::to_chars_result r, const char* first, const char* last)
{
    if (r.ec == std::errc::value_too_large)
    {
        return std::string {"value_too_large, ptr "} + (r.ptr == last ? "== last" : "!= last");
    }
    if (r.ec != std::errc {})
    {
        return "another error code";
    }
    if (r.ptr < first || r.ptr > last)
    {
        return "ok with ptr outside [first, last]";
    }
    const auto n {static_cast<std::size_t>(r.ptr - first)};
    std::string s {"ok, " + std::to_string(n) + " characters"};
    if (n <= 24)
    {
        s += " \"" + std::string {first, n} + "\"";
    }
    return s;
}

} // namespace

int main()
{
    const std::size_t cap {(std::size_t {1} << 31) + 4096U};
    char* const buf {static_cast<char*>(std::malloc(cap))};
    if (buf == nullptr)
    {
        std::printf("setup problem: cannot allocate %zu bytes\n", cap);
        return 2;
    }
    char* const last {buf + cap};
    const f64 v {1.5};
    int violations {0};

    // Small buffer first: the result is in contract in every config (value_too_large), but the size
    // computation has already overflowed; a sanitized Boost.Charconv reports it here.
    {
        char small[64] {};
        const auto r {boost::charconv::to_chars(small, small + sizeof(small), v, chars_format::scientific, INT_MAX)};
        if (r.ec != std::errc::value_too_large || r.ptr != small + sizeof(small))
        {
            std::printf("VIOLATION: scientific, precision INT_MAX, 64 byte buffer: %s\n", describe(r, small, small + sizeof(small)).c_str());
            ++violations;
        }
    }

    // Row B (control): precision INT_MAX - 100 in the big buffer. 1 + 1 + (INT_MAX - 100) + 4 characters.
    {
        const std::size_t expected {static_cast<std::size_t>(INT_MAX - 100) + 6U};
        const auto r {boost::charconv::to_chars(buf, last, v, chars_format::scientific, INT_MAX - 100)};
        if (r.ec != std::errc {} || r.ptr != buf + expected || std::memcmp(buf, "1.5000", 6) != 0 || std::memcmp(r.ptr - 5, "0e+00", 5) != 0)
        {
            std::printf("setup problem: control (precision INT_MAX - 100) gives %s, expected ok with %zu characters\n", describe(r, buf, last).c_str(), expected);
            std::free(buf);
            return 2;
        }
        std::printf("ok: scientific, precision INT_MAX - 100, %zu byte buffer: %s\n", cap, describe(r, buf, last).c_str());
    }

    // Row A: precision INT_MAX in the same buffer. 1 + 1 + INT_MAX + 4 = 2^31 + 5 characters fit.
    {
        const std::size_t expected {static_cast<std::size_t>(INT_MAX) + 6U};
        const auto r {boost::charconv::to_chars(buf, last, v, chars_format::scientific, INT_MAX)};
        if (r.ec != std::errc {} || r.ptr != buf + expected)
        {
            std::printf("VIOLATION: to_chars(f64{1.5}, scientific, precision INT_MAX) into %zu bytes: %s; the text needs %zu characters and fits\n",
                        cap, describe(r, buf, last).c_str(), expected);
            ++violations;
        }
        else
        {
            std::printf("ok: scientific, precision INT_MAX: %s\n", describe(r, buf, last).c_str());
        }
    }

    std::free(buf);
    return violations != 0 ? 1 : 0;
}
