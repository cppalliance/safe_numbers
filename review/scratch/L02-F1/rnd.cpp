// L02-F1: uniform_int_distribution<u128 / i128> must return values in [a, b] (C.UTIL.RANDOM.1),
// for ranges that straddle the 64-bit limb, the sign, and the full type range, with several engines.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/random/mersenne_twister.hpp>
#include <boost/random/linear_congruential.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"

#include <cstdint>
#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

namespace
{

std::uint64_t g_cases {0};
std::uint64_t g_violations {0};

template <class T, class Engine>
void run(const char* tn, const char* en, Engine& eng, const big& a, const big& b, const int draws)
{
    boost::random::uniform_int_distribution<T> dist {so::from_z<T>(a), so::from_z<T>(b)};
    if (so::to_z(dist.a()) != a || so::to_z(dist.b()) != b || so::to_z(dist.min()) != a || so::to_z(dist.max()) != b)
    {
        ++g_violations;
        std::printf("VIOLATION: %s %s: a()/b() do not return the constructor arguments for [%s, %s]\n", tn, en,
                    a.str().c_str(), b.str().c_str());
    }
    big lo_seen {b};
    big hi_seen {a};
    int bad_here {0};
    big first_bad {0};
    for (int i {0}; i < draws; ++i)
    {
        ++g_cases;
        const big v {so::to_z(dist(eng))};
        if (v < a || v > b)
        {
            ++g_violations;
            ++bad_here;
            if (bad_here == 1)
            {
                first_bad = v;
            }
        }
        if (v < lo_seen) { lo_seen = v; }
        if (v > hi_seen) { hi_seen = v; }
    }
    if (bad_here != 0)
    {
        std::printf("VIOLATION: %s %s: %d of %d draws outside [%s, %s], first %s\n", tn, en, bad_here, draws,
                    a.str().c_str(), b.str().c_str(), first_bad.str().c_str());
    }
    // Spread check (not a contract clause, a sanity signal): with 4000 draws the observed span
    // should exceed half of the requested width unless the range is tiny.
    const big width {b - a};
    if (draws >= 4000 && width > 16 && (hi_seen - lo_seen) * 2 < width)
    {
        std::printf("NOTE: %s %s: [%s, %s] draws only span [%s, %s]\n", tn, en, a.str().c_str(), b.str().c_str(),
                    lo_seen.str().c_str(), hi_seen.str().c_str());
    }
}

template <class T>
void run_type(const char* tn, const bool is_signed)
{
    const big one {1};
    const big lo {is_signed ? big {-(one << 127)} : big {0}};
    const big hi {is_signed ? big {(one << 127) - 1} : big {(one << 128) - 1}};
    std::vector<std::pair<big, big>> ranges {};
    const auto put = [&](const big& a, const big& b)
    {
        if (a >= lo && b <= hi && a <= b)
        {
            ranges.emplace_back(a, b);
        }
    };
    put(lo, hi);
    put(lo, lo);
    put(hi, hi);
    put(lo, lo + 1);
    put(hi - 1, hi);
    put(lo + 1, hi);
    put(lo, hi - 1);
    put(lo + 1, hi - 1);
    put(0, hi);
    put(lo, 0);
    put(-1, 0);
    put(-1, 1);
    put(0, 1);
    for (const int k : {1, 8, 31, 32, 33, 63, 64, 65, 96, 100, 126, 127})
    {
        const big p {one << k};
        put(0, p);
        put(0, p - 1);
        put(0, p + 1);
        put(p - 1, p);
        put(p - 3, p + 3);
        put(p, 2 * p - 1);
        put(-p, p);
        put(-p, p - 1);
        put(-p - 1, -p + 1);
        put(-p, 0);
        put(-p + 1, -1);
        put(hi - p, hi);
        put(lo, lo + p);
        put(hi - p + 1, hi);
        put(lo + p, hi - p);
    }
    put(big {1000000007ULL}, (one << 100) + 12345);
    put(-((one << 100) + 7), big {1000003ULL});
    std::printf("%s: %zu ranges\n", tn, ranges.size());
    std::mt19937 e1 {1};
    std::mt19937_64 e2 {2};
    std::minstd_rand e3 {3};
    boost::random::mt19937 e4 {4};
    boost::random::mt19937_64 e5 {5};
    boost::random::minstd_rand e6 {6};
    std::ranlux24_base e7 {7};
    for (const auto& [a, b] : ranges)
    {
        run<T>(tn, "std::mt19937", e1, a, b, 4000);
        run<T>(tn, "std::mt19937_64", e2, a, b, 4000);
        run<T>(tn, "std::minstd_rand", e3, a, b, 4000);
        run<T>(tn, "boost::mt19937", e4, a, b, 4000);
        run<T>(tn, "boost::mt19937_64", e5, a, b, 4000);
        run<T>(tn, "boost::minstd_rand", e6, a, b, 4000);
        run<T>(tn, "std::ranlux24_base", e7, a, b, 4000);
    }
}

} // namespace

int main()
{
    run_type<u128>("u128", false);
    run_type<i128>("i128", true);
    std::printf("rnd: cases=%llu violations=%llu\n", static_cast<unsigned long long>(g_cases),
                static_cast<unsigned long long>(g_violations));
    return g_violations != 0 ? 1 : 0;
}
