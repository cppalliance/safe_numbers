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

struct tally
{
    int below {};
    int above {};
    int threw {};
};

// The builtin value of a bounded object (std::uint64_t or std::int64_t for the types used here)
template <typename T>
auto raw(const T value)
{
    return static_cast<typename T::basis_type::basis_type>(value);
}

// Draws n values and compares the builtin value of each one with the builtin values of a() and b()
template <typename Dist, typename Engine>
auto draw(const Dist& dist, Engine& eng, const int n) -> tally
{
    tally t {};
    const auto a {raw(dist.a())};
    const auto b {raw(dist.b())};

    for (int i {}; i < n; ++i)
    {
        try
        {
            const auto v {raw(dist(eng))};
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

    // std::ranlux24_base is a standard engine with 2^24 values; the ranges below hold 2^48 values.

    // [2^48, 2^49 - 1], basis u64
    using band48 = bounded_uint<281474976710656ULL, 562949953421311ULL>;
    // [0, 2^50], basis u64
    using wide50 = bounded_uint<0ULL, 1125899906842624ULL>;
    // [-2^48, -1], basis i64
    using neg48 = bounded_int<-281474976710656LL, -1LL>;
    // [-2^48, 2^48], basis i64
    using sym48 = bounded_int<-281474976710656LL, 281474976710656LL>;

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
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<neg48> dist {};
        failures += report("bounded_int<-2^48, -1>, default range, std::ranlux24_base", draw(dist, eng, n), n);
    }
    {
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<sym48> dist {sym48{-281474976710656LL}, sym48{-1LL}};
        failures += report("bounded_int<-2^48, 2^48>, range [-2^48, -1], std::ranlux24_base", draw(dist, eng, n), n);
    }

    // Controls: an engine whose number of values is not a root of the range size, and a range with one more value
    {
        std::mt19937 eng {42};
        const boost::random::uniform_int_distribution<band48> dist {};
        control_failures += control("band48 with std::mt19937", draw(dist, eng, n));
    }
    {
        std::mt19937_64 eng {42};
        const boost::random::uniform_int_distribution<neg48> dist {};
        control_failures += control("neg48 with std::mt19937_64", draw(dist, eng, n));
    }
    {
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<wide50> dist {wide50{281474976710656ULL}, wide50{562949953421312ULL}};
        control_failures += control("wide50, range [2^48, 2^49], std::ranlux24_base", draw(dist, eng, n));
    }
    {
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<sym48> dist {sym48{-281474976710656LL}, sym48{0LL}};
        control_failures += control("sym48, range [-2^48, 0], std::ranlux24_base", draw(dist, eng, n));
    }

    if (control_failures != 0)
    {
        // The controls must hold for the report above to mean what it says
        return 2;
    }

    return failures == 0 ? 0 : 1;
}
