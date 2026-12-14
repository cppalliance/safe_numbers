// H13: long random chains of operations on one bounded object against an exact model (seeded random driver).
// No sn::opaque: the optimizer sees the whole chain and the domain assumption of every read.
#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;
using wide = __int128;

static long g_steps {}, g_fail {}, g_throws {};
static std::uint64_t g_rng {};
static std::uint64_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return g_rng; }

enum class kind { value, overflow, underflow, domain };

template <class U>
static kind classify(const wide r, const wide lo, const wide hi)
{
    if (r > static_cast<wide>(std::numeric_limits<U>::max())) { return kind::overflow; }
    if (r < static_cast<wide>(std::numeric_limits<U>::min())) { return kind::underflow; }
    if (r < lo || r > hi) { return kind::domain; }
    return kind::value;
}

static wide pick(const wide lo, const wide hi)
{
    const unsigned __int128 span {static_cast<unsigned __int128>(hi - lo) + 1};
    const unsigned __int128 r {(static_cast<unsigned __int128>(rnd()) << 64) | rnd()};
    switch (rnd() % 8)
    {
        case 0: return lo;
        case 1: return hi;
        case 2: { const wide v {static_cast<wide>(rnd() % 4)}; return (v >= lo && v <= hi) ? v : lo + static_cast<wide>(r % span); }
        case 3: { const wide v {-static_cast<wide>(rnd() % 4)}; return (v >= lo && v <= hi) ? v : lo + static_cast<wide>(r % span); }
        case 4: { const wide v {lo + static_cast<wide>(rnd() % 8)}; return v <= hi ? v : hi; }
        case 5: { const wide v {hi - static_cast<wide>(rnd() % 8)}; return v >= lo ? v : lo; }
        default: return lo + static_cast<wide>(r % span);
    }
}

template <class T>
[[gnu::noinline]] static void chain(const char* name, const wide lo, const wide hi, const long steps, const std::uint64_t seed)
{
    using U = typename T::basis_type::basis_type;
    constexpr bool sgn {std::numeric_limits<U>::is_signed};
    const wide tmin {std::numeric_limits<U>::min()};
    g_rng = seed;
    wide m {pick(lo, hi)};
    T x {static_cast<U>(m)};
    for (long i {}; i < steps; ++i)
    {
        ++g_steps;
        const wide b {pick(lo, hi)};
        const T y {static_cast<U>(b)};
        const unsigned op {static_cast<unsigned>(rnd() % (sgn ? 13 : 12))};
        wide r {};
        kind want {kind::value};
        bool mul_over {false};
        switch (op)
        {
            case 0: case 1: r = m + b; want = classify<U>(r, lo, hi); break;
            case 2: case 3: r = m - b; want = classify<U>(r, lo, hi); break;
            case 4: case 5: mul_over = __builtin_mul_overflow(m, b, &r); want = mul_over ? kind::overflow : classify<U>(r, lo, hi); break;
            case 6: case 7:
                if (b == 0) { want = kind::domain; }
                else if (sgn && m == tmin && b == -1) { want = kind::overflow; }
                else { r = (op == 6) ? m / b : m % b; want = classify<U>(r, lo, hi); }
                break;
            case 8: case 9: r = m + 1; want = classify<U>(r, lo, hi); break;
            case 10: case 11: r = m - 1; want = classify<U>(r, lo, hi); break;
            default: if (m == tmin) { want = kind::overflow; } else { r = -m; want = classify<U>(r, lo, hi); } break;
        }
        kind got {kind::value};
        wide ret {};
        bool has_ret {false};
        try
        {
            switch (op)
            {
                case 0: x += y; break;
                case 1: x = x + y; break;
                case 2: x -= y; break;
                case 3: x = x - y; break;
                case 4: x *= y; break;
                case 5: x = x * y; break;
                case 6: x /= y; break;
                case 7: x = x % y; break;
                case 8: ++x; break;
                case 9: { const T old {x++}; ret = static_cast<wide>(static_cast<U>(old)); has_ret = true; break; }
                case 10: --x; break;
                case 11: { const T old {x--}; ret = static_cast<wide>(static_cast<U>(old)); has_ret = true; break; }
                default:
                    if constexpr (sgn) { x = -x; }
                    break;
            }
        }
        catch (const std::overflow_error&) { got = kind::overflow; }
        catch (const std::underflow_error&) { got = kind::underflow; }
        catch (const std::domain_error&) { got = kind::domain; }
        const wide now {static_cast<wide>(static_cast<U>(x))};
        const wide expect_now {want == kind::value ? r : m};
        if (got != want || now != expect_now || (has_ret && got == kind::value && ret != m))
        {
            ++g_fail;
            if (g_fail < 30)
            {
                std::printf("VIOLATION: %s step %ld op %u: model %lld operand %lld: outcome %d (want %d), object %lld (want %lld)\n", name, i, op,
                            static_cast<long long>(m), static_cast<long long>(b), static_cast<int>(got), static_cast<int>(want),
                            static_cast<long long>(now), static_cast<long long>(expect_now));
            }
        }
        if (got != kind::value) { ++g_throws; }
        m = now;
        if (m < lo || m > hi) { std::printf("VIOLATION: %s object left its domain\n", name); ++g_fail; return; }
        // now and then restart from a fresh value so the chain does not sit on one bound
        if (rnd() % 64 == 0) { m = pick(lo, hi); x = T {static_cast<U>(m)}; }
    }
}

