// L02-F1-02 validator: where the out-of-range value comes from.
// Builtin and Boost.Int128 types only; no safe_numbers header.

#include <boost/int128/random.hpp>
#include <boost/random/uniform_int_distribution.hpp>
#include <boost/random/mersenne_twister.hpp>

#include <cstdint>
#include <iostream>
#include <random>

int main()
{
    // Boost.Random on a builtin: 2^48 values, 24-bit engine.
    {
        std::ranlux24_base eng {42};
        boost::random::uniform_int_distribution<std::uint64_t> dist {UINT64_C(1) << 48, (UINT64_C(1) << 49) - 1U};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            if (v < (UINT64_C(1) << 48) || v > (UINT64_C(1) << 49) - 1U)
            {
                ++out;
            }
        }
        std::cout << "boost dist<uint64_t> [2^48, 2^49-1] ranlux24_base: out=" << out << "\n";
    }
    // Same range and engine through the standard library distribution.
    {
        std::ranlux24_base eng {42};
        std::uniform_int_distribution<std::uint64_t> dist {UINT64_C(1) << 48, (UINT64_C(1) << 49) - 1U};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            if (v < (UINT64_C(1) << 48) || v > (UINT64_C(1) << 49) - 1U)
            {
                ++out;
            }
        }
        std::cout << "std dist<uint64_t> [2^48, 2^49-1] ranlux24_base: out=" << out << "\n";
    }
    // Boost.Random on boost::int128::uint128 without safe_numbers.
    {
        std::mt19937 eng {42};
        boost::random::uniform_int_distribution<boost::int128::uint128> dist {boost::int128::uint128 {1U, 0U},
                                                                             boost::int128::uint128 {1U, UINT64_MAX}};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            if (v.high != 1U)
            {
                ++out;
            }
        }
        std::cout << "boost dist<int128::uint128> [2^64, 2^65-1] std::mt19937: out=" << out << "\n";
    }
    // Boost engine.
    {
        boost::random::mt19937 eng {42};
        boost::random::uniform_int_distribution<boost::int128::uint128> dist {boost::int128::uint128 {1U, 0U},
                                                                             boost::int128::uint128 {1U, UINT64_MAX}};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            if (v.high != 1U)
            {
                ++out;
            }
        }
        std::cout << "boost dist<int128::uint128> [2^64, 2^65-1] boost::mt19937: out=" << out << "\n";
    }
    return 0;
}
