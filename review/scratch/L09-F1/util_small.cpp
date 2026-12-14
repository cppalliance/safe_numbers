// L09-F1 H3: bit, integer-utility and numeric functions on 8, 16 and 32 bits against references
// written in 64-bit builtin arithmetic (exact for every intermediate here).
//
//   util_small unary8_16    every value of u8/u16 (and sat_/handler forms of u8), every unary function
//   util_small unary32      every value of u32, every unary function (threads)
//   util_small rot          rotl/rotr against std::rotl/std::rotr
//   util_small binary8      every pair of u8/i8 (and sat_ forms), every binary function
//   util_small binary16     every pair of u16/i16, every binary function (threads)
//
// Inputs of findings already filed are skipped: gcd/lcm with a MIN operand or an lcm that does
// not fit (L04-F3-01), the terminate set of abs_diff/div_ceil/next_multiple_of (L05-F2-05),
// bit_ceil with a result that does not fit (documented), the rotation count INT_MIN (L04-F3-02).

#include <boost/safe_numbers.hpp>

#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"

#include <atomic>
#include <bit>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

using namespace boost::safe_numbers;

namespace
{

std::atomic<long long> g_cases {0};
std::atomic<long long> g_bad {0};
std::mutex g_io {};

void report(const char* type, const char* fn, const long long a, const long long b, const long long got, const long long want)
{
    const auto n {++g_bad};
    if (n <= 80)
    {
        const std::lock_guard<std::mutex> lock {g_io};
        std::printf("VIOLATION: %s %s(%lld, %lld): got %lld, expected %lld\n", type, fn, a, b, got, want);
    }
}

void report_s(const char* type, const char* fn, const long long a, const long long b, const std::string& what)
{
    const auto n {++g_bad};
    if (n <= 80)
    {
        const std::lock_guard<std::mutex> lock {g_io};
        std::printf("VIOLATION: %s %s(%lld, %lld): %s\n", type, fn, a, b, what.c_str());
    }
}

// ---------------- references (uint64_t / int64_t arithmetic) ----------------

constexpr std::uint64_t ref_isqrt(const std::uint64_t n)
{
    // n < 2^32 here: binary search for the largest r with r * r <= n
    std::uint64_t lo {0};
    std::uint64_t hi {65536};
    while (hi - lo > 1)
    {
        const std::uint64_t mid {(lo + hi) / 2};
        if (mid * mid <= n)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }
    return lo;
}

constexpr int ref_ilog(std::uint64_t n, const std::uint64_t base)
{
    int r {0};
    std::uint64_t p {base};
    while (p <= n)
    {
        p *= base; // n < 2^32, base < 2^32: p < 2^64
        ++r;
    }
    return r;
}

struct rtz_ref
{
    std::uint64_t trimmed;
    std::size_t zeros;
};

constexpr rtz_ref ref_rtz(std::uint64_t n)
{
    std::size_t z {0};
    if (n == 0)
    {
        return {0, 0};
    }
    while (n % 10 == 0)
    {
        n /= 10;
        ++z;
    }
    return {n, z};
}

constexpr bool ref_pow10(const std::uint64_t n)
{
    std::uint64_t p {1};
    while (p < n)
    {
        p *= 10;
    }
    return n != 0 && p == n;
}

template <class U>
constexpr U ref_bitswap(const U v)
{
    U r {0};
    for (int i {0}; i < std::numeric_limits<U>::digits; ++i)
    {
        if ((v >> i) & U {1})
        {
            r = static_cast<U>(r | static_cast<U>(U {1} << (std::numeric_limits<U>::digits - 1 - i)));
        }
    }
    return r;
}

template <class U>
constexpr U ref_byteswap(const U v)
{
    U r {0};
    for (std::size_t i {0}; i < sizeof(U); ++i)
    {
        r = static_cast<U>(r | static_cast<U>(static_cast<U>((v >> (8 * i)) & U {0xFF}) << (8 * (sizeof(U) - 1 - i))));
    }
    return r;
}

constexpr std::int64_t ref_gcd(std::int64_t a, std::int64_t b)
{
    a = a < 0 ? -a : a;
    b = b < 0 ? -b : b;
    while (b != 0)
    {
        const std::int64_t t {a % b};
        a = b;
        b = t;
    }
    return a;
}

// ---------------- unary ----------------

template <class T>
void unary_one(const char* type, const typename T::basis_type raw)
{
    using B = typename T::basis_type;
    constexpr int n {std::numeric_limits<B>::digits};
    const std::uint64_t v {raw};
    const T x {sn::opaque(raw)};
    long long cases {0};

    const auto chk = [&](const char* fn, const long long got, long long want) {
        ++cases;
#ifdef SN_PLANT
        want += (v == 100) ? 1 : 0; // self-check: every unary family must report at 100
#endif
        if (got != want)
        {
            report(type, fn, static_cast<long long>(v), 0, got, want);
        }
    };

    chk("isqrt", static_cast<long long>(static_cast<B>(isqrt(x))), static_cast<long long>(ref_isqrt(v)));

    const auto rt {remove_trailing_zeros(x)};
    const auto rr {ref_rtz(v)};
    chk("remove_trailing_zeros.trimmed_number", static_cast<long long>(rt.trimmed_number), static_cast<long long>(rr.trimmed));
    chk("remove_trailing_zeros.number_of_removed_zeros", static_cast<long long>(rt.number_of_removed_zeros), static_cast<long long>(rr.zeros));
    chk("is_power_10", is_power_10(x), ref_pow10(v));
    chk("is_power_2", is_power_2(x), v != 0 && (v & (v - 1)) == 0);
    chk("has_single_bit", has_single_bit(x), std::has_single_bit(raw));
    chk("bit_width", bit_width(x), static_cast<int>(std::bit_width(raw)));
    chk("bit_floor", static_cast<long long>(static_cast<B>(bit_floor(x))), static_cast<long long>(std::bit_floor(raw)));
    if (v <= (std::uint64_t {1} << (n - 1)))
    {
        chk("bit_ceil", static_cast<long long>(static_cast<B>(bit_ceil(x))), static_cast<long long>(std::bit_ceil(raw)));
    }
    chk("countl_zero", countl_zero(x), std::countl_zero(raw));
    chk("countl_one", countl_one(x), std::countl_one(raw));
    chk("countr_zero", countr_zero(x), std::countr_zero(raw));
    chk("countr_one", countr_one(x), std::countr_one(raw));
    chk("popcount", popcount(x), std::popcount(raw));
    chk("bitswap", static_cast<long long>(static_cast<B>(bitswap(x))), static_cast<long long>(ref_bitswap(raw)));
    chk("byteswap", static_cast<long long>(static_cast<B>(byteswap(x))), static_cast<long long>(ref_byteswap(raw)));
    if (v != 0)
    {
        chk("ilog2", ilog2(x), ref_ilog(v, 2));
        chk("ilog10", ilog10(x), ref_ilog(v, 10));
    }
    g_cases += cases;
}

template <class T>
void unary_zero(const char* type)
{
    using B = typename T::basis_type;
    const T zero {sn::opaque(B {0})};
    const auto must_throw = [&](const char* fn, auto&& f) {
        ++g_cases;
        try
        {
            const int r {f()};
            report_s(type, fn, 0, 0, "returned " + std::to_string(r) + ", expected std::domain_error");
        }
        catch (const std::domain_error&)
        {
        }
        catch (const std::exception& e)
        {
            report_s(type, fn, 0, 0, std::string {"threw another exception: "} + e.what());
        }
    };
    must_throw("ilog2", [&] { return ilog2(zero); });
    must_throw("ilog10", [&] { return ilog10(zero); });
}

template <class T>
void unary_all(const char* type)
{
    using B = typename T::basis_type;
    std::uint64_t v {0};
    do
    {
        unary_one<T>(type, static_cast<B>(v));
        ++v;
    } while (v <= std::numeric_limits<B>::max());
    unary_zero<T>(type);
}

void unary32()
{
    const unsigned nt {std::max(1U, std::thread::hardware_concurrency())};
    std::vector<std::thread> pool {};
    for (unsigned t {0}; t < nt; ++t)
    {
        pool.emplace_back([t, nt] {
            for (std::uint64_t v {t}; v <= UINT32_MAX; v += nt)
            {
                unary_one<u32>("u32", static_cast<std::uint32_t>(v));
            }
        });
    }
    for (auto& th : pool)
    {
        th.join();
    }
    unary_zero<u32>("u32");
}

// ---------------- rotations ----------------

template <class T>
void rot_all(const char* type, const std::uint64_t step)
{
    using B = typename T::basis_type;
    std::vector<int> counts {};
    for (int s {-300}; s <= 300; ++s)
    {
        counts.push_back(s);
    }
    for (const int s : {INT_MAX, INT_MAX - 1, INT_MIN + 1, INT_MIN + 2, 1000000007, -1000000007, 65536, -65536, 1 << 30, -(1 << 30)})
    {
        counts.push_back(s);
    }
    long long cases {0};
    const std::uint64_t count {std::numeric_limits<B>::max() / step + 1};
    for (std::uint64_t i {0}; i < count; ++i)
    {
        const std::uint64_t v {i * step};
        const B raw {static_cast<B>(v)};
        const T x {sn::opaque(raw)};
        for (const int s : counts)
        {
            cases += 2;
            const B l {static_cast<B>(rotl(x, s))};
            const B r {static_cast<B>(rotr(x, s))};
            if (l != std::rotl(raw, s))
            {
                report(type, "rotl", static_cast<long long>(v), s, static_cast<long long>(l), static_cast<long long>(std::rotl(raw, s)));
            }
            if (r != std::rotr(raw, s))
            {
                report(type, "rotr", static_cast<long long>(v), s, static_cast<long long>(r), static_cast<long long>(std::rotr(raw, s)));
            }
        }
    }
    g_cases += cases;
}

// ---------------- binary ----------------

// Exact a^b capped at cap + 1
constexpr std::uint64_t ref_ipow_capped(const std::uint64_t a, const std::uint64_t b, const std::uint64_t cap)
{
    std::uint64_t r {1};
    for (std::uint64_t i {0}; i < b; ++i)
    {
        r *= a; // r <= cap < 2^16 and a < 2^16 before the product
        if (r > cap)
        {
            return cap + 1;
        }
        if (r <= 1)
        {
            return r; // 0 or 1 stays
        }
    }
    return r;
}

// Unsigned binary functions on a throwing type T and its saturating twin ST
template <class T, class ST>
void binary_unsigned_one(const char* type, const typename T::basis_type ra, const typename T::basis_type rb, const bool throwing_ipow)
{
    using B = typename T::basis_type;
    const std::uint64_t maxv {std::numeric_limits<B>::max()};
    const std::uint64_t a {ra};
    const std::uint64_t b {rb};
    const T x {sn::opaque(ra)};
    const T y {sn::opaque(rb)};
    const ST sx {sn::opaque(ra)};
    const ST sy {sn::opaque(rb)};
    long long cases {0};

    const auto chk = [&](const char* fn, const long long got, long long want) {
        ++cases;
#ifdef SN_PLANT
        want += (a == 12 && b == 3) ? 1 : 0; // self-check: every binary family must report at (12, 3)
#endif
        if (got != want)
        {
            report(type, fn, static_cast<long long>(a), static_cast<long long>(b), got, want);
        }
    };

    chk("abs_diff", static_cast<B>(abs_diff(x, y)), static_cast<long long>(a > b ? a - b : b - a));
    chk("abs_diff(sat)", static_cast<B>(abs_diff(sx, sy)), static_cast<long long>(a > b ? a - b : b - a));
    chk("midpoint", static_cast<B>(midpoint(x, y)), static_cast<long long>(a <= b ? a + (b - a) / 2 : a - (a - b) / 2));
    chk("midpoint(sat)", static_cast<B>(midpoint(sx, sy)), static_cast<long long>(a <= b ? a + (b - a) / 2 : a - (a - b) / 2));
    chk("gcd", static_cast<B>(gcd(x, y)), ref_gcd(static_cast<std::int64_t>(a), static_cast<std::int64_t>(b)));
    {
        const std::int64_t g {ref_gcd(static_cast<std::int64_t>(a), static_cast<std::int64_t>(b))};
        const std::uint64_t l {g == 0 ? 0 : a / static_cast<std::uint64_t>(g) * b};
        if (l <= maxv)
        {
            chk("lcm", static_cast<B>(lcm(x, y)), static_cast<long long>(l));
        }
    }
    if (b != 0)
    {
        const std::uint64_t dc {a / b + (a % b != 0 ? 1 : 0)};
        chk("div_ceil", static_cast<B>(div_ceil(x, y)), static_cast<long long>(dc));
        chk("div_ceil(sat)", static_cast<B>(div_ceil(sx, sy)), static_cast<long long>(dc));
        const std::uint64_t nm {dc * b};
        if (nm <= maxv)
        {
            chk("next_multiple_of", static_cast<B>(next_multiple_of(x, y)), static_cast<long long>(nm));
        }
        // saturate: the policy's response to the failing multiplication is MAX
        chk("next_multiple_of(sat)", static_cast<B>(next_multiple_of(sx, sy)), static_cast<long long>(nm <= maxv ? nm : maxv));
    }
    if (a != 0 && b >= 2)
    {
        chk("ilog", ilog(x, y), ref_ilog(a, b));
    }
    {
        const std::uint64_t p {ref_ipow_capped(a, b, maxv)};
        chk("ipow(sat)", static_cast<B>(ipow(sx, sy)), static_cast<long long>(p <= maxv ? p : maxv));
        if (p <= maxv)
        {
            chk("ipow", static_cast<B>(ipow(x, y)), static_cast<long long>(p));
        }
        else if (throwing_ipow)
        {
            ++cases;
            try
            {
                const auto r {ipow(x, y)};
                report_s(type, "ipow", static_cast<long long>(a), static_cast<long long>(b),
                         "returned " + std::to_string(static_cast<B>(r)) + " with no error, the exact power does not fit");
            }
            catch (const std::overflow_error&)
            {
            }
            catch (const std::exception& e)
            {
                report_s(type, "ipow", static_cast<long long>(a), static_cast<long long>(b), std::string {"threw another exception: "} + e.what());
            }
        }
    }
    g_cases += cases;
}

// Signed binary functions on a throwing type T and its saturating twin ST
template <class T, class ST>
void binary_signed_one(const char* type, const typename T::basis_type ra, const typename T::basis_type rb)
{
    using B = typename T::basis_type;
    const std::int64_t minv {std::numeric_limits<B>::min()};
    const std::int64_t maxv {std::numeric_limits<B>::max()};
    const std::int64_t a {ra};
    const std::int64_t b {rb};
    const T x {sn::opaque(ra)};
    const T y {sn::opaque(rb)};
    const ST sx {sn::opaque(ra)};
    const ST sy {sn::opaque(rb)};
    long long cases {0};

    const auto chk = [&](const char* fn, const long long got, long long want) {
        ++cases;
#ifdef SN_PLANT
        want += (a == 12 && b == 3) ? 1 : 0;
#endif
        if (got != want)
        {
            report(type, fn, a, b, got, want);
        }
    };

    const std::int64_t ad {a > b ? a - b : b - a};
    if (ad <= maxv)
    {
        chk("abs_diff", static_cast<B>(abs_diff(x, y)), ad);
    }
    chk("abs_diff(sat)", static_cast<B>(abs_diff(sx, sy)), ad <= maxv ? ad : maxv);
    const std::int64_t mp {a <= b ? a + (b - a) / 2 : a - (a - b) / 2};
    chk("midpoint", static_cast<B>(midpoint(x, y)), mp);
    chk("midpoint(sat)", static_cast<B>(midpoint(sx, sy)), mp);
    if (a != minv && b != minv)
    {
        const std::int64_t g {ref_gcd(a, b)};
        chk("gcd", static_cast<B>(gcd(x, y)), g);
        const std::int64_t l {g == 0 ? 0 : (a < 0 ? -a : a) / g * (b < 0 ? -b : b)};
        if (l <= maxv)
        {
            chk("lcm", static_cast<B>(lcm(x, y)), l);
        }
    }
    g_cases += cases;
}

template <class T, class ST>
void binary8_unsigned(const char* type)
{
    for (unsigned a {0}; a <= 255; ++a)
    {
        for (unsigned b {0}; b <= 255; ++b)
        {
            binary_unsigned_one<T, ST>(type, static_cast<std::uint8_t>(a), static_cast<std::uint8_t>(b), true);
        }
    }
}

template <class T, class ST>
void binary8_signed(const char* type)
{
    for (int a {-128}; a <= 127; ++a)
    {
        for (int b {-128}; b <= 127; ++b)
        {
            binary_signed_one<T, ST>(type, static_cast<std::int8_t>(a), static_cast<std::int8_t>(b));
        }
    }
}

void binary16()
{
    const unsigned nt {std::max(1U, std::thread::hardware_concurrency())};
    std::vector<std::thread> pool {};
    for (unsigned t {0}; t < nt; ++t)
    {
        pool.emplace_back([t, nt] {
            for (unsigned a {t}; a <= 65535; a += nt)
            {
                for (unsigned b {0}; b <= 65535; ++b)
                {
                    // the throwing ipow error path only on a band (about 20 us per throw)
                    const bool thr {b <= 20 && (a % 257 == 0 || a <= 300)};
                    binary_unsigned_one<u16, sat_u16>("u16", static_cast<std::uint16_t>(a), static_cast<std::uint16_t>(b), thr);
                    binary_signed_one<i16, sat_i16>("i16", static_cast<std::int16_t>(static_cast<int>(a) - 32768),
                                                    static_cast<std::int16_t>(static_cast<int>(b) - 32768));
                }
            }
        });
    }
    for (auto& th : pool)
    {
        th.join();
    }
}

} // namespace

