// L06-F1-02 validator side checks: where the fault sits, and how far the trigger reaches.
// Not the minimized reproducer. Prints facts; always exits 0.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/random/uniform_int_distribution.hpp>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    constexpr std::uint64_t lo {281474976710656ULL}; // 2^48
    constexpr std::uint64_t hi {562949953421311ULL}; // 2^49 - 1
    constexpr int n {1000};

    // 1. Reference: the standard distribution with the same engine and range
    {
        std::ranlux24_base eng {42};
        std::uniform_int_distribution<std::uint64_t> dist {lo, hi};
        auto out {0};
        for (int i {}; i < n; ++i)
        {
            const auto v {dist(eng)};
            out += (v < lo || v > hi) ? 1 : 0;
        }
        std::printf("std::uniform_int_distribution<uint64_t>[2^48, 2^49-1], ranlux24_base: %d of %d outside\n", out, n);
    }

    // 2. Upstream: the Boost distribution on the builtin type, no safe_numbers involved
    {
        std::ranlux24_base eng {42};
        boost::random::uniform_int_distribution<std::uint64_t> dist {lo, hi};
        auto out {0};
        for (int i {}; i < n; ++i)
        {
            const auto v {dist(eng)};
            out += (v < lo || v > hi) ? 1 : 0;
        }
        std::printf("boost::random::uniform_int_distribution<uint64_t>[2^48, 2^49-1], ranlux24_base: %d of %d outside\n", out, n);
    }

    // 3. Same range, same engine, bounded_int rows of the claim
    {
        using sym = bounded_int<-281474976710656LL, 281474976710656LL>;
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<sym> dist {sym{-281474976710656LL}, sym{-1LL}};
        auto above {0};
        for (int i {}; i < n; ++i)
        {
            const auto v {static_cast<std::int64_t>(dist(eng))};
            above += (v > -1) ? 1 : 0;
        }
        std::printf("bounded_int<-2^48, 2^48>[-2^48, -1], ranlux24_base: %d of %d above b\n", above, n);
    }
    {
        using neg = bounded_int<-281474976710656LL, -1LL>;
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<neg> dist {};
        auto threw {0};
        for (int i {}; i < n; ++i)
        {
            try
            {
                static_cast<void>(dist(eng));
            }
            catch (const std::domain_error&)
            {
                ++threw;
            }
        }
        std::printf("bounded_int<-2^48, -1> default range, ranlux24_base: %d of %d threw\n", threw, n);
    }

    // 4. Reach: a signed 48-bit type with ranlux24 (the non-base standard engine, also 2^24 values)
    {
        using i48 = bounded_int<-140737488355328LL, 140737488355327LL>;
        std::ranlux24 eng {42};
        const boost::random::uniform_int_distribution<i48> dist {};
        auto threw {0};
        auto negative {0};
        for (int i {}; i < n; ++i)
        {
            try
            {
                const auto v {static_cast<std::int64_t>(dist(eng))};
                negative += (v < 0) ? 1 : 0;
            }
            catch (const std::domain_error&)
            {
                ++threw;
            }
        }
        std::printf("bounded_int<-2^47, 2^47-1> default range, ranlux24: %d of %d threw, %d negative\n", threw, n, negative);
    }

    // 5. Reach: the common engines on the claim's bounded types (the claim's controls)
    {
        using band = bounded_uint<281474976710656ULL, 562949953421311ULL>;
        std::mt19937 e32 {42};
        std::mt19937_64 e64 {42};
        const boost::random::uniform_int_distribution<band> dist {};
        auto bad {0};
        for (int i {}; i < n; ++i)
        {
            try
            {
                const auto v {static_cast<std::uint64_t>(dist(e32))};
                const auto w {static_cast<std::uint64_t>(dist(e64))};
                bad += (v < lo || v > hi || w < lo || w > hi) ? 1 : 0;
            }
            catch (const std::domain_error&)
            {
                ++bad;
            }
        }
        std::printf("bounded_uint<2^48, 2^49-1> default range, mt19937 and mt19937_64: %d of %d bad\n", bad, n);
    }

    // 6. Reach: mt19937 (2^32 values) and a range of 2^64 values on a 128-bit basis
    {
        // [2^64, 2^65 - 1], builtin 128-bit bounds
        using big = bounded_uint<static_cast<unsigned __int128>(1) << 64, (static_cast<unsigned __int128>(1) << 65) - 1>;
        std::mt19937 eng {42};
        const boost::random::uniform_int_distribution<big> dist {};
        auto threw {0};
        for (int i {}; i < n; ++i)
        {
            try
            {
                static_cast<void>(dist(eng));
            }
            catch (const std::domain_error&)
            {
                ++threw;
            }
        }
        std::printf("bounded_uint<2^64, 2^65-1> default range, mt19937: %d of %d threw\n", threw, n);
    }

    return 0;
}
