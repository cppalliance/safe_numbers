// In-range lround/llround/lrint/llrint and ilogb against an exact integer oracle (C.CMATH.INT.1).
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/opaque.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;

static long long cases {0};
static int violations {0};

// exact rounding of a finite double with |x| < 2^63: mode 0 = half away from zero, 1 = half to even
static std::int64_t exact_round(const double x, const int mode)
{
    const auto bits {std::bit_cast<std::uint64_t>(x)};
    const bool neg {(bits >> 63) != 0};
    const int be {static_cast<int>((bits >> 52) & 0x7ff)};
    const std::uint64_t frac {bits & ((1ULL << 52) - 1)};
    if (be == 0) { return 0; }                       // zero or subnormal: rounds to 0
    const std::uint64_t m {frac | (1ULL << 52)};
    const int e {be - 1075};                          // value = m * 2^e
    std::uint64_t mag {};
    if (e >= 0) { mag = m << e; }
    else if (e < -54) { mag = 0; }
    else
    {
        const int s {-e};
        const std::uint64_t ip {s >= 64 ? 0 : m >> s};
        const std::uint64_t rem {m & ((1ULL << s) - 1)};
        const std::uint64_t half {1ULL << (s - 1)};
        mag = ip;
        if (rem > half || (rem == half && (mode == 0 || (ip & 1) != 0))) { ++mag; }
    }
    return neg ? static_cast<std::int64_t>(0 - mag) : static_cast<std::int64_t>(mag);
}

template <class T>
void check(const typename T::basis_type v)
{
    ++cases;
    const double d {static_cast<double>(v)};
    const T x {sn::opaque(v)};
    const std::int64_t a {exact_round(d, 0)};
    const std::int64_t b {exact_round(d, 1)};
    const auto g1 {static_cast<std::int64_t>(lround(x))};
    const auto g2 {static_cast<std::int64_t>(llround(x))};
    const auto g3 {static_cast<std::int64_t>(lrint(x))};
    const auto g4 {static_cast<std::int64_t>(llrint(x))};
    if (g1 != a || g2 != a || g3 != b || g4 != b)
    {
        if (++violations <= 30) { std::printf("VIOLATION: %a: lround %lld llround %lld (exact %lld), lrint %lld llrint %lld (exact %lld)\n", d, (long long)g1, (long long)g2, (long long)a, (long long)g3, (long long)g4, (long long)b); }
    }
}

int main()
{
    std::mt19937_64 g {1};
    // halfway and near-halfway cases, small and large
    for (std::int64_t k {-2000}; k <= 2000; ++k)
    {
        for (const double off : {0.0, 0.5, 0.25, 0.75, 0.49999999999999994, 0.5000000000000001})
        {
            check<f64>(static_cast<double>(k) + off);
            check<f32>(static_cast<float>(k) + static_cast<float>(off));
            check<f64>(std::ldexp(static_cast<double>(k) + off, 40));
        }
    }
    for (int e {-1074}; e < 63; ++e)
    {
        for (const double m : {1.0, 1.5, 1.25, 1.75, 1.9999999999999998, 1.0000000000000002})
        {
            const double v {std::ldexp(m, e)};
            check<f64>(v); check<f64>(-v);
            if (e > -150) { check<f32>(static_cast<float>(v)); check<f32>(-static_cast<float>(v)); }
        }
    }
    for (long long i {0}; i < 20000000; ++i)
    {
        const std::uint64_t r {g()};
        // random double with |x| < 2^63
        const std::uint64_t be {(r >> 52) % 1086};   // biased exponent 0 .. 1085 (2^62 max)
        const double v {std::bit_cast<double>((r & 0x800fffffffffffffULL) | (be << 52))};
        check<f64>(v);
        const std::uint32_t r32 {static_cast<std::uint32_t>(g())};
        const std::uint32_t be32 {(r32 >> 23) % 190};  // up to 2^62
        check<f32>(std::bit_cast<float>((r32 & 0x807fffffU) | (be32 << 23)));
    }
    std::printf("lround family: cases %lld violations %d\n", cases, violations);

    // ilogb on every f32 pattern
    long long ic {0};
    for (std::uint64_t b {0}; b <= 0xffffffffULL; ++b)
    {
        const auto u {static_cast<std::uint32_t>(b)};
        const std::uint32_t be {(u >> 23) & 0xff};
        const std::uint32_t fr {u & 0x7fffff};
        const bool err {be == 0xff || (be == 0 && fr == 0)};
        if ((b & 0xff) != 0 && err) { continue; }     // sample the error inputs (exceptions are slow)
        ++ic;
        int want {};
        if (!err) { want = be != 0 ? static_cast<int>(be) - 127 : -118 - std::countl_zero(fr); }
        try
        {
            const auto r {static_cast<std::int32_t>(ilogb(f32 {sn::opaque(std::bit_cast<float>(u))}))};
            if (err || r != want) { if (++violations <= 40) { std::printf("VIOLATION: ilogb bits 0x%x returned %d, expected %s %d\n", u, r, err ? "domain_error" : "", want); } }
        }
        catch (const std::domain_error&)
        {
            if (!err) { if (++violations <= 40) { std::printf("VIOLATION: ilogb bits 0x%x threw\n", u); } }
        }
    }
    std::printf("ilogb f32: cases %lld, violations total %d\n", ic, violations);
    return violations == 0 ? 0 : 1;
}
