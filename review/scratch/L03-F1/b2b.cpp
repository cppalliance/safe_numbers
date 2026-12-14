// bounded -> bounded where the target basis is the same width or wider (HX-01 covers narrower).
#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using boost::int128::uint128;
using boost::int128::int128;

static long checks {0};
static long violations {0};
static long narrower_skipped {0};

template <class Src, class Dst>
void pair(const char* sn_, const char* dn, const big& smin, const big& smax, const big& dmin, const big& dmax, const bool is_signed)
{
    if (sizeof(Dst) < sizeof(Src))
    {
        ++narrower_skipped;
        return;
    }
    auto vals {sn::edges::int_edges_z(128, is_signed)};
    for (const big& b : {smin, smax, dmin, dmax})
    {
        vals.push_back(b); vals.push_back(b + 1); vals.push_back(b - 1);
    }
    for (const auto& v : vals)
    {
        if (v < smin || v > smax) { continue; }
        const auto x {sn::opaque(Src {so::from_z<typename Src::basis_type>(v)})};
        const bool fits {v >= dmin && v <= dmax};
        ++checks;
        bool ok {false};
        std::string got;
        try
        {
            const Dst r {static_cast<Dst>(x)};
            const big rz {so::to_z(static_cast<typename Dst::basis_type>(r))};
            got = rz.str();
            ok = fits && rz == v;
        }
        catch (const std::domain_error& e)
        {
            got = std::string {"domain_error: "} + e.what();
            ok = !fits;
        }
        catch (const std::exception& e)
        {
            got = std::string {"other: "} + e.what();
        }
        if (!ok)
        {
            ++violations;
            if (violations < 40) { std::printf("VIOLATION: static_cast<%s>(%s{%s}) -> %s (fits=%d)\n", dn, sn_, v.str().c_str(), got.c_str(), static_cast<int>(fits)); }
        }
    }
}

constexpr uint128 u128_hi {UINT64_C(0xC000000000000000), UINT64_C(0)};
constexpr uint128 u128_all {UINT64_MAX, UINT64_MAX};
constexpr uint128 u128_lo {UINT64_C(1), UINT64_C(0)};
constexpr int128 i128_lo {INT64_MIN, UINT64_C(0)};
constexpr int128 i128_hi {INT64_MAX, UINT64_MAX};

using BT1 = bounded_uint<0U, 200U>;
using BT2 = bounded_uint<50U, 255U>;
using BT3 = bounded_uint<10U, 60000U>;
using BT4 = bounded_uint<300U, 65535U>;
using BT5 = bounded_uint<0U, 4000000000U>;
using BT6 = bounded_uint<70000U, 4294967295U>;
using BT7 = bounded_uint<5ULL, 18000000000000000000ULL>;
using BT8 = bounded_uint<0ULL, UINT64_MAX>;
using BT9 = bounded_uint<uint128 {0}, u128_hi>;
using BT10 = bounded_uint<u128_lo, u128_all>;
using BT11 = bounded_int<-100, 100>;
using BT12 = bounded_int<-128, 127>;
using BT13 = bounded_int<5, 120>;
using BT14 = bounded_int<-129, 100>;
using BT15 = bounded_int<-32768, 32767>;
using BT16 = bounded_int<-40000, 40000>;
using BT17 = bounded_int<INT32_MIN, -5>;
using BT18 = bounded_int<-5000000000LL, 5000000000LL>;
using BT19 = bounded_int<INT64_MIN, INT64_MAX>;
using BT20 = bounded_int<i128_lo, i128_hi>;

#define UTYPES(X) \
    X(BT1, 0, 200) \
    X(BT2, 50, 255) \
    X(BT3, 10, 60000) \
    X(BT4, 300, 65535) \
    X(BT5, 0, big {4000000000U}) \
    X(BT6, 70000, big {4294967295U}) \
    X(BT7, 5, big {18000000000000000000ULL}) \
    X(BT8, 0, (big {1} << 64) - 1) \
    X(BT9, 0, big {3} << 126) \
    X(BT10, big {1} << 64, (big {1} << 128) - 1)

#define STYPES(X) \
    X(BT11, -100, 100) \
    X(BT12, -128, 127) \
    X(BT13, 5, 120) \
    X(BT14, -129, 100) \
    X(BT15, -32768, 32767) \
    X(BT16, -40000, 40000) \
    X(BT17, big {INT32_MIN}, -5) \
    X(BT18, big {-5000000000LL}, big {5000000000LL}) \
    X(BT19, big {INT64_MIN}, big {INT64_MAX}) \
    X(BT20, -(big {1} << 127), (big {1} << 127) - 1)

template <class Src>
void from_u(const char* sn_, const big& smin, const big& smax)
{
#define X(T, LO, HI) pair<Src, T>(sn_, #T, smin, smax, LO, HI, false);
    UTYPES(X)
#undef X
}

template <class Src>
void from_s(const char* sn_, const big& smin, const big& smax)
{
#define X(T, LO, HI) pair<Src, T>(sn_, #T, smin, smax, LO, HI, true);
    STYPES(X)
#undef X
}

int main()
{
#define X(T, LO, HI) from_u<T>(#T, LO, HI);
    UTYPES(X)
#undef X
#define X(T, LO, HI) from_s<T>(#T, LO, HI);
    STYPES(X)
#undef X
    std::printf("checks=%ld violations=%ld narrower-target pairs skipped=%ld\n", checks, violations, narrower_skipped);
    return violations != 0 ? 1 : 0;
}
