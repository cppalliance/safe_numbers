// H2: non-integer conversion targets from the 128-bit types under sanitizers and constant evaluation
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>
#include <limits>

using namespace boost::safe_numbers;
using boost::int128::int128;
using boost::int128::uint128;

template <typename To, typename From>
void probe(const char* name, From v)
{
    try
    {
        const auto r {static_cast<To>(sn::opaque(v))};
        std::printf("%-40s -> %.30Lg\n", name, static_cast<long double>(r));
    }
    catch (const std::exception& e)
    {
        std::printf("%-40s threw %s\n", name, e.what());
    }
}

// constant evaluation: must be a constant expression or a clean throw, never UB
constexpr float cf {static_cast<float>(i128{int128{5}})};
constexpr double cd {static_cast<double>(i128{int128{5}})};
constexpr long double cl {static_cast<long double>(i128{int128{5}})};
constexpr bool cb {static_cast<bool>(u128{uint128{1}})};
constexpr char8_t c8 {static_cast<char8_t>(u128{uint128{65}})};
constexpr char32_t c32 {static_cast<char32_t>(u128{uint128{65}})};

int main()
{
    const int128 vals[] {int128{0}, int128{5}, int128{-5}, (std::numeric_limits<int128>::max)(), (std::numeric_limits<int128>::min)(),
                         int128{1} << 100, -(int128{1} << 100), int128{INT64_MAX}, int128{INT64_MIN}};
    for (const auto v : vals)
    {
        probe<float>("i128 -> float", i128{v});
        probe<double>("i128 -> double", i128{v});
        probe<long double>("i128 -> long double", i128{v});
        probe<float>("sat_i128 -> float", sat_i128{v});
        probe<double>("strict_i128 -> double", strict_i128{v});
        probe<char>("i128 -> char", i128{v});
        probe<wchar_t>("i128 -> wchar_t", i128{v});
    }
    const uint128 uvals[] {uint128{0}, uint128{1}, uint128{2}, uint128{255}, uint128{256}, uint128{65535}, uint128{65536}, uint128{0x10FFFF},
                           uint128{UINT32_MAX}, uint128{1} << 32, uint128{1} << 64, (std::numeric_limits<uint128>::max)()};
    for (const auto v : uvals)
    {
        probe<bool>("u128 -> bool", u128{v});
        probe<char8_t>("u128 -> char8_t", u128{v});
        probe<char16_t>("u128 -> char16_t", u128{v});
        probe<char32_t>("u128 -> char32_t", u128{v});
        probe<bool>("sat_u128 -> bool", sat_u128{v});
    }
    std::printf("ce: %g %g %Lg %d %d %d\n", (double)cf, cd, cl, (int)cb, (int)c8, (int)c32);
    return 0;
}