int main(int argc, char** argv)
{
    const std::string mode {argc > 1 ? argv[1] : "unary8_16"};
    using rh = sn::recording_handler;

    if (mode == "unary8_16")
    {
        unary_all<u8>("u8");
        unary_all<sat_u8>("sat_u8");
        unary_all<strict_u8>("strict_u8");
        unary_all<basic_u8<rh>>("basic_u8<handler>");
        unary_all<u16>("u16");
        unary_all<sat_u16>("sat_u16");
    }
    else if (mode == "unary32")
    {
        unary32();
    }
    else if (mode == "rot")
    {
        rot_all<u8>("u8", 1);
        rot_all<sat_u8>("sat_u8", 1);
        rot_all<u16>("u16", 1);
        rot_all<u32>("u32", 65537 * 13);
        rot_all<u64>("u64", UINT64_C(0x0003000500070011));
    }
    else if (mode == "binary8")
    {
        binary8_unsigned<u8, sat_u8>("u8");
        binary8_signed<i8, sat_i8>("i8");
    }
    else if (mode == "binary16")
    {
        binary16();
    }
    else
    {
        std::printf("unknown mode\n");
        return 2;
    }

    std::printf("%s: checks %lld, violations %lld\n", mode.c_str(), g_cases.load(), g_bad.load());
    return g_bad.load() == 0 ? 0 : 1;
}
