// H1: uniform_int_distribution on 128-bit bases and wide signed ranges
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include <random>
#include <cstdio>
#include <string>
#include <set>
#include <cmath>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
using boost::int128::uint128;
using boost::int128::int128;

static int failures {};

static big z_of(const uint128 v) { return (big{v.high} << 64) | big{v.low}; }
static big z_of(const int128 v)
{
    big r {(big{static_cast<std::uint64_t>(v.high)} << 64) | big{v.low}};
    if ((v.high >> 63) != 0) { r -= (big{1} << 128); }
    return r;
}
template <class B> requires std::is_integral_v<B>
static big z_of(const B v) { return big{v}; }

template <class T>
static big z(const T v) { return z_of(static_cast<boost::safe_numbers::detail::underlying_type_t<T>>(v)); }

template <class T, class Eng>
static void run(const char* name, const T a, const T b, Eng& eng, const int n, const bool use_default)
{
    boost::random::uniform_int_distribution<T> dist = use_default ? boost::random::uniform_int_distribution<T>{} : boost::random::uniform_int_distribution<T>{a, b};
    const big za {z(dist.a())}, zb {z(dist.b())};
    if (za != z(a) || zb != z(b))
    {
        std::printf("VIOLATION: %s: a()/b() = %s/%s, want %s/%s\n", name, za.str().c_str(), zb.str().c_str(), z(a).str().c_str(), z(b).str().c_str());
        ++failures;
    }
    big lo {zb}, hi {za};
    int out {};
    std::set<big> seen;
    const big width {zb - za + 1};
    // bucket counts over 8 equal buckets
    long buckets[8] {};
    for (int i {}; i < n; ++i)
    {
        big v;
        try { v = z(dist(eng)); }
        catch (const std::exception& e) { std::printf("VIOLATION: %s: draw threw %s\n", name, e.what()); ++failures; return; }
        if (v < za || v > zb)
        {
            if (out < 3) { std::printf("VIOLATION: %s: draw %s outside [%s, %s]\n", name, v.str().c_str(), za.str().c_str(), zb.str().c_str()); }
            ++out;
        }
        if (v < lo) { lo = v; }
        if (v > hi) { hi = v; }
        if (seen.size() < 5000) { seen.insert(v); }
        const big idx {((v - za) * 8) / width};
        if (idx >= 0 && idx < 8) { ++buckets[static_cast<int>(idx)]; }
    }
    if (out) { ++failures; }
    // uniformity sanity: each bucket should hold n/8 +- 6 sigma when width >= 8
    bool skew {false};
    if (width >= 8)
    {
        const double exp {n / 8.0};
        const double sig {std::sqrt(n * (1.0/8) * (7.0/8))};
        for (const auto c : buckets) { if (std::fabs(c - exp) > 6 * sig + (width < 64 ? exp : 0)) { skew = true; } }
    }
    else
    {
        if (big{seen.size()} != width) { skew = true; }
    }
    if (skew)
    {
        std::printf("VIOLATION: %s: skewed: buckets", name);
        for (const auto c : buckets) { std::printf(" %ld", c); }
        std::printf(" distinct=%zu width=%s\n", seen.size(), width.str().c_str());
        ++failures;
    }
    std::printf("%-40s out=%d min=%s max=%s distinct>=%zu\n", name, out, lo.str().c_str(), hi.str().c_str(), seen.size());
}

