// libFuzzer target: integer from_chars for all ten default types (and two bounded types) on an exact-size
// heap copy of the text, bases 2..36, and to_chars into an exact-size heap buffer of every length up to the
// text length. ASan sees any access outside [first, last); UBSan is fatal (header-only code).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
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
void one(const char* first, const std::size_t n, const int base, const std::uint8_t cut, const std::uint8_t* data, std::size_t size)
{
    T v {static_cast<boost::safe_numbers::detail::underlying_type_t<T>>(0)};
    boost::charconv::from_chars_result r {};
    try
    {
        r = boost::charconv::from_chars(first, first + n, v, base);
    }
    catch (const std::domain_error&)
    {
        return; // bounded targets: L01-F2-01
    }
    if (r.ptr < first || r.ptr > first + n)
    {
        fail("from_chars ptr outside", data, size);
    }
    if (r.ec != std::errc {})
    {
        return;
    }
    char full[140];
    const auto t {boost::charconv::to_chars(full, full + 140, v, base)};
    if (t.ec != std::errc {})
    {
        fail("to_chars failed in 140 bytes", data, size);
    }
    const auto len {static_cast<std::size_t>(t.ptr - full)};
    const std::size_t bs {cut % (len + 2)};
    char* block {static_cast<char*>(std::malloc(bs == 0 ? 1 : bs))};
    char* f {bs == 0 ? block + 1 : block};
    const auto s {boost::charconv::to_chars(f, f + bs, v, base)};
    if (bs >= len)
    {
        if (s.ec != std::errc {} || s.ptr != f + len || std::memcmp(f, full, len) != 0)
        {
            fail("to_chars exact or larger buffer", data, size);
        }
    }
    else if (s.ec != std::errc::value_too_large || s.ptr != f + bs)
    {
        fail("to_chars short buffer", data, size);
    }
    std::free(block);
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 3)
    {
        return 0;
    }
    const int base {2 + data[0] % 35};
    const auto which {data[1] % 12};
    const auto cut {data[2]};
    const std::size_t n {size - 3};
    char* block {static_cast<char*>(std::malloc(n == 0 ? 1 : n))};
    if (n != 0)
    {
        std::memcpy(block, data + 3, n);
    }
    const char* first {n == 0 ? block + 1 : block};
    switch (which)
    {
        case 0: one<u8>(first, n, base, cut, data, size); break;
        case 1: one<i8>(first, n, base, cut, data, size); break;
        case 2: one<u16>(first, n, base, cut, data, size); break;
        case 3: one<i16>(first, n, base, cut, data, size); break;
        case 4: one<u32>(first, n, base, cut, data, size); break;
        case 5: one<i32>(first, n, base, cut, data, size); break;
        case 6: one<u64>(first, n, base, cut, data, size); break;
        case 7: one<i64>(first, n, base, cut, data, size); break;
        case 8: one<u128>(first, n, base, cut, data, size); break;
        case 9: one<i128>(first, n, base, cut, data, size); break;
        case 10: one<bounded_uint<0U, 4000000000U>>(first, n, base, cut, data, size); break;
        default: one<bounded_int<-30000, 30000>>(first, n, base, cut, data, size); break;
    }
    std::free(block);
    return 0;
}
