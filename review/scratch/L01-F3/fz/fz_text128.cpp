// libFuzzer target: text paths of u128 / i128 (std::format, iostream, charconv) under ASan + UBSan.
// Mode 0: std::vformat with a fuzzed spec, compared with the builtin __int128 formatter when both accept.
// Mode 1: operator>> (narrow and wide) with fuzzed flags and text.
// Mode 2: operator<< with fuzzed flags, width and fill.
// Mode 3: from_chars with an exact-size heap copy, bases 2..36.
// Long digit runs in a spec are skipped (L01-F3-01).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;

namespace
{

[[noreturn]] void fail(const std::string& what, const std::uint8_t* data, std::size_t size)
{
    std::printf("VIOLATION: %s\nINPUT:", what.c_str());
    for (std::size_t i {0}; i < size; ++i)
    {
        std::printf(" %02x", data[i]);
    }
    std::printf("\n");
    std::fflush(stdout);
    std::abort();
}

unsigned __int128 pick(const std::uint8_t sel)
{
    const unsigned __int128 one {1};
    switch (sel % 8)
    {
        case 0: return 0;
        case 1: return 7;
        case 2: return ~static_cast<unsigned __int128>(0);
        case 3: return one << 127;
        case 4: return (one << 127) - 1;
        case 5: return (one << 64) + 12345;
        case 6: return 255;
        default: return (one << 100) + (one << 70) + 99;
    }
}

template <typename T>
bool try_format(const std::string& fmt, const T v, std::string& out)
{
    try
    {
        out = std::vformat(fmt, std::make_format_args(v));
        return true;
    }
    catch (const std::format_error&)
    {
        return false;
    }
}

bool digits_ok(const std::string& s)
{
    int run {0};
    for (const char c : s)
    {
        if (c >= '0' && c <= '9')
        {
            if (++run > 3)
            {
                return false;
            }
        }
        else
        {
            run = 0;
        }
    }
    return true;
}

template <typename CharT, typename T>
void extract(const std::basic_string<CharT>& text, const std::uint8_t flags)
{
    std::basic_istringstream<CharT> is {text};
    if ((flags & 3) == 1) { is >> std::hex; }
    if ((flags & 3) == 2) { is >> std::oct; }
    if ((flags & 3) == 3) { is.unsetf(std::ios_base::basefield); }
    if ((flags & 4) != 0) { is >> std::noskipws; }
    if ((flags & 8) != 0) { is >> std::setw(3); }
    T a {};
    T b {};
    try
    {
        is >> a;
        is >> b;
    }
    catch (const std::domain_error&)
    {
        // documented for a leading '-' on an unsigned target
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 3)
    {
        return 0;
    }
#ifdef FZ_ONLY_FORMAT
    const auto mode {0};
#elif defined(FZ_ONLY_STREAMS)
    const auto mode {1 + data[0] % 2};
#else
    const auto mode {data[0] % 4};
#endif
    const auto sel {data[1]};
    const auto raw {pick(sel)};
    const u128 uv {boost::int128::uint128 {static_cast<std::uint64_t>(raw >> 64), static_cast<std::uint64_t>(raw)}};
    const i128 iv {boost::int128::int128 {static_cast<std::int64_t>(static_cast<std::uint64_t>(raw >> 64)), static_cast<std::uint64_t>(raw)}};
    const std::string rest {reinterpret_cast<const char*>(data + 2), size - 2};

    if (mode == 0)
    {
        if (rest.size() > 24 || !digits_ok(rest))
        {
            return 0;
        }
        const std::string fmt {"{:" + rest + "}"};
        std::string a {};
        std::string b {};
        const bool sa {try_format(fmt, uv, a)};
        const bool sb {try_format(fmt, raw, b)};
        if (sa && sb && a != b)
        {
            fail("u128 format differs from unsigned __int128: spec [" + fmt + "] safe [" + a + "] builtin [" + b + "]", data, size);
        }
        const bool sc {try_format(fmt, iv, a)};
        const bool sd {try_format(fmt, static_cast<__int128>(raw), b)};
        if (sc && sd && a != b)
        {
            fail("i128 format differs from __int128: spec [" + fmt + "] safe [" + a + "] builtin [" + b + "]", data, size);
        }
    }
    else if (mode == 1)
    {
        if (rest.size() > 400)
        {
            return 0;
        }
        extract<char, u128>(rest, sel);
        extract<char, i128>(rest, sel);
        std::wstring w {};
        for (const char c : rest)
        {
            w.push_back(static_cast<wchar_t>(static_cast<unsigned char>(c)) + ((sel & 0x80) != 0 ? 0x100 : 0));
        }
        extract<wchar_t, u128>(w, sel);
        extract<wchar_t, i128>(w, sel);
    }
    else if (mode == 2)
    {
        if (size < 6)
        {
            return 0;
        }
        std::ostringstream os {};
        std::wostringstream wos {};
        const auto fl {static_cast<std::ios_base::fmtflags>(data[2] | (data[3] << 8))};
        os.flags(fl);
        wos.flags(fl);
        os.width(data[4]);
        wos.width(data[4]);
        os.fill(static_cast<char>(data[5]));
        wos.fill(static_cast<wchar_t>(data[5]));
        os << uv << iv;
        wos << uv << iv;
    }
    else
    {
        const int base {2 + sel % 35};
        const std::size_t n {rest.size()};
        char* block {static_cast<char*>(std::malloc(n == 0 ? 1 : n))};
        if (n != 0)
        {
            std::memcpy(block, rest.data(), n);
        }
        const char* first {n == 0 ? block + 1 : block};
        u128 a {};
        i128 b {};
        const auto r1 {boost::charconv::from_chars(first, first + n, a, base)};
        const auto r2 {boost::charconv::from_chars(first, first + n, b, base)};
        if (r1.ptr < first || r1.ptr > first + n || r2.ptr < first || r2.ptr > first + n)
        {
            fail("from_chars ptr outside", data, size);
        }
        std::free(block);
        char out[140];
        if (r1.ec == std::errc {})
        {
            const auto t {boost::charconv::to_chars(out, out + 140, a, base)};
            u128 back {};
            const auto r3 {boost::charconv::from_chars(out, t.ptr, back, base)};
            if (r3.ec != std::errc {} || back != a)
            {
                fail("u128 round trip", data, size);
            }
        }
        if (r2.ec == std::errc {})
        {
            const auto t {boost::charconv::to_chars(out, out + 140, b, base)};
            i128 back {};
            const auto r3 {boost::charconv::from_chars(out, t.ptr, back, base)};
            if (r3.ec != std::errc {} || back != b)
            {
                fail("i128 round trip", data, size);
            }
        }
    }
    return 0;
}
