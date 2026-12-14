// H8: random-heavy arithmetic on 128-bit bounded types (the portable helpers run at runtime), cpp_int oracle
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <string>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
using boost::int128::uint128;
using boost::int128::int128;

static long g_cases {}, g_fail {};
static std::uint64_t g_rng {0x243F6A8885A308D3ULL};
static std::uint64_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return g_rng; }

static big to_big(const uint128 v) { return (big {v.high} << 64) + big {v.low}; }
static big to_big(const int128 v)
{
    big r {(big {v.high} << 64) + big {v.low}};
    if ((v.high >> 63) != 0) { r -= big {1} << 128; }
    return r;
}
template <class U>
static U from_big(const big& z)
{
    const big u {z < 0 ? big {z + (big {1} << 128)} : z};
    const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
    const auto hi {static_cast<std::uint64_t>(u >> 64)};
    if constexpr (std::numeric_limits<U>::is_signed) { return U {static_cast<std::int64_t>(hi), lo}; }
    else { return U {hi, lo}; }
}

// a value with a random bit length, biased to the frontiers
static big rand_in(const big& lo, const big& hi)
{
    const big span {hi - lo + 1};
    const unsigned bits {static_cast<unsigned>(rnd() % 129)};
    big r {(big {rnd()} << 64) + big {rnd()}};
    if (bits < 128) { r &= (big {1} << bits) - 1; }
    switch (rnd() % 6)
    {
        case 0: return lo + (r % span);
        case 1: return hi - (r % span);
        case 2: { const big v {r % span + lo}; return v; }
        case 3: { big v {r}; if (v < lo || v > hi) { v = lo + (r % span); } return v; }
        case 4: { big v {-r}; if (v < lo || v > hi) { v = hi - (r % span); } return v; }
        default: { big v {(lo + hi) / 2 + (rnd() % 2 ? r : big {-r})}; if (v < lo || v > hi) { v = lo + (r % span); } return v; }
    }
}

enum class kind { value, overflow, underflow, domain };

template <class T, class F>
static std::pair<kind, big> observe(F&& f)
{
    using U = typename T::basis_type::basis_type;
    try { const T r {f()}; return {kind::value, to_big(static_cast<U>(r))}; }
    catch (const std::overflow_error&) { return {kind::overflow, 0}; }
    catch (const std::underflow_error&) { return {kind::underflow, 0}; }
    catch (const std::domain_error&) { return {kind::domain, 0}; }
}

template <class T>
static void sweep(const char* name, const big& lo, const big& hi, const long n)
{
    using U = typename T::basis_type::basis_type;
    constexpr bool sgn {std::numeric_limits<U>::is_signed};
    const big tmin {sgn ? big {-(big {1} << 127)} : big {0}};
    const big tmax {sgn ? big {(big {1} << 127) - 1} : big {(big {1} << 128) - 1}};
    const auto classify {[&](const big& r) -> std::pair<kind, big>
    {
        if (r > tmax) { return {kind::overflow, 0}; }
        if (r < tmin) { return {kind::underflow, 0}; }
        if (r < lo || r > hi) { return {kind::domain, 0}; }
        return {kind::value, r};
    }};
    const auto check {[&](const char* op, const big& a, const big& b, const std::pair<kind, big>& want, const std::pair<kind, big>& got)
    {
        ++g_cases;
        if (want != got)
        {
            ++g_fail;
            if (g_fail < 30) { std::printf("VIOLATION: %s: %s %s %s: got kind %d value %s, want kind %d value %s\n", name, a.str().c_str(), op, b.str().c_str(), static_cast<int>(got.first), got.second.str().c_str(), static_cast<int>(want.first), want.second.str().c_str()); }
        }
    }};
    for (long i {}; i < n; ++i)
    {
        const big a {rand_in(lo, hi)};
        big b {rand_in(lo, hi)};
        // make products near the frontier common
        if (rnd() % 3 == 0 && a != 0)
        {
            const big q {(rnd() % 2 ? hi : (lo != 0 ? lo : hi)) / a + static_cast<int>(rnd() % 5) - 2};
            if (q >= lo && q <= hi) { b = q; }
        }
        const T x {sn::opaque(T {from_big<U>(a)})};
        const T y {sn::opaque(T {from_big<U>(b)})};
        check("+", a, b, classify(a + b), observe<T>([&] { return x + y; }));
        check("-", a, b, classify(a - b), observe<T>([&] { return x - y; }));
        check("*", a, b, classify(a * b), observe<T>([&] { return x * y; }));
        if (b == 0)
        {
            check("/", a, b, {kind::domain, 0}, observe<T>([&] { return x / y; }));
            check("%", a, b, {kind::domain, 0}, observe<T>([&] { return x % y; }));
        }
        else if (sgn && a == tmin && b == -1)
        {
            check("/", a, b, {kind::overflow, 0}, observe<T>([&] { return x / y; }));
            check("%", a, b, {kind::overflow, 0}, observe<T>([&] { return x % y; }));
        }
        else
        {
            check("/", a, b, classify(a / b), observe<T>([&] { return x / y; }));
            check("%", a, b, classify(a % b), observe<T>([&] { return x % y; }));
        }
        if constexpr (sgn)
        {
            check("neg", a, 0, a == tmin ? std::pair<kind, big> {kind::overflow, 0} : classify(-a), observe<T>([&] { return -x; }));
        }
        { T z {x}; check("++", a, 0, classify(a + 1), observe<T>([&] { ++z; return z; })); }
        { T z {x}; check("--", a, 0, classify(a - 1), observe<T>([&] { --z; return z; })); }
    }
}

int main(int argc, char** argv)
{
    const long n {argc > 1 ? std::atol(argv[1]) : 200000};
    const big p127 {big {1} << 127}, p128 {big {1} << 128}, p64 {big {1} << 64};
    sweep<bounded_uint<uint128 {0}, uint128 {UINT64_MAX, UINT64_MAX}>>("bu<0, 2^128-1>", 0, p128 - 1, n);
    sweep<bounded_uint<uint128 {1}, uint128 {UINT64_MAX, UINT64_MAX - 1}>>("bu<1, 2^128-2>", 1, p128 - 2, n);
    sweep<bounded_uint<uint128 {0}, uint128 {1, 0}>>("bu<0, 2^64>", 0, p64, n);
    sweep<bounded_uint<uint128 {0, 1000}, uint128 {1ULL << 36, 0}>>("bu<1000, 2^100>", 1000, big {1} << 100, n);
    sweep<bounded_int<int128 {INT64_MIN, 0}, int128 {INT64_MAX, UINT64_MAX}>>("bi<-2^127, 2^127-1>", -p127, p127 - 1, n);
    sweep<bounded_int<int128 {INT64_MIN, 1}, int128 {INT64_MAX, UINT64_MAX - 1}>>("bi<-2^127+1, 2^127-2>", -p127 + 1, p127 - 2, n);
    sweep<bounded_int<int128 {-1, 0}, int128 {1, 0}>>("bi<-2^64, 2^64>", -p64, p64, n);
    sweep<bounded_int<int128 {-(1LL << 36), 0}, int128 {0, 5}>>("bi<-2^100, 5>", -(big {1} << 100), 5, n);
    std::printf("cases=%ld failures=%ld\n", g_cases, g_fail);
    return g_fail ? 1 : 0;
}
