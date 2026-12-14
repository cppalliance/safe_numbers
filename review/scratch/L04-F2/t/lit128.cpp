// H12: _u128 / _i128 with a token whose first character is not a decimal digit (".5").
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

#ifdef SN_CE
constexpr auto bad {.5_u128};
#endif

[[gnu::noinline]] void dirty()
{
    volatile unsigned char buf[512];
    for (int i {}; i < 512; ++i)
    {
        buf[i] = 0xAB;
    }
}

[[gnu::noinline]] u128 get_u()
{
    return .5_u128;
}

[[gnu::noinline]] i128 get_i()
{
    return .5_i128;
}

int main()
{
    std::printf("constant: .5_u128 %d, .5_i128 %d, 5_u128 %d\n", SN_IS_CONSTANT(.5_u128) ? 1 : 0, SN_IS_CONSTANT(.5_i128) ? 1 : 0, SN_IS_CONSTANT(5_u128) ? 1 : 0);
    try
    {
        dirty();
        const auto v {get_u()};
        const auto raw {static_cast<boost::int128::uint128>(v)};
        std::printf(".5_u128: no exception, value high %llx low %llx\n", static_cast<unsigned long long>(raw.high), static_cast<unsigned long long>(raw.low));
    }
    catch (const std::exception& e)
    {
        std::printf(".5_u128 threw %s\n", e.what());
    }
    try
    {
        dirty();
        const auto v {get_i()};
        const auto raw {static_cast<boost::int128::int128>(v)};
        std::printf(".5_i128: no exception, value high %llx low %llx\n", static_cast<unsigned long long>(raw.high), static_cast<unsigned long long>(raw.low));
    }
    catch (const std::exception& e)
    {
        std::printf(".5_i128 threw %s\n", e.what());
    }
    return 0;
}
