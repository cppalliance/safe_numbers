// H3: uniform_int_distribution<u128 / i128> under sanitizers (range arithmetic, stream I/O)
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/random/mersenne_twister.hpp>
#include <boost/random/linear_congruential.hpp>
#include <boost/random/ranlux.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/adapt.hpp"
#include <random>
#include <sstream>
#include <cstdio>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using big = boost::multiprecision::cpp_int;

static long long g_cases {0};
static long long g_bad {0};

template <typename T, typename Engine>
void run(const char* tn, const char* en, const std::vector<std::pair<big, big>>& ranges, int draws)
{
    Engine eng {12345U};
    for (const auto& [lo, hi] : ranges)
    {
        const T a {so::from_z<T>(lo)};
        const T b {so::from_z<T>(hi)};
        boost::random::uniform_int_distribution<T> d {a, b};
        using param_t = typename boost::random::uniform_int_distribution<T>::param_type;
        const param_t p {a, b};
        boost::random::uniform_int_distribution<T> d2 {};
        for (int i {0}; i < draws; ++i)
        {
            const big v {so::to_z(d(eng))};
            const big w {so::to_z(d2(eng, p))};
            ++g_cases;
            if (v < lo || v > hi || w < lo || w > hi)
            {
                // the 2^64 / 2^96 cells are L02-F1-02; count others only
                const big n {hi - lo + 1};
                if (n != (big{1} << 64) && n != (big{1} << 96) && n != (big{1} << 32) && n != (big{1} << 48) && n != (big{1} << 24) && n != (big{1} << 72))
                {
                    ++g_bad;
                    if (g_bad < 10)
                    {
                        std::printf("OUT OF RANGE %s %s [%s, %s] -> %s / %s\n", tn, en, lo.str().c_str(), hi.str().c_str(), v.str().c_str(), w.str().c_str());
                    }
                }
            }
        }
        // stream round trip of the distribution
        std::stringstream ss;
        ss << d;
        boost::random::uniform_int_distribution<T> d3 {};
        ss >> d3;
        if (!(d3 == d) || so::to_z(d3.a()) != lo || so::to_z(d3.b()) != hi)
        {
            ++g_bad;
            std::printf("STREAM ROUND TRIP %s [%s, %s] -> text '%s' read [%s, %s] fail=%d\n", tn, lo.str().c_str(), hi.str().c_str(), ss.str().c_str(),
                        so::to_z(d3.a()).str().c_str(), so::to_z(d3.b()).str().c_str(), (int)ss.fail());
        }
    }
}

std::vector<std::pair<big, big>> uranges()
{
    const big M {(big{1} << 128) - 1};
    std::vector<std::pair<big, big>> r;
    r.push_back({0, M});
    r.push_back({1, M});
    r.push_back({0, M - 1});
    r.push_back({M, M});
    r.push_back({0, 0});
    r.push_back({M - 1, M});
    for (int k : {1, 7, 31, 32, 33, 63, 64, 65, 95, 96, 97, 126, 127})
    {
        const big p {big{1} << k};
        r.push_back({0, p});
        r.push_back({0, p - 2});
        r.push_back({M - p, M});
        r.push_back({p + 3, p + 9});
        r.push_back({(big{1} << 64) - p % (big{1} << 64) , (big{1} << 64) + p});
    }
    return r;
}

std::vector<std::pair<big, big>> iranges()
{
    const big MX {(big{1} << 127) - 1};
    const big MN {-(big{1} << 127)};
    std::vector<std::pair<big, big>> r;
    r.push_back({MN, MX});
    r.push_back({MN + 1, MX});
    r.push_back({MN, MX - 1});
    r.push_back({MN, MN});
    r.push_back({MX, MX});
    r.push_back({MN, MN + 1});
    r.push_back({MN, 0});
    r.push_back({MN, -1});
    r.push_back({0, MX});
    r.push_back({-1, MX});
    r.push_back({-1, 0});
    r.push_back({-1, 1});
    for (int k : {1, 7, 31, 32, 33, 63, 64, 65, 95, 96, 97, 125, 126})
    {
        const big p {big{1} << k};
        r.push_back({-p, p});
        r.push_back({-p, p - 2});
        r.push_back({MN, MN + p});
        r.push_back({MX - p, MX});
        r.push_back({-p - 3, -p + 3});
        r.push_back({-3, p});
    }
    return r;
}

template <typename U, typename I>
void all(const char* un, const char* in, int draws)
{
    const auto ur {uranges()};
    const auto ir {iranges()};
    run<U, std::mt19937>(un, "std::mt19937", ur, draws);
    run<U, std::mt19937_64>(un, "std::mt19937_64", ur, draws);
    run<U, std::minstd_rand>(un, "std::minstd_rand", ur, draws);
    run<U, std::ranlux24_base>(un, "std::ranlux24_base", ur, draws);
    run<U, std::ranlux48_base>(un, "std::ranlux48_base", ur, draws);
    run<U, boost::random::mt19937>(un, "boost mt19937", ur, draws);
    run<U, boost::random::mt19937_64>(un, "boost mt19937_64", ur, draws);
    run<U, boost::random::minstd_rand>(un, "boost minstd_rand", ur, draws);
    run<U, boost::random::rand48>(un, "boost rand48", ur, draws);
    run<I, std::mt19937>(in, "std::mt19937", ir, draws);
    run<I, std::mt19937_64>(in, "std::mt19937_64", ir, draws);
    run<I, std::minstd_rand>(in, "std::minstd_rand", ir, draws);
    run<I, std::ranlux24_base>(in, "std::ranlux24_base", ir, draws);
    run<I, std::ranlux48_base>(in, "std::ranlux48_base", ir, draws);
    run<I, boost::random::mt19937>(in, "boost mt19937", ir, draws);
    run<I, boost::random::mt19937_64>(in, "boost mt19937_64", ir, draws);
    run<I, boost::random::minstd_rand>(in, "boost minstd_rand", ir, draws);
    run<I, boost::random::rand48>(in, "boost rand48", ir, draws);
}

int main(int argc, char** argv)
{
    const int draws {argc > 1 ? std::atoi(argv[1]) : 300};
    all<u128, i128>("u128", "i128", draws);
    all<sat_u128, sat_i128>("sat_u128", "sat_i128", draws);
    std::printf("cases=%lld bad=%lld\n", g_cases, g_bad);
    return g_bad != 0;
}
