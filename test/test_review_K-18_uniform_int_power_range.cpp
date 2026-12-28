// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-18 (S1): Boost.Random's uniform_int_distribution drops the lower bound when the
// range is an integer power of the engine's range. Findings L02-F1-02, L06-F1-02 (upstream
// random); reproducers review/verdicts/L02-F1-02/min.cpp, review/verdicts/L06-F1-02/min.cpp.
// Contract C.UTIL.RANDOM.1: every draw v of uniform_int_distribution<T>{a, b} satisfies
// a <= v <= b, and a default-constructed distribution of a bounded type draws inside its domain.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    // u128 in [2^64, 2^65 - 1]: 2^64 values, (2^32)^2 for std::mt19937
    {
        std::mt19937 eng {42U};
        const u128 a {boost::int128::uint128{1U, 0U}};
        const u128 b {boost::int128::uint128{1U, UINT64_MAX}};
        boost::random::uniform_int_distribution<u128> dist {a, b};
        auto out {0};

        for (auto i {0}; i < 100; ++i)
        {
            const auto v {dist(eng)};
            if (v < a || v > b)
            {
                ++out;
            }
        }

        BOOST_TEST_EQ(out, 0);
    }

    // i128 in [INT64_MIN, INT64_MAX]: 2^64 values
    {
        std::mt19937 eng {42U};
        const i128 a {boost::int128::int128{INT64_MIN}};
        const i128 b {boost::int128::int128{INT64_MAX}};
        boost::random::uniform_int_distribution<i128> dist {a, b};
        auto out {0};

        for (auto i {0}; i < 100; ++i)
        {
            const auto v {dist(eng)};
            if (v < a || v > b)
            {
                ++out;
            }
        }

        BOOST_TEST_EQ(out, 0);
    }

    constexpr std::uint64_t lo {UINT64_C(281474976710656)};
    constexpr std::uint64_t hi {UINT64_C(562949953421311)};

    // Bounded: [2^48, 2^49 - 1] inside [0, 2^50]; 2^48 values, (2^24)^2 for std::ranlux24_base
    {
        using wide = bounded_uint<0ULL, 1125899906842624ULL>;
        std::ranlux24_base eng {42U};
        const boost::random::uniform_int_distribution<wide> dist {wide{lo}, wide{hi}};
        const auto v {static_cast<std::uint64_t>(dist(eng))};
        BOOST_TEST(v >= lo && v <= hi);
    }

    // Bounded: the default range of bounded_uint<2^48, 2^49 - 1> must not throw
    {
        using band = bounded_uint<281474976710656ULL, 562949953421311ULL>;
        std::ranlux24_base eng {42U};
        const boost::random::uniform_int_distribution<band> dist {};
        auto threw {false};

        try
        {
            static_cast<void>(dist(eng));
        }
        catch (const std::domain_error&)
        {
            threw = true;
        }

        BOOST_TEST(!threw);
    }

    return boost::report_errors();
}