int main(int argc, char** argv)
{
    const long n {argc > 1 ? std::atol(argv[1]) : 400000};
    const std::uint64_t seed {argc > 2 ? std::strtoull(argv[2], nullptr, 0) : 0x51ED270B0BULL};
    chain<bounded_uint<0U, 255U>>("bu<0,255>", 0, 255, n, seed + 1);
    chain<bounded_uint<0U, 100U>>("bu<0,100>", 0, 100, n, seed + 2);
    chain<bounded_uint<10U, 200U>>("bu<10,200>", 10, 200, n, seed + 3);
    chain<bounded_uint<1U, 31U>>("bu<1,31>", 1, 31, n, seed + 4);
    chain<bounded_uint<250U, 260U>>("bu<250,260>", 250, 260, n, seed + 5);
    chain<bounded_uint<0U, 65535U>>("bu<0,65535>", 0, 65535, n, seed + 6);
    chain<bounded_uint<0U, 100000U>>("bu<0,100000>", 0, 100000, n, seed + 7);
    chain<bounded_uint<1U, 4294967295U>>("bu<1,2^32-1>", 1, 4294967295LL, n, seed + 8);
    chain<bounded_uint<0ULL, UINT64_MAX>>("bu<0,2^64-1>", 0, static_cast<wide>(UINT64_MAX), n, seed + 9);
    chain<bounded_uint<5ULL, 10000000000ULL>>("bu<5,10^10>", 5, 10000000000LL, n, seed + 10);
    chain<bounded_int<-128, 127>>("bi<-128,127>", -128, 127, n, seed + 11);
    chain<bounded_int<-100, 100>>("bi<-100,100>", -100, 100, n, seed + 12);
    chain<bounded_int<-5, -1>>("bi<-5,-1>", -5, -1, n, seed + 13);
    chain<bounded_int<-128, 0>>("bi<-128,0>", -128, 0, n, seed + 14);
    chain<bounded_int<-300, 200>>("bi<-300,200>", -300, 200, n, seed + 15);
    chain<bounded_int<-32768, 32767>>("bi<-32768,32767>", -32768, 32767, n, seed + 16);
    chain<bounded_int<INT32_MIN, INT32_MAX>>("bi<i32>", INT32_MIN, INT32_MAX, n, seed + 17);
    chain<bounded_int<-100000, 1000000>>("bi<-10^5,10^6>", -100000, 1000000, n, seed + 18);
    chain<bounded_int<INT64_MIN, INT64_MAX>>("bi<i64>", INT64_MIN, INT64_MAX, n, seed + 19);
    chain<bounded_int<INT64_MIN + 1, 1000LL>>("bi<i64min+1,1000>", static_cast<wide>(INT64_MIN) + 1, 1000, n, seed + 20);
    std::printf("steps=%ld throws=%ld failures=%ld\n", g_steps, g_throws, g_fail);
    return g_fail ? 1 : 0;
}
