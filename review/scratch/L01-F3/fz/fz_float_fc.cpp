// libFuzzer target: float from_chars through the safe_numbers wrappers with an exact-size heap copy
// of the text (no terminator), so that any read outside [first, last) is an ASan report.
// Checks: ptr inside [first, last]; ec is one of {}, invalid_argument, result_out_of_range.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;

namespace
{

[[noreturn]] void fail(const char* what, const std::uint8_t* data, std::size_t size)
{
    std::printf("VIOLATION: %s\nINPUT:", what);
    for (std::size_t i {0}; i < size; ++i)
    {
        std::printf(" %02x", data[i]);
    }
    std::printf("\n");
    std::fflush(stdout);
    std::abort();
}

template <typename T>
void one(const char* first, const char* last, boost::charconv::chars_format fmt, const std::uint8_t* data, std::size_t size)
{
    T v {};
    const auto r {boost::charconv::from_chars(first, last, v, fmt)};
    if (r.ptr < first || r.ptr > last)
    {
        fail("from_chars ptr outside [first, last]", data, size);
    }
    if (r.ec != std::errc {} && r.ec != std::errc::invalid_argument && r.ec != std::errc::result_out_of_range)
    {
        fail("from_chars unexpected ec", data, size);
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 1)
    {
        return 0;
    }
    const auto sel {data[0]};
    const std::size_t n {size - 1};
    // exact-size block; a zero-length text gets a 1 byte block and first == last == its end
    char* block {static_cast<char*>(std::malloc(n == 0 ? 1 : n))};
    if (n != 0)
    {
        std::memcpy(block, data + 1, n);
    }
    const char* first {n == 0 ? block + 1 : block};
    const char* last {first + n};

    using boost::charconv::chars_format;
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const auto fmt {fmts[sel & 3]};
    if ((sel & 4) != 0)
    {
        one<f32>(first, last, fmt, data, size);
    }
    else
    {
        one<f64>(first, last, fmt, data, size);
    }
    std::free(block);
    return 0;
}
