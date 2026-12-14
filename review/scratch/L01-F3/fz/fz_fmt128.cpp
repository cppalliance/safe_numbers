// libFuzzer target: fmt::format (runtime string) on u128 / i128 through <boost/safe_numbers/fmt_format.hpp>
// under ASan + UBSan, compared with {fmt} on the builtin __int128 types when both accept the spec.
// Digit runs longer than 3 are skipped (L01-F3-01).
#define FMT_HEADER_ONLY
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/fmt_format.hpp>
#include <fmt/format.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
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
bool try_format(const std::string& f, const T v, std::string& out)
{
    try
    {
        out = fmt::format(fmt::runtime(f), v);
        return true;
    }
    catch (const fmt::format_error&)
    {
        return false;
    }
    catch (const std::logic_error&)
    {
        return false; // the Int128 parser reports rejected specs with std::logic_error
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

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 2 || size > 26)
    {
        return 0;
    }
    const auto raw {pick(data[0])};
    const u128 uv {boost::int128::uint128 {static_cast<std::uint64_t>(raw >> 64), static_cast<std::uint64_t>(raw)}};
    const i128 iv {boost::int128::int128 {static_cast<std::int64_t>(static_cast<std::uint64_t>(raw >> 64)), static_cast<std::uint64_t>(raw)}};
    const std::string rest {reinterpret_cast<const char*>(data + 1), size - 1};
    if (!digits_ok(rest))
    {
        return 0;
    }
    const std::string f {"{:" + rest + "}"};
    std::string a {};
    std::string b {};
    const bool sa {try_format(f, uv, a)};
    const bool sb {try_format(f, raw, b)};
    if (sa && sb && a != b)
    {
        fail("u128 fmt differs from unsigned __int128: spec [" + f + "] safe [" + a + "] builtin [" + b + "]", data, size);
    }
    const bool sc {try_format(f, iv, a)};
    const bool sd {try_format(f, static_cast<__int128>(raw), b)};
    if (sc && sd && a != b)
    {
        fail("i128 fmt differs from __int128: spec [" + f + "] safe [" + a + "] builtin [" + b + "]", data, size);
    }
    return 0;
}
