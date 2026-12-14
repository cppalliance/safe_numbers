#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <limits>
#include <exception>
#include "oracle/opaque.hpp"
using namespace boost::safe_numbers;
int main()
{
    std::printf("is_unsigned_v<unsigned _BitInt(7)> = %d sizeof = %zu numeric_limits max = %u digits = %d\n",
                static_cast<int>(std::is_unsigned_v<unsigned _BitInt(7)>), sizeof(unsigned _BitInt(7)),
                static_cast<unsigned>(std::numeric_limits<unsigned _BitInt(7)>::max()), std::numeric_limits<unsigned _BitInt(7)>::digits);
    try
    {
        const u8 x {sn::opaque(std::uint8_t {200})};
        const auto y {static_cast<unsigned _BitInt(7)>(x)};
        std::printf("u8 200 -> unsigned _BitInt(7): %u\n", static_cast<unsigned>(y));
    }
    catch (const std::exception& e) { std::printf("u8: threw %s\n", e.what()); }
    try
    {
        const u32 x {sn::opaque(std::uint32_t {70000})};
        const auto y {static_cast<unsigned _BitInt(17)>(x)};
        std::printf("u32 70000 -> unsigned _BitInt(17) (sizeof %zu): %u\n", sizeof(unsigned _BitInt(17)), static_cast<unsigned>(y));
        const u32 x2 {sn::opaque(std::uint32_t {200000})};
        const auto y2 {static_cast<unsigned _BitInt(17)>(x2)};
        std::printf("u32 200000 -> unsigned _BitInt(17): %u\n", static_cast<unsigned>(y2));
    }
    catch (const std::exception& e) { std::printf("u32: threw %s\n", e.what()); }
    try
    {
        const u32 x {sn::opaque(std::uint32_t {200})};
        const auto y {static_cast<unsigned _BitInt(7)>(x)};
        std::printf("u32 200 -> unsigned _BitInt(7): %u\n", static_cast<unsigned>(y));
    }
    catch (const std::exception& e) { std::printf("u32 -> BitInt(7): threw %s\n", e.what()); }
    try
    {
        const i8 x {sn::opaque(std::int8_t {100})};
        const auto y {static_cast<_BitInt(7)>(x)};
        std::printf("i8 100 -> _BitInt(7): %d (is_signed_v=%d)\n", static_cast<int>(y), static_cast<int>(std::is_signed_v<_BitInt(7)>));
    }
    catch (const std::exception& e) { std::printf("i8: threw %s\n", e.what()); }
    return 0;
}
