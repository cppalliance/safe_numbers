// L06-F1-02 minimized by the validator. No harness headers.
// std::ranlux24_base has 2^24 values (0 .. 16777215). Both ranges below hold 2^48 = (2^24)^2 values.
// Seed 42 gives e1 = 3513247, e2 = 6126184 (fixed by the C++ standard's definition of the engine).
// Exit 1 and "VIOLATION" when a draw leaves [a, b] or throws; exit 0 when the contract holds.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/random.hpp>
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
    auto bad {0};

    // (A) Range [2^48, 2^49 - 1] inside the wider domain [0, 2^50]: the draw must lie in [lo, hi]
    {
        using wide = bounded_uint<0ULL, 1125899906842624ULL>;
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<wide> dist {wide{lo}, wide{hi}};
        const auto v {static_cast<std::uint64_t>(dist(eng))};

        if (v < lo || v > hi)
        {
            // 102780315736991 == 3513247 + 6126184 * 2^24: the engine digits with the lower bound not added
            std::printf("VIOLATION: (A) draw %" PRIu64 " is outside [%" PRIu64 ", %" PRIu64 "]%s\n", v, lo, hi,
                        v == 102780315736991ULL ? " (== e1 + e2 * 2^24, lower bound not added)" : "");
            bad = 1;
        }
    }

    // (B) Default-constructed distribution of bounded_uint<2^48, 2^49 - 1>: the draw must not throw
    {
        using band = bounded_uint<281474976710656ULL, 562949953421311ULL>;
        std::ranlux24_base eng {42};
        const boost::random::uniform_int_distribution<band> dist {};

        try
        {
            const auto v {static_cast<std::uint64_t>(dist(eng))};

            if (v < lo || v > hi)
            {
                std::printf("VIOLATION: (B) draw %" PRIu64 " is outside the declared bounds\n", v);
                bad = 1;
            }
        }
        catch (const std::domain_error& e)
        {
            std::printf("VIOLATION: (B) default-range draw threw std::domain_error: %s\n", e.what());
            bad = 1;
        }
    }

    return bad;
}