int main()
{
    std::mt19937_64 e64 {12345};
    std::mt19937 e32 {777};
    std::minstd_rand lcg {99};
    const int n {200000};

    constexpr uint128 two100 {UINT64_C(1) << 36, 0};
    constexpr uint128 umax {UINT64_MAX, UINT64_MAX};
    constexpr int128 imax {INT64_MAX, UINT64_MAX};
    constexpr int128 imin {INT64_MIN, 0};

    run("u128 default", u128{uint128{0}}, u128{umax}, e64, n, true);
    run("u128 [0,2^100]", u128{uint128{0}}, u128{two100}, e64, n, false);
    run("u128 [2^64-5,2^64+5]", u128{uint128{0, UINT64_MAX - 4}}, u128{uint128{1, 5}}, e64, n, false);
    run("u128 [max-3,max]", u128{uint128{UINT64_MAX, UINT64_MAX - 3}}, u128{umax}, e32, n, false);
    run("u128 [7,7]", u128{uint128{7}}, u128{uint128{7}}, e32, 1000, false);
    run("u128 default mt19937", u128{uint128{0}}, u128{umax}, e32, n, true);
    run("u128 default minstd", u128{uint128{0}}, u128{umax}, lcg, n, true);

    run("i128 default", i128{imin}, i128{imax}, e64, n, true);
    run("i128 [min,0]", i128{imin}, i128{int128{0}}, e64, n, false);
    run("i128 [-5,5]", i128{int128{-5}}, i128{int128{5}}, e64, n, false);
    run("i128 [-2^100,2^100]", i128{int128{-(INT64_C(1) << 36), 0}}, i128{int128{INT64_C(1) << 36, 0}}, e64, n, false);
    run("i128 [min,min+3]", i128{imin}, i128{int128{INT64_MIN, 3}}, e32, n, false);
    run("i128 [max-3,max]", i128{int128{INT64_MAX, UINT64_MAX - 3}}, i128{imax}, e32, n, false);
    run("i128 default minstd", i128{imin}, i128{imax}, lcg, n, true);

    run("i64 default", i64{INT64_MIN}, i64{INT64_MAX}, e64, n, true);
    run("i64 default mt19937", i64{INT64_MIN}, i64{INT64_MAX}, e32, n, true);
    run("i8 default", i8{INT8_MIN}, i8{INT8_MAX}, e32, n, true);
    run("u8 default", u8{0}, u8{255}, lcg, n, true);
    run("i16 [-32768,32767]", i16{INT16_MIN}, i16{INT16_MAX}, lcg, n, false);
    run("u64 default minstd", u64{0}, u64{UINT64_MAX}, lcg, n, true);

    {
        using B = bounded_uint<uint128{0}, uint128{UINT64_C(1) << 36, 0}>;
        run("bounded_uint<0,2^100> default", B{uint128{0}}, B{two100}, e64, n, true);
        run("bounded_uint<0,2^100> [2^64-2,2^64+2]", B{uint128{0, UINT64_MAX - 1}}, B{uint128{1, 2}}, e64, n, false);
    }
    {
        using B = bounded_uint<uint128{5}, uint128{UINT64_MAX, UINT64_MAX}>;
        run("bounded_uint<5,2^128-1> default", B{uint128{5}}, B{umax}, e64, n, true);
    }
    {
        using B = bounded_int<int128{INT64_MIN, 0}, int128{INT64_MAX, UINT64_MAX}>;
        run("bounded_int<i128min,i128max> default", B{imin}, B{imax}, e64, n, true);
    }
    {
        using B = bounded_int<int128{-(INT64_C(1) << 36), 0}, int128{INT64_C(1) << 36, 0}>;
        run("bounded_int<-2^100,2^100> default", B{int128{-(INT64_C(1) << 36), 0}}, B{int128{INT64_C(1) << 36, 0}}, e64, n, true);
        run("bounded_int<-2^100,2^100> [-3,3]", B{int128{-3}}, B{int128{3}}, e32, n, false);
    }
    {
        using B = bounded_int<INT64_MIN, INT64_MAX>;
        run("bounded_int<i64min,i64max> default", B{INT64_MIN}, B{INT64_MAX}, e32, n, true);
    }
    {
        using B = bounded_int<-128, 127>;
        run("bounded_int<-128,127> default", B{std::int8_t{-128}}, B{std::int8_t{127}}, e32, n, true);
    }
    {
        using B = bounded_int<-5, 300>;
        run("bounded_int<-5,300> default", B{std::int16_t{-5}}, B{std::int16_t{300}}, lcg, n, true);
        run("bounded_int<-5,300> [-5,-4]", B{std::int16_t{-5}}, B{std::int16_t{-4}}, lcg, n, false);
    }
    {
        using B = bounded_uint<250U, 260U>;
        run("bounded_uint<250,260> default", B{std::uint16_t{250}}, B{std::uint16_t{260}}, lcg, n, true);
    }
    std::printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
