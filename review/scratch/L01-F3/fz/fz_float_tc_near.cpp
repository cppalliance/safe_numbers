// libFuzzer target (near-boundary variant): float to_chars with exact-size heap buffers of len - d bytes, d in 0..15.
// Any write outside [first, last) is an ASan report. Known sites of L01-F2-03 are masked:
//   (a) hex of +0.0 / -0.0, (b) scientific / general without precision when the buffer is 1 or 2 short.
// Checks: ec == {} implies first <= ptr <= last; otherwise ec == value_too_large and ptr == last.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <climits>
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

template <typename T, typename F>
void one(const F raw, boost::charconv::chars_format fmt, const int prec_mode, const int precision, const std::size_t bufsize_in,
         const std::uint8_t* data, std::size_t size)
{
    const T v {raw};
    const bool is_zero {raw == F {0}};
    const bool with_precision {prec_mode != 0};

    if (fmt == boost::charconv::chars_format::hex && is_zero)
    {
        return; // L01-F2-03 (a)
    }

    // Length of the full output, from a buffer that is certainly big enough for moderate precisions.
    static char big[8192];
    const auto full {with_precision ? boost::charconv::to_chars(big, big + sizeof(big), v, fmt, precision)
                                    : boost::charconv::to_chars(big, big + sizeof(big), v, fmt)};
    if (full.ec == std::errc {} && (full.ptr < big || full.ptr > big + sizeof(big)))
    {
        fail("to_chars ptr outside the big buffer", data, size);
    }
    const bool have_len {full.ec == std::errc {}};
    const auto len {have_len ? static_cast<std::size_t>(full.ptr - big) : std::size_t {0}};
    if (!have_len)
    {
        return;
    }
    const std::size_t d {bufsize_in % 17};
    const std::size_t bufsize {d == 16 ? len + 1 : (len >= d ? len - d : 0)};

    if (!with_precision && (fmt == boost::charconv::chars_format::scientific || fmt == boost::charconv::chars_format::general) &&
        have_len && bufsize < len && bufsize + 2 >= len)
    {
        return; // L01-F2-03 (b)
    }

    char* block {static_cast<char*>(std::malloc(bufsize == 0 ? 1 : bufsize))};
    char* first {bufsize == 0 ? block + 1 : block};
    char* last {first + bufsize};
    const auto r {with_precision ? boost::charconv::to_chars(first, last, v, fmt, precision)
                                 : boost::charconv::to_chars(first, last, v, fmt)};
    if (r.ec == std::errc {})
    {
        if (r.ptr < first || r.ptr > last)
        {
            fail("to_chars ok with ptr outside [first, last]", data, size);
        }
        if (have_len && static_cast<std::size_t>(r.ptr - first) != len)
        {
            fail("to_chars length differs between buffers", data, size);
        }
        if (have_len && std::memcmp(first, big, len) != 0)
        {
            fail("to_chars text differs between buffers", data, size);
        }
    }
    else
    {
        if (r.ec != std::errc::value_too_large)
        {
            fail("to_chars unexpected ec", data, size);
        }
        if (r.ptr != last)
        {
            fail("to_chars value_too_large with ptr != last", data, size);
        }
    }
    std::free(block);
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 13)
    {
        return 0;
    }
    const auto sel {data[0]};
    std::uint64_t bits {};
    std::memcpy(&bits, data + 1, 8);
    const auto pm {data[9]};
    const auto pv {data[10]};
    std::uint16_t bs {};
    std::memcpy(&bs, data + 11, 2);

    using boost::charconv::chars_format;
    const chars_format fmts[] {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex};
    const auto fmt {fmts[sel & 3]};

    // precision: none, small 0..255, a few extreme values
    int prec_mode {0};
    int precision {0};
    switch (pm % 8)
    {
        case 0: case 1: prec_mode = 0; break;
        case 2: case 3: case 4: prec_mode = 1; precision = pv; break;
        case 5: prec_mode = 1; precision = pv * 16; break;
        case 6:
        {
            const int extremes[] {-1, -2, INT_MIN, INT_MAX, INT_MAX - 1, 1000000, 65535, 32767, -32768, 4096, 1024, 767, 768, 1074, 1100, 5000};
            prec_mode = 1;
            precision = extremes[pv % 16];
            break;
        }
        default: prec_mode = 1; precision = pv % 20; break;
    }

    // buffer size: mostly small, sometimes up to 4095
    const std::size_t bufsize {(sel & 0x80) != 0 ? static_cast<std::size_t>(bs % 4096) : static_cast<std::size_t>(bs % 48)};

    if ((sel & 4) != 0)
    {
        float f {};
        const auto b32 {static_cast<std::uint32_t>(bits)};
        std::memcpy(&f, &b32, 4);
        one<f32, float>(f, fmt, prec_mode, precision, bufsize, data, size);
    }
    else
    {
        double d {};
        std::memcpy(&d, &bits, 8);
        one<f64, double>(d, fmt, prec_mode, precision, bufsize, data, size);
    }
    return 0;
}
