// H13: {:c} and other reinterpreting specs on non-128 types against the builtin, under UBSan.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <cstdint>
#include <cstdio>
#include <format>
#include <limits>
#include <string>

using namespace boost::safe_numbers;

template <typename T>
std::string out(const char* spec, const T v)
{
    try
    {
        const auto s {std::vformat(spec, std::make_format_args(v))};
        std::string hex {};
        for (const unsigned char c : s)
        {
            char b[8];
            std::snprintf(b, sizeof(b), "%02x", c);
            hex += b;
        }
        return "ok:" + hex;
    }
    catch (const std::format_error& e)
    {
        return "format_error";
    }
}

template <typename S, typename B>
int cmp(const char* name)
{
    int bad {0};
    const B vals[] {static_cast<B>(0), static_cast<B>(65), static_cast<B>(127), static_cast<B>(128), static_cast<B>(200), static_cast<B>(255), (std::numeric_limits<B>::max)(), (std::numeric_limits<B>::min)(),
                    static_cast<B>(-1), static_cast<B>(256), static_cast<B>(0x10FFFF), static_cast<B>(0x110000), static_cast<B>(0xD800)};
    const char* specs[] {"{:c}", "{:5c}", "{:*^5c}", "{:x}", "{:#x}", "{:#b}", "{:#o}", "{:+d}", "{:#010X}", "{:?}", "{:s}", "{:.2}", "{:e}", "{:a}", "{:L}", "{:Lc}", "{:#c}", "{:+c}", "{:0c}"};
    for (const auto b : vals)
    {
        for (const auto spec : specs)
        {
            // 8-bit builtins are character types for std::format: use int as the reference there
            const auto ref {sizeof(B) == 1 ? out(spec, static_cast<int>(b)) : out(spec, b)};
            const auto got {out(spec, S {b})};
            if (ref != got)
            {
                ++bad;
                std::printf("DIFF %s value %lld spec %s: builtin %s, safe %s\n", name, static_cast<long long>(b), spec, ref.c_str(), got.c_str());
            }
        }
    }
    return bad;
}

int main()
{
    int bad {0};
    bad += cmp<u8, std::uint8_t>("u8");
    bad += cmp<i8, std::int8_t>("i8");
    bad += cmp<u16, std::uint16_t>("u16");
    bad += cmp<i16, std::int16_t>("i16");
    bad += cmp<u32, std::uint32_t>("u32");
    bad += cmp<i32, std::int32_t>("i32");
    bad += cmp<u64, std::uint64_t>("u64");
    bad += cmp<i64, std::int64_t>("i64");
    std::printf("differences: %d\n", bad);
    return 0;
}
