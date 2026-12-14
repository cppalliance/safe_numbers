// L02-F1-02: uniform_int_distribution<u128 / i128> returns values outside [a, b].
//
// C.UTIL.RANDOM.1: every generated value v satisfies a() <= v <= b().
// With std::mt19937 (a 32-bit engine, named in doc/modules/ROOT/pages/random.adoc:14) and a range
// of exactly 2^64 values, every draw comes back without the lower bound added.
// Values are checked through the .high / .low words only.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>

#include <cstdint>
#include <cstdio>
#include <random>

using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;

namespace
{

constexpr int draws {1000};

// u128 in [2^64, 2^65 - 1] <=> high word == 1.
template <class Engine>
int unsigned_case(const char* engine_name, Engine& eng, const bool expect_clean)
{
    const u128 lo {U {1U, 0U}};
    const u128 hi {U {1U, UINT64_MAX}};
    boost::random::uniform_int_distribution<u128> dist {lo, hi};
    auto bad {0};
    U first {};
    for (int i {0}; i < draws; ++i)
    {
        const auto v {static_cast<U>(dist(eng))};
        if (v.high != 1U)
        {
            if (bad == 0)
            {
                first = v;
            }
            ++bad;
        }
    }
    if (bad != 0)
    {
        std::printf("VIOLATION: uniform_int_distribution<u128>(2^64, 2^65 - 1) with %s: %d of %d draws are outside "
                    "[18446744073709551616, 36893488147419103231]; first: high=0x%016llx low=0x%016llx (= %llu)\n",
                    engine_name, bad, draws, static_cast<unsigned long long>(first.high),
                    static_cast<unsigned long long>(first.low), static_cast<unsigned long long>(first.low));
    }
    else if (!expect_clean)
    {
        std::printf("note: %s: all %d draws in range\n", engine_name, draws);
    }
    return bad;
}

// i128 in [-2^63, 2^63 - 1] <=> the value is the sign extension of its low word.
template <class Engine>
int signed_case(const char* engine_name, Engine& eng)
{
    const i128 lo {I {-1, UINT64_C(0x8000000000000000)}};
    const i128 hi {I {0, UINT64_C(0x7FFFFFFFFFFFFFFF)}};
    boost::random::uniform_int_distribution<i128> dist {lo, hi};
    auto bad {0};
    I first {};
    for (int i {0}; i < draws; ++i)
    {
        const auto v {static_cast<I>(dist(eng))};
        const auto in_range {(v.high == 0 && v.low <= UINT64_C(0x7FFFFFFFFFFFFFFF)) ||
                             (v.high == -1 && v.low >= UINT64_C(0x8000000000000000))};
        if (!in_range)
        {
            if (bad == 0)
            {
                first = v;
            }
            ++bad;
        }
    }
    if (bad != 0)
    {
        std::printf("VIOLATION: uniform_int_distribution<i128>(-2^63, 2^63 - 1) with %s: %d of %d draws are outside "
                    "[-9223372036854775808, 9223372036854775807]; first: high=0x%016llx low=0x%016llx (= %llu)\n",
                    engine_name, bad, draws, static_cast<unsigned long long>(static_cast<std::uint64_t>(first.high)),
                    static_cast<unsigned long long>(first.low), static_cast<unsigned long long>(first.low));
    }
    return bad;
}

// The same defect on a 64-bit type: 2^48 values with the 24-bit engine std::ranlux24_base.
int narrow_case()
{
    std::ranlux24_base eng {42};
    const u64 lo {UINT64_C(1) << 48};
    const u64 hi {(UINT64_C(1) << 49) - 1U};
    boost::random::uniform_int_distribution<u64> dist {lo, hi};
    auto bad {0};
    std::uint64_t first {0};
    for (int i {0}; i < draws; ++i)
    {
        const auto v {static_cast<std::uint64_t>(dist(eng))};
        if (v < (UINT64_C(1) << 48) || v > (UINT64_C(1) << 49) - 1U)
        {
            if (bad == 0)
            {
                first = v;
            }
            ++bad;
        }
    }
    if (bad != 0)
    {
        std::printf("VIOLATION: uniform_int_distribution<u64>(2^48, 2^49 - 1) with std::ranlux24_base: %d of %d draws "
                    "are outside [281474976710656, 562949953421311]; first: %llu\n",
                    bad, draws, static_cast<unsigned long long>(first));
    }
    return bad;
}

// Controls: one more value in the range, and a 64-bit engine on the failing range, stay inside.
int controls()
{
    auto bad {0};
    {
        std::mt19937 eng {42};
        boost::random::uniform_int_distribution<u128> dist {u128 {U {1U, 0U}}, u128 {U {2U, 0U}}};
        for (int i {0}; i < draws; ++i)
        {
            const auto v {static_cast<U>(dist(eng))};
            if (!(v.high == 1U || (v.high == 2U && v.low == 0U)))
            {
                ++bad;
            }
        }
    }
    {
        std::mt19937_64 eng {42};
        bad += unsigned_case("std::mt19937_64", eng, true);
    }
    if (bad != 0)
    {
        std::printf("VIOLATION: control: a draw of uniform_int_distribution<u128>(2^64, 2^65) with std::mt19937, or of "
                    "(2^64, 2^65 - 1) with std::mt19937_64, is out of range\n");
    }
    return bad;
}

} // namespace

int main()
{
    auto bad {0};
    {
        std::mt19937 eng {42};
        bad += unsigned_case("std::mt19937", eng, false);
    }
    {
        std::mt19937 eng {42};
        bad += signed_case("std::mt19937", eng);
    }
    bad += narrow_case();
    bad += controls();
    return bad != 0 ? 1 : 0;
}
