// Probe: cooked integer literals whose token is >= 2^64.
#include <boost/safe_numbers/literals.hpp>
#include <cstdio>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

int main()
{
    try
    {
        const auto a {18446744073709551871_u8};   // 2^64 + 255
        std::printf("2^64+255 _u8 -> %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(a)));
    }
    catch (const std::exception& e)
    {
        std::printf("2^64+255 _u8 throws %s\n", e.what());
    }
    const auto b {18446744073709551616_u64};  // 2^64
    std::printf("2^64 _u64 -> %llu\n", static_cast<unsigned long long>(static_cast<std::uint64_t>(b)));
    try
    {
        const auto c {18446744073709551617_i64};  // 2^64 + 1
        std::printf("2^64+1 _i64 -> %lld\n", static_cast<long long>(static_cast<std::int64_t>(c)));
    }
    catch (const std::exception& e)
    {
        std::printf("2^64+1 _i64 throws %s\n", e.what());
    }
    return 0;
}
