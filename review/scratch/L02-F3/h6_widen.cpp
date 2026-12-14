// H6: widening_add / widening_mul from 64 bits into the 128-bit types (mixed int128 x int64 arithmetic), cpp_int oracle
#include <boost/safe_numbers.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <random>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using big = boost::multiprecision::cpp_int;

static long long g_cases {0};
static long long g_bad {0};

template <typename T, typename W>
void run(const char* name, const std::vector<big>& vals)
{
    for (const auto& a : vals)
    {
        for (const auto& b : vals)
        {
            const T x {so::from_z<T>(sn::opaque(a))};
            const T y {so::from_z<T>(sn::opaque(b))};
            const W s {widening_add(x, y)};
            const W p {widening_mul(x, y)};
            const W s2 {add<overflow_policy::widen>(x, y)};
            const W p2 {mul<overflow_policy::widen>(x, y)};
            g_cases += 4;
            if (so::to_z(s) != a + b || so::to_z(p) != a * b || so::to_z(s2) != a + b || so::to_z(p2) != a * b)
            {
                ++g_bad;
                if (g_bad < 10)
                {
                    std::printf("MISMATCH %s a=%s b=%s sum=%s prod=%s\n", name, a.str().c_str(), b.str().c_str(), so::to_z(s).str().c_str(), so::to_z(p).str().c_str());
                }
            }
        }
    }
}

int main()
{
    std::mt19937_64 rng {99};
    std::vector<big> u, s;
    for (int k {0}; k <= 64; ++k)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            const big x {(big{1} << k) + d};
            if (x >= 0 && x < (big{1} << 64)) { u.push_back(x); }
            if (x >= -(big{1} << 63) && x < (big{1} << 63)) { s.push_back(x); }
            const big y {-x};
            if (y >= -(big{1} << 63) && y < (big{1} << 63)) { s.push_back(y); }
        }
    }
    for (int i {0}; i < 200; ++i)
    {
        const auto r {rng() >> (rng() % 64)};
        u.push_back(big{r});
        s.push_back(big{static_cast<std::int64_t>(rng()) >> (rng() % 64)});
    }
    run<u64, u128>("u64", u);
    run<i64, i128>("i64", s);
    run<sat_u64, sat_u128>("sat_u64", u);
    run<sat_i64, sat_i128>("sat_i64", s);
    std::printf("cases=%lld bad=%lld\n", g_cases, g_bad);
    return g_bad != 0;
}
