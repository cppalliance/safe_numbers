// L06-F1-02: uniform_int_distribution on bounded types when the range holds a power (exponent >= 2) of the
// engine's number of values. C.UTIL.RANDOM.1: every draw v satisfies a() <= v <= b(), the default range of a
// bounded type is its declared bounds, and the distribution works with standard engines.
// Same root cause as L02-F1-02 (the lower bound is not added), shown here on bounded types.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/random.hpp>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;
using boost::int128::uint128;
using boost::int128::int128;

struct tally
{
    int below {};
    int above {};
    int threw {};
};

// Draws n values and compares each one with [a(), b()] through the library's own comparison of one bounded type
template <typename Dist, typename Engine>
auto draw(const Dist& dist, Engine& eng, const int n) -> tally
{
    tally t {};
    const auto a {dist.a()};
    const auto b {dist.b()};

    for (int i {}; i < n; ++i)
    {
        try
        {
            const auto v {dist(eng)};
            if (v < a)
            {
                ++t.below;
            }
            else if (v > b)
            {
                ++t.above;
            }
        }
        catch (const std::domain_error&)
        {
            ++t.threw;
        }
    }

    return t;
}

auto report(const char* what, const tally t, const int n) -> int
{
    if (t.below == 0 && t.above == 0 && t.threw == 0)
    {
        return 0;
    }

    std::printf("VIOLATION: %s: of %d draws, %d below a(), %d above b(), %d threw std::domain_error\n",
                what, n, t.below, t.above, t.threw);
    return 1;
}

auto control(const char* what, const tally t) -> int
{
    if (t.below == 0 && t.above == 0 && t.threw == 0)
    {
        return 0;
    }

    std::printf("control failed: %s\n", what);
    return 1;
}

int main()
{
    constexpr int n {1000};
    auto failures {0};
    auto control_failures {0};

    // [2^48, 2^49 - 1]: 2^48 values, basis u64. std::ranlux24_base has 2^24 values.
    using band48 = bounded_uint<281474976710656ULL, 562949953421311ULL>;
    // [0, 2^50], basis u64
    using wide50 = bounded_uint<0ULL, 1125899906842624ULL>;
    // [2^64, 2^65 - 1]: 2^64 values, basis u128. std::mt19937 has 2^32 values.
    using band64 = bounded_uint<uint128{1, 0}, uint128{1, UINT64_MAX}>;
    // [0, 2^66], basis u128
    using wide66 = bounded_uint<uint128{0}, uint128{4, 0}>;
    // [-2^64, -1]: 2^64 values, basis i128
    using neg64 = bounded_int<int128{-1, 0}, int128{-1}>;

    {
        // Default range: the declared bounds of the type (random.adoc "Bounded Types")
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<band48> dist {};
        failures += report("bounded_uint<2^48, 2^49-1>, default range, std::ranlux24_base", draw(dist, eng, n), n);
    }
    {
        // A range inside a wider domain: no exception can come from the bounded constructor
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<wide50> dist {wide50{281474976710656ULL}, wide50{562949953421311ULL}};
        failures += report("bounded_uint<0, 2^50>, range [2^48, 2^49-1], std::ranlux24_base", draw(dist, eng, n), n);
    }
    {
        std::mt19937 eng {42};
        const boost::random::uniform_int_distribution<band64> dist {};
        failures += report("bounded_uint<2^64, 2^65-1>, default range, std::mt19937", draw(dist, eng, n), n);
    }
    {
        std::mt19937 eng {42};
        const boost::random::uniform_int_distribution<wide66> dist {wide66{uint128{1, 0}}, wide66{uint128{1, UINT64_MAX}}};
        failures += report("bounded_uint<0, 2^66>, range [2^64, 2^65-1], std::mt19937", draw(dist, eng, n), n);
    }
    {
        std::mt19937 eng {42};
        const boost::random::uniform_int_distribution<neg64> dist {};
        failures += report("bounded_int<-2^64, -1>, default range, std::mt19937", draw(dist, eng, n), n);
    }

    // Controls: the same distributions with an engine whose number of values is not a root of the range size
    {
        std::mt19937 eng {42};
        const boost::random::uniform_int_distribution<band48> dist {};
        control_failures += control("band48 with std::mt19937", draw(dist, eng, n));
    }
    {
        std::mt19937_64 eng {42};
        const boost::random::uniform_int_distribution<band64> dist {};
        control_failures += control("band64 with std::mt19937_64", draw(dist, eng, n));
    }
    {
        std::mt19937_64 eng {42};
        const boost::random::uniform_int_distribution<neg64> dist {};
        control_failures += control("neg64 with std::mt19937_64", draw(dist, eng, n));
    }
    {
        // One more value in the range: 2^48 + 1 values
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<wide50> dist {wide50{281474976710656ULL}, wide50{562949953421312ULL}};
        control_failures += control("wide50, range [2^48, 2^49], std::ranlux24_base", draw(dist, eng, n));
    }

    if (control_failures != 0)
    {
        // The controls must hold for the report above to mean what it says
        return 2;
    }

    return failures == 0 ? 0 : 1;
}
