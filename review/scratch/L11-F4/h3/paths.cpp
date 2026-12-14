// Valid programs: no failing operation is ever executed, no failing constant is an operand of an
// executed operation. Each must build with the macro and return 0.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <vector>
#include <numeric>
#include <algorithm>
#include <string>
#include <map>
#include <boost/safe_numbers/charconv.hpp>

using namespace boost::safe_numbers;

#if SN_CASE == 1
// switch over every enumerator, divisor starts at 0
enum class unit { b, kb, mb };
[[gnu::noinline]] u32 to_units(const u32 bytes, const unit u)
{
    u32 div {0U};
    switch (u)
    {
        case unit::b: div = u32 {1U}; break;
        case unit::kb: div = u32 {1024U}; break;
        case unit::mb: div = u32 {1048576U}; break;
    }
    return bytes / div;
}
int run() { return to_units(u32 {sn::opaque(4096U)}, static_cast<unit>(sn::opaque(1))) == u32 {4U} ? 0 : 1; }
#elif SN_CASE == 2
// same, inlined into a caller that passes each enumerator
enum class unit { b, kb, mb };
inline u32 to_units(const u32 bytes, const unit u)
{
    u32 div {0U};
    switch (u)
    {
        case unit::b: div = u32 {1U}; break;
        case unit::kb: div = u32 {1024U}; break;
        case unit::mb: div = u32 {1048576U}; break;
    }
    return bytes / div;
}
int run()
{
    const u32 x {sn::opaque(4096U)};
    return (to_units(x, unit::b) == x && to_units(x, unit::kb) == u32 {4U} && to_units(x, unit::mb) == u32 {0U}) ? 0 : 1;
}
#elif SN_CASE == 3
// mean of a non-empty vector, counters start at 0
[[gnu::noinline]] u32 mean(const std::vector<u32>& v)
{
    u32 sum {0U};
    u32 count {0U};
    for (const auto x : v)
    {
        sum += x;
        count += u32 {1U};
    }
    return sum / count;
}
int run()
{
    std::vector<u32> v;
    for (unsigned i {1}; i <= sn::opaque(4U); ++i) { v.push_back(u32 {i}); }
    return mean(v) == u32 {2U} ? 0 : 1;
}
#elif SN_CASE == 4
// first-iteration flag
[[gnu::noinline]] u32 ratios(const std::vector<u32>& v)
{
    bool first {true};
    u32 prev {0U};
    u32 acc {0U};
    for (const auto x : v)
    {
        if (!first)
        {
            acc += x / prev;
        }
        prev = x;
        first = false;
    }
    return acc;
}
int run()
{
    std::vector<u32> v;
    for (unsigned i {1}; i <= sn::opaque(4U); ++i) { v.push_back(u32 {i * 2U}); }
    return ratios(v) == u32 {4U} ? 0 : 1;
}
#elif SN_CASE == 5
// index test instead of a flag
[[gnu::noinline]] u32 ratios(const u32* p, const std::size_t n)
{
    u32 prev {0U};
    u32 acc {0U};
    for (std::size_t i {0}; i < n; ++i)
    {
        if (i != 0)
        {
            acc += p[i] / prev;
        }
        prev = p[i];
    }
    return acc;
}
int run()
{
    std::array<u32, 4> a {u32 {sn::opaque(2U)}, u32 {4U}, u32 {6U}, u32 {8U}};
    return ratios(a.data(), sn::opaque(a.size())) == u32 {4U} ? 0 : 1;
}
#elif SN_CASE == 6
// constant array, fully unrolled loop, prev starts at 0
int run()
{
    constexpr std::array<std::uint32_t, 4> a {2U, 4U, 6U, 8U};
    u32 prev {0U};
    u32 acc {0U};
    for (std::size_t i {0}; i < a.size(); ++i)
    {
        if (i != 0)
        {
            acc += u32 {a[i]} / prev;
        }
        prev = u32 {a[i]};
    }
    return acc == u32 {4U} ? 0 : 1;
}
#elif SN_CASE == 7
// optional divisor
[[gnu::noinline]] u32 scaled(const u32 x, const std::optional<u32> d)
{
    u32 div {0U};
    if (d)
    {
        div = *d;
    }
    else
    {
        return x;
    }
    return x / div;
}
int run()
{
    return (scaled(u32 {sn::opaque(8U)}, u32 {sn::opaque(2U)}) == u32 {4U} && scaled(u32 {sn::opaque(8U)}, std::nullopt) == u32 {8U}) ? 0 : 1;
}
#elif SN_CASE == 8
// shift count walks 24, 16, 8, 0 and stops before it would go below 0
[[gnu::noinline]] u32 fold_bytes(const u32 x)
{
    u32 out {0U};
    u32 s {24U};
    while (true)
    {
        out = out + ((x >> s) & u32 {0xFFU});
        if (s == u32 {0U})
        {
            break;
        }
        s -= u32 {8U};
    }
    return out;
}
int run() { return fold_bytes(u32 {sn::opaque(0x01020304U)}) == u32 {10U} ? 0 : 1; }
#elif SN_CASE == 9
// factorial table with a constant trip count: 12! fits in u32
int run()
{
    u32 f {1U};
    for (u32 i {1U}; i <= u32 {12U}; ++i)
    {
        f *= i;
    }
    return f == u32 {479001600U} ? 0 : 1;
}
#elif SN_CASE == 10
// powers of two up to the last one the shift formula admits (1 << 30)
int run()
{
    std::array<u32, 31> t {};
    for (u32 i {0U}; i < u32 {31U}; ++i)
    {
        t[static_cast<std::uint32_t>(i)] = u32 {1U} << i;
    }
    return t[sn::opaque(30U)] == u32 {1U << 30} ? 0 : 1;
}
#elif SN_CASE == 11
// guarded division with a constant zero divisor from the caller
inline u32 safe_div(const u32 a, const u32 d) { return d != u32 {0U} ? a / d : u32 {0U}; }
inline std::optional<u32> try_div(const u32 a, const u32 d)
{
    if (d == u32 {0U})
    {
        return std::nullopt;
    }
    return a / d;
}
int run()
{
    const u32 x {sn::opaque(8U)};
    return (safe_div(x, u32 {0U}) == u32 {0U} && !try_div(x, u32 {0U}) && (u32 {0U} != u32 {0U} && x / u32 {0U} > u32 {3U}) == false) ? 0 : 1;
}
#elif SN_CASE == 12
// guard through checked_* with constants that fail
int run()
{
    const u8 a {static_cast<std::uint8_t>(200)};
    const u8 b {static_cast<std::uint8_t>(100)};
    u8 r {static_cast<std::uint8_t>(255)};
    if (checked_add(a, b).has_value())
    {
        r = a + b;
    }
    const i32 m {std::numeric_limits<std::int32_t>::min()};
    const i32 n {-1};
    i32 q {0};
    if (checked_div(m, n))
    {
        q = m / n;
    }
    const auto [w, ov] {overflowing_mul(a, b)};
    u8 p {static_cast<std::uint8_t>(0)};
    if (!ov)
    {
        p = a * b;
    }
    return (r == u8 {static_cast<std::uint8_t>(255)} && q == i32 {0} && p == u8 {static_cast<std::uint8_t>(0)}) ? 0 : 1;
}
#elif SN_CASE == 13
// Euclid loop then a division by the gcd (never zero for nonzero inputs)
[[gnu::noinline]] u32 reduce(u32 a, u32 b)
{
    const u32 num {a};
    while (b != u32 {0U})
    {
        const u32 t {a % b};
        a = b;
        b = t;
    }
    return num / a;
}
int run() { return reduce(u32 {sn::opaque(12U)}, u32 {sn::opaque(18U)}) == u32 {2U} ? 0 : 1; }
#elif SN_CASE == 14
// table with a zero sentinel in slot 0, runtime index never 0
[[gnu::noinline]] u32 per(const u32 x, const std::size_t idx)
{
    static constexpr std::array<u32, 4> divs {u32 {0U}, u32 {1U}, u32 {1024U}, u32 {1048576U}};
    return x / divs[idx];
}
int run() { return per(u32 {sn::opaque(4096U)}, sn::opaque(std::size_t {2})) == u32 {4U} ? 0 : 1; }
#elif SN_CASE == 15
// two-step state: divisor set in step 1, used in step 2
struct averager
{
    u32 sum {0U};
    u32 count {0U};
    void add(const u32 x) { sum += x; count += u32 {1U}; }
    [[nodiscard]] u32 mean() const { return sum / count; }
};
int run()
{
    averager a;
    const unsigned n {sn::opaque(3U)};
    for (unsigned i {0}; i < n; ++i) { a.add(u32 {i + 1U}); }
    return a.mean() == u32 {2U} ? 0 : 1;
}
#elif SN_CASE == 16
// same with a constant number of samples (everything folds)
struct averager
{
    u32 sum {0U};
    u32 count {0U};
    constexpr void add(const u32 x) { sum += x; count += u32 {1U}; }
    [[nodiscard]] constexpr u32 mean() const { return sum / count; }
};
int run()
{
    averager a;
    a.add(u32 {1U}); a.add(u32 {2U}); a.add(u32 {3U});
    return a.mean() == u32 {2U} ? 0 : 1;
}
#elif SN_CASE == 17
// abs_diff, midpoint-like code and a clamp on constants at the frontier
int run()
{
    const u32 lo {0U};
    const u32 hi {std::numeric_limits<std::uint32_t>::max()};
    const auto d1 {abs_diff(lo, hi)};
    const auto d2 {abs_diff(hi, lo)};
    const auto d3 {lo > hi ? lo - hi : hi - lo};
    const i32 smin {std::numeric_limits<std::int32_t>::min()};
    const i32 sneg {-1};
    const auto q {(smin == i32 {std::numeric_limits<std::int32_t>::min()} && sneg == i32 {-1}) ? i32 {std::numeric_limits<std::int32_t>::max()} : smin / sneg};
    return (d1 == hi && d2 == hi && d3 == hi && q == i32 {std::numeric_limits<std::int32_t>::max()}) ? 0 : 1;
}
#elif SN_CASE == 18
// std algorithms over safe types with constant data
int run()
{
    constexpr std::array<u16, 5> a {u16 {static_cast<std::uint16_t>(60000)}, u16 {static_cast<std::uint16_t>(5000)}, u16 {static_cast<std::uint16_t>(500)}, u16 {static_cast<std::uint16_t>(30)}, u16 {static_cast<std::uint16_t>(5)}};
    const auto sum {std::accumulate(a.begin(), a.end(), u16 {static_cast<std::uint16_t>(0)})};
    const auto mx {*std::max_element(a.begin(), a.end())};
    u16 spread {static_cast<std::uint16_t>(0)};
    for (const auto x : a) { spread = std::max(spread, mx - x); }
    return (sum == u16 {static_cast<std::uint16_t>(65535)} && spread == u16 {static_cast<std::uint16_t>(59995)}) ? 0 : 1;
}
#elif SN_CASE == 19
// do-while countdown that leaves at 0 before the decrement
[[gnu::noinline]] u32 sum_down(const u32 n)
{
    u32 i {n};
    u32 acc {0U};
    do
    {
        acc += i;
        if (i == u32 {0U}) { break; }
        i = i - u32 {1U};
    } while (true);
    return acc;
}
int run() { return sum_down(u32 {sn::opaque(4U)}) == u32 {10U} ? 0 : 1; }
#elif SN_CASE == 20
// constant version of 19
int run()
{
    u32 i {4U};
    u32 acc {0U};
    do
    {
        acc += i;
        if (i == u32 {0U}) { break; }
        i = i - u32 {1U};
    } while (true);
    return acc == u32 {10U} ? 0 : 1;
}
#elif SN_CASE == 21
// to_chars / from_chars / format helpers on constants
int run()
{
    using boost::charconv::to_chars;
    using boost::charconv::from_chars;
    char buf[64] {};
    const u8 a {static_cast<std::uint8_t>(255)};
    const auto r {to_chars(buf, buf + sizeof(buf), a)};
    u8 back {static_cast<std::uint8_t>(0)};
    const auto r2 {from_chars(buf, r.ptr, back)};
    const i64 m {std::numeric_limits<std::int64_t>::min()};
    const auto r3 {to_chars(buf, buf + sizeof(buf), m)};
    i64 mb {0};
    const auto r4 {from_chars(buf, r3.ptr, mb)};
    return (back == a && mb == m && r2.ec == std::errc {} && r4.ec == std::errc {}) ? 0 : 1;
}
#elif SN_CASE == 22
// integer utilities on frontier constants
int run()
{
    const u32 mx {std::numeric_limits<std::uint32_t>::max()};
    int bad {0};
    bad += isqrt(mx) == u32 {65535U} ? 0 : 1;
    bad += ipow(u32 {2U}, u32 {30U}) == u32 {1U << 30} ? 0 : 1;
    bad += ipow(u32 {65535U}, u32 {2U}) == u32 {4294836225U} ? 0 : 1;
    bad += div_ceil(mx, u32 {1U}) == mx ? 0 : 1;
    bad += div_ceil(mx, mx) == u32 {1U} ? 0 : 1;
    bad += next_multiple_of(mx, u32 {1U}) == mx ? 0 : 1;
    bad += next_multiple_of(u32 {4294967290U}, u32 {5U}) == u32 {4294967290U} ? 0 : 1;
    bad += ilog2(mx) == 31 ? 0 : 1;
    bad += ilog10(mx) == 9 ? 0 : 1;
    bad += ilog(mx, u32 {3U}) == 20 ? 0 : 1;
    bad += gcd(mx, u32 {65535U}) == u32 {65535U} ? 0 : 1;
    bad += lcm(u32 {65536U}, u32 {65535U}) == u32 {4294901760U} ? 0 : 1;
    bad += midpoint(u32 {0U}, mx) == u32 {2147483647U} ? 0 : 1;
    bad += remove_trailing_zeros(u32 {4000000000U}).trimmed_number == 4U ? 0 : 1;
    return bad;
}
#endif

int main()
{
    try
    {
        const int r {run()};
        if (r != 0) { std::printf("WRONG result %d\n", r); return 3; }
    }
    catch (const std::exception& e)
    {
        std::printf("THROWS %s\n", e.what());
        return 4;
    }
    return 0;
}
