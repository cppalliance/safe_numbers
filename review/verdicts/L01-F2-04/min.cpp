// L01-F2-04 minimized (validator): floating-point to_chars without a precision returns
// value_too_large for a buffer that is larger than the text it would write.
// Expected values are literals; no harness oracle header is used.
// Exit 0: every call succeeds with the literal text; 1: a call was rejected.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <system_error>

namespace {

int violations {0};

// Calls f on a buffer of `size` bytes and checks for success with exactly `expected`
template <typename F>
void check(const char* what, const std::size_t size, const char* expected, const bool counted, F f)
{
    char storage[64];
    std::memset(storage, '#', sizeof(storage));

    const auto r {f(storage, storage + size)};
    const auto len {std::strlen(expected)};
    const bool ok {r.ec == std::errc {} && r.ptr == storage + len && std::memcmp(storage, expected, len) == 0};

    if (!ok && counted)
    {
        ++violations;
    }

    std::printf("%s %s, %zu byte buffer, expected \"%s\": %s\n",
                ok ? "ok:       " : (counted ? "VIOLATION:" : "note:     "), what, size, expected,
                ok ? "success" : (r.ec == std::errc::value_too_large ? "value_too_large" : "other failure"));
}

} // namespace

int main()
{
    using boost::charconv::chars_format;
    using boost::safe_numbers::f32;
    using boost::safe_numbers::f64;

    // Reference: the standard function accepts these buffers
    check("std::to_chars(double 1.0)", 16, "1", false,
          [](char* f, char* l) { return std::to_chars(f, l, 1.0); });
    check("std::to_chars(double 1.0)", 1, "1", false,
          [](char* f, char* l) { return std::to_chars(f, l, 1.0); });
    check("std::to_chars(double 1.0, scientific)", 5, "1e+00", false,
          [](char* f, char* l) { return std::to_chars(f, l, 1.0, std::chars_format::scientific); });
    check("std::to_chars(double 1.0, hex)", 4, "1p+0", false,
          [](char* f, char* l) { return std::to_chars(f, l, 1.0, std::chars_format::hex); });

    // Controls: the library succeeds with a larger buffer, and with a precision argument
    check("to_chars(f64 1.0)", 17, "1", false,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.0}); });
    check("to_chars(f64 1.5, fixed, precision 1)", 3, "1.5", false,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.5}, chars_format::fixed, 1); });

    // The underlying routine gives the same result as the wrapper (the cause is upstream)
    check("boost::charconv::to_chars(double 1.0)", 16, "1", false,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, 1.0); });

    // The cases under test
    check("to_chars(f64 1.0)", 16, "1", true,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.0}); });
    check("to_chars(f64 1.0)", 1, "1", true,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.0}); });
    check("to_chars(f64 1.5, fixed)", 16, "1.5", true,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.5}, chars_format::fixed); });
    check("to_chars(f64 1.0, scientific)", 11, "1e+00", true,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.0}, chars_format::scientific); });
    check("to_chars(f64 1.0, hex)", 20, "1p+0", true,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f64 {1.0}, chars_format::hex); });
    check("to_chars(f32 1.0f)", 8, "1", true,
          [](char* f, char* l) { return boost::charconv::to_chars(f, l, f32 {1.0F}); });

    if (violations != 0)
    {
        std::printf("%d violation(s)\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
