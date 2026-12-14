// L09-F1 H3 (wide part): integer-utility, bit and numeric functions on u32, u64, i32, i64 against
// cpp_int, on frontier and random inputs. u128 rotations are included (all counts -300..300).
// The u128/i128 value sweeps are L02-F1 H5 and are not repeated.
//
// Skipped inputs (filed findings): gcd/lcm with a MIN operand or an lcm that does not fit
// (L04-F3-01); the terminate set of abs_diff/div_ceil/next_multiple_of (L05-F2-05); bit_ceil
// with a result that does not fit (documented); the rotation count INT_MIN (L04-F3-02).

#include <boost/safe_numbers.hpp>

#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"

#include <boost/multiprecision/cpp_int.hpp>

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using big = boost::multiprecision::cpp_int;

namespace
{

long g_cases {};
long g_bad {};

void report(const char* type, const char* fn, const big& a, const big& b, const std::string& detail)
{
    ++g_bad;
    if (g_bad <= 80)
    {
        std::printf("VIOLATION: %s %s(%s, %s): %s\n", type, fn, a.str().c_str(), b.str().c_str(), detail.c_str());
    }
}

int bw(const big& v)
{
    return v == 0 ? 0 : static_cast<int>(msb(v)) + 1;
}

big ref_gcd(big a, big b)
{
    a = abs(a);
    b = abs(b);
    while (b != 0)
    {
        const big t {a % b};
        a = b;
        b = t;
    }
    return a;
}

int ref_ilog(const big& n, const big& base)
{
    int r {0};
    big p {base};
    while (p <= n)
    {
        p *= base;
        ++r;
    }
    return r;
}

big ref_pow(const big& a, const big& b, const big& cap)
{
    // exact a^b, or cap + 1 when it exceeds cap
    if (b == 0)
    {
        return 1;
    }
    if (a <= 1)
    {
        return a;
    }
    big r {1};
    for (big i {0}; i < b; ++i)
    {
        r *= a;
        if (r > cap)
        {
            return cap + 1;
        }
    }
    return r;
}

template <class T, class ST, class HT>
void unsigned_unary(const char* type, const int n, const big& v)
{
    using B = typename T::basis_type;
    const big mod {big {1} << n};
    const T x {sn::opaque(so::from_z<T>(v))};

    const auto chk = [&](const char* fn, const big& got, const big& want0) {
        ++g_cases;
#ifdef SN_PLANT
        const big want {v == 1000 ? big {want0 + 1} : want0}; // self-check: every unary family reports at 1000
#else
        const big& want {want0};
#endif
        if (got != want)
        {
            report(type, fn, v, 0, "got " + got.str() + ", expected " + want.str());
        }
    };

    chk("isqrt", so::to_z(isqrt(x)), sqrt(v));
    chk("isqrt(sat)", so::to_z(isqrt(so::from_z<ST>(v))), sqrt(v));
    chk("isqrt(handler)", so::to_z(isqrt(so::from_z<HT>(v))), sqrt(v));
    {
        big t {v};
        std::size_t z {0};
        while (t != 0 && t % 10 == 0)
        {
            t /= 10;
            ++z;
        }
        const auto r {remove_trailing_zeros(x)};
        chk("remove_trailing_zeros.trimmed_number", so::to_z(r.trimmed_number), t);
        chk("remove_trailing_zeros.number_of_removed_zeros", big {r.number_of_removed_zeros}, big {z});
        chk("is_power_10", big {is_power_10(x) ? 1 : 0}, big {t == 1 ? 1 : 0});
    }
    const bool single {v != 0 && (v & (v - 1)) == 0};
    chk("is_power_2", big {is_power_2(x) ? 1 : 0}, big {single ? 1 : 0});
    chk("has_single_bit", big {has_single_bit(x) ? 1 : 0}, big {single ? 1 : 0});
    chk("bit_width", big {bit_width(x)}, big {bw(v)});
    chk("bit_floor", so::to_z(bit_floor(x)), v == 0 ? big {0} : big {big {1} << (bw(v) - 1)});
    if (v <= (big {1} << (n - 1)))
    {
        chk("bit_ceil", so::to_z(bit_ceil(x)), v <= 1 ? big {1} : big {big {1} << bw(v - 1)});
    }
    chk("countl_zero", big {countl_zero(x)}, big {n - bw(v)});
    chk("countl_one", big {countl_one(x)}, big {n - bw(big {mod - 1 - v})});
    {
        int tz {0};
        while (tz < n && !bit_test(v, static_cast<unsigned>(tz)))
        {
            ++tz;
        }
        int to {0};
        while (to < n && bit_test(v, static_cast<unsigned>(to)))
        {
            ++to;
        }
        int pc {0};
        big rev {0};
        for (int i {0}; i < n; ++i)
        {
            if (bit_test(v, static_cast<unsigned>(i)))
            {
                ++pc;
                rev |= big {1} << (n - 1 - i);
            }
        }
        big bsw {0};
        for (int i {0}; i < n / 8; ++i)
        {
            bsw |= ((v >> (8 * i)) & 0xFF) << (8 * (n / 8 - 1 - i));
        }
        chk("countr_zero", big {countr_zero(x)}, big {tz});
        chk("countr_one", big {countr_one(x)}, big {to});
        chk("popcount", big {popcount(x)}, big {pc});
        chk("bitswap", so::to_z(bitswap(x)), rev);
        chk("byteswap", so::to_z(byteswap(x)), bsw);
    }
    if (v != 0)
    {
        chk("ilog2", big {ilog2(x)}, big {bw(v) - 1});
        chk("ilog10", big {ilog10(x)}, big {ref_ilog(v, 10)});
        chk("ilog10(sat)", big {ilog10(so::from_z<ST>(v))}, big {ref_ilog(v, 10)});
    }
    static_cast<void>(sizeof(B));
}

template <class T, class ST, class HT>
void unsigned_binary(const char* type, const int n, const big& a, const big& b, const bool slow)
{
    const big maxv {(big {1} << n) - 1};
    const T x {sn::opaque(so::from_z<T>(a))};
    const T y {sn::opaque(so::from_z<T>(b))};
    const ST sx {so::from_z<ST>(a)};
    const ST sy {so::from_z<ST>(b)};

    const auto chk = [&](const char* fn, const big& got, const big& want0) {
        ++g_cases;
#ifdef SN_PLANT
        const big want {(a == 1000 && b == 7) ? big {want0 + 1} : want0}; // self-check at (1000, 7)
#else
        const big& want {want0};
#endif
        if (got != want)
        {
            report(type, fn, a, b, "got " + got.str() + ", expected " + want.str());
        }
    };

    chk("abs_diff", so::to_z(abs_diff(x, y)), abs(a - b));
    chk("midpoint", so::to_z(midpoint(x, y)), a <= b ? big {a + (b - a) / 2} : big {a - (a - b) / 2});
    const big g {ref_gcd(a, b)};
    chk("gcd", so::to_z(gcd(x, y)), g);
    const big l {g == 0 ? big {0} : big {a / g * b}};
    if (l <= maxv)
    {
        chk("lcm", so::to_z(lcm(x, y)), l);
    }
    if (b != 0)
    {
        const big dc {a / b + (a % b != 0 ? 1 : 0)};
        chk("div_ceil", so::to_z(div_ceil(x, y)), dc);
        const big nm {dc * b};
        if (nm <= maxv)
        {
            chk("next_multiple_of", so::to_z(next_multiple_of(x, y)), nm);
        }
        chk("next_multiple_of(sat)", so::to_z(next_multiple_of(sx, sy)), nm <= maxv ? nm : maxv);
    }
    if (a != 0 && b >= 2)
    {
        chk("ilog", big {ilog(x, y)}, big {ref_ilog(a, b)});
    }
    if (slow)
    {
        const auto dom = [&](const char* fn, auto&& f) {
            ++g_cases;
            try
            {
                const int r {f()};
                report(type, fn, a, b, "returned " + std::to_string(r) + ", expected std::domain_error");
            }
            catch (const std::domain_error&)
            {
            }
            catch (const std::exception& e)
            {
                report(type, fn, a, b, std::string {"threw another exception: "} + e.what());
            }
        };
        if (a == 0 || b < 2)
        {
            dom("ilog", [&] { return ilog(x, y); });
        }
    }
}

template <class T, class ST, class HT>
void pow_case(const char* type, const int n, const big& a, const big& b)
{
    using B = typename T::basis_type;
    const big mod {big {1} << n};
    const big maxv {mod - 1};
    const T x {sn::opaque(so::from_z<T>(a))};
    const T y {sn::opaque(so::from_z<T>(b))};
#ifdef SN_PLANT
    const big p {(a == 3 && b == 4) ? big {82} : ref_pow(a, b, maxv)}; // self-check at 3^4
#else
    const big p {ref_pow(a, b, maxv)};
#endif
    const bool fits {p <= maxv};

    ++g_cases;
    try
    {
        const big got {so::to_z(ipow(x, y))};
        if (!fits)
        {
            report(type, "ipow", a, b, "returned " + got.str() + " with no error, the exact power does not fit");
        }
        else if (got != p)
        {
            report(type, "ipow", a, b, "got " + got.str() + ", expected " + p.str());
        }
    }
    catch (const std::overflow_error& e)
    {
        if (fits)
        {
            report(type, "ipow", a, b, std::string {"threw std::overflow_error ("} + e.what() + "), expected " + p.str());
        }
    }
    catch (const std::exception& e)
    {
        report(type, "ipow", a, b, std::string {"threw another exception: "} + e.what());
    }

    ++g_cases;
    const big sgot {so::to_z(ipow(so::from_z<ST>(a), so::from_z<ST>(b)))};
    if (sgot != (fits ? p : maxv))
    {
        report(type, "ipow(sat)", a, b, "got " + sgot.str() + ", expected " + (fits ? p : maxv).str());
    }

    // handler returning the wrapped fallback: no call and the exact value when the power fits
    ++g_cases;
    sn::reset_record();
    const big hgot {so::to_z(ipow(so::from_z<HT>(a), so::from_z<HT>(b)))};
    if (fits && (sn::record().calls != 0 || hgot != p))
    {
        report(type, "ipow(handler)", a, b, "calls " + std::to_string(sn::record().calls) + ", got " + hgot.str() + ", expected " + p.str());
    }
    if (!fits && sn::record().calls == 0)
    {
        report(type, "ipow(handler)", a, b, "returned " + hgot.str() + " with no handler call, the exact power does not fit");
    }
    static_cast<void>(sizeof(B));
}

template <class T, class ST>
void signed_binary(const char* type, const int n, const big& a, const big& b)
{
    const big maxv {(big {1} << (n - 1)) - 1};
    const big minv {-(big {1} << (n - 1))};
    const T x {sn::opaque(so::from_z<T>(a))};
    const T y {sn::opaque(so::from_z<T>(b))};
    const ST sx {so::from_z<ST>(a)};
    const ST sy {so::from_z<ST>(b)};

    const auto chk = [&](const char* fn, const big& got, const big& want0) {
        ++g_cases;
#ifdef SN_PLANT
        const big want {(a == 1000 && b == 7) ? big {want0 + 1} : want0}; // self-check at (1000, 7)
#else
        const big& want {want0};
#endif
        if (got != want)
        {
            report(type, fn, a, b, "got " + got.str() + ", expected " + want.str());
        }
    };

    const big ad {abs(a - b)};
    if (ad <= maxv)
    {
        chk("abs_diff", so::to_z(abs_diff(x, y)), ad);
    }
    chk("abs_diff(sat)", so::to_z(abs_diff(sx, sy)), ad <= maxv ? ad : maxv);
    chk("midpoint", so::to_z(midpoint(x, y)), a <= b ? big {a + (b - a) / 2} : big {a - (a - b) / 2});
    if (a != minv && b != minv)
    {
        const big g {ref_gcd(a, b)};
        chk("gcd", so::to_z(gcd(x, y)), g);
        const big l {g == 0 ? big {0} : big {abs(a) / g * abs(b)}};
        if (l <= maxv)
        {
            chk("lcm", so::to_z(lcm(x, y)), l);
        }
    }
    // byteswap of the two's-complement representation
    {
        const big mod {big {1} << n};
        const big u {a < 0 ? big {a + mod} : a};
        big bsw {0};
        for (int i {0}; i < n / 8; ++i)
        {
            bsw |= ((u >> (8 * i)) & 0xFF) << (8 * (n / 8 - 1 - i));
        }
        const big want {bsw > maxv ? big {bsw - mod} : bsw};
        chk("byteswap", so::to_z(byteswap(x)), want);
    }
}

template <class T, class ST, class HT>
void sweep_unsigned(const char* type, const int n, std::mt19937_64& rng, const int nrandom)
{
    const big mod {big {1} << n};
    const big maxv {mod - 1};
    const auto clampv = [&](const big& v) { return v < 0 ? big {0} : (v > maxv ? maxv : v); };
    const auto rnd = [&]() {
        const int bits {1 + static_cast<int>(rng() % static_cast<unsigned>(n))};
        big v {((big {rng()} << 64) | big {rng()}) & ((big {1} << bits) - 1)};
        v |= big {1} << (bits - 1);
        return v;
    };

    std::vector<big> edges {};
    for (int d {0}; d <= 4; ++d)
    {
        edges.push_back(big {d});
        edges.push_back(maxv - d);
    }
    for (int k {1}; k < n; ++k)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            edges.push_back(clampv((big {1} << k) + d));
        }
    }
    {
        big p {1};
        while (p <= maxv)
        {
            for (int d {-2}; d <= 2; ++d)
            {
                edges.push_back(clampv(p + d));
            }
            for (int m {2}; m <= 9; ++m)
            {
                edges.push_back(clampv(p * m));
                edges.push_back(clampv(p * m + 1));
                edges.push_back(clampv(p * (10 * m + 1)));
            }
            p *= 10;
        }
    }
    // squares and pronic numbers around powers of two, the largest root, random roots
    const big rmax {sqrt(maxv)};
    std::vector<big> roots {rmax, rmax - 1, rmax - 2, big {3}, big {4}, big {5}};
    for (int k {1}; k < n / 2; ++k)
    {
        roots.push_back((big {1} << k) - 1);
        roots.push_back(big {1} << k);
        roots.push_back((big {1} << k) + 1);
    }
    for (int i {0}; i < 2000; ++i)
    {
        roots.push_back(((big {rng()} << 64) | big {rng()}) % (rmax + 1));
    }
    for (const auto& r : roots)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            edges.push_back(clampv(r * r + d));
            edges.push_back(clampv(r * r + r + d));
            edges.push_back(clampv(r * r + 2 * r + d));
        }
    }

    for (const auto& v : edges)
    {
        unsigned_unary<T, ST, HT>(type, n, v);
    }
    unsigned_binary<T, ST, HT>(type, n, clampv(big {1000}), big {7}, false);
    for (int i {0}; i < nrandom; ++i)
    {
        unsigned_unary<T, ST, HT>(type, n, rnd());
        // random multiples of powers of ten
        big p {1};
        const int e {static_cast<int>(rng() % 20)};
        for (int j {0}; j < e; ++j)
        {
            p *= 10;
        }
        unsigned_unary<T, ST, HT>(type, n, clampv((rnd() % 1000) * p) / p * p);
    }

    // binary: pairs of a reduced edge set, then random pairs with common factors
    std::vector<big> small {};
    for (std::size_t i {0}; i < edges.size() && small.size() < 330; i += (i < 200 ? 1 : 97))
    {
        small.push_back(edges[i]);
    }
    for (const auto& a : small)
    {
        for (const auto& b : small)
        {
            unsigned_binary<T, ST, HT>(type, n, a, b, a <= 4 || b <= 4);
        }
    }
    for (int i {0}; i < nrandom; ++i)
    {
        const big f {rnd() % 65536 + 1};
        const big a {clampv(rnd() / f * f)};
        const big b {clampv((rnd() % (maxv / f + 1)) * f)};
        unsigned_binary<T, ST, HT>(type, n, a, b, false);
        unsigned_binary<T, ST, HT>(type, n, rnd(), clampv(rnd() % 1000 + 1), false);
    }

    // ipow: every exponent 0..n+2 for small bases; the largest base whose e-th power fits, and the next one
    for (int base {0}; base <= 20; ++base)
    {
        for (int e {0}; e <= n + 2; ++e)
        {
            pow_case<T, ST, HT>(type, n, big {base}, big {e});
        }
    }
    for (int e {2}; e <= n; ++e)
    {
        // largest r with r^e <= maxv by bisection
        big lo {1};
        big hi {maxv};
        while (hi - lo > 1)
        {
            const big mid {(lo + hi) / 2};
            if (ref_pow(mid, big {e}, maxv) <= maxv)
            {
                lo = mid;
            }
            else
            {
                hi = mid;
            }
        }
        for (int d {-1}; d <= 2; ++d)
        {
            pow_case<T, ST, HT>(type, n, clampv(lo + d), big {e});
        }
    }
    const std::vector<big> pow_bases {maxv, big {maxv - 1}, big {(big {1} << (n / 2)) - 1}, big {big {1} << (n / 2)}, big {(big {1} << (n / 2)) + 1}};
    const std::vector<big> pow_exps {big {0}, big {1}, big {2}, big {3}, maxv, big {maxv - 1}, big {big {1} << (n - 1)}};
    const std::vector<big> big_exps {maxv, big {maxv - 1}, big {big {1} << (n - 1)}, big {(big {1} << (n - 1)) + 1}};
    for (const auto& a : pow_bases)
    {
        for (const auto& e : pow_exps)
        {
            pow_case<T, ST, HT>(type, n, a, e);
        }
    }
    for (const auto& e : big_exps)
    {
        pow_case<T, ST, HT>(type, n, big {0}, e);
        pow_case<T, ST, HT>(type, n, big {1}, e);
        pow_case<T, ST, HT>(type, n, big {2}, e);
    }
}

template <class T, class ST>
void sweep_signed(const char* type, const int n, std::mt19937_64& rng, const int nrandom)
{
    const big maxv {(big {1} << (n - 1)) - 1};
    const big minv {-(big {1} << (n - 1))};
    std::vector<big> edges {};
    for (int d {0}; d <= 4; ++d)
    {
        edges.push_back(big {d});
        edges.push_back(big {-d});
        edges.push_back(maxv - d);
        edges.push_back(minv + d);
    }
    for (int k {1}; k < n - 1; ++k)
    {
        for (int d {-1}; d <= 1; ++d)
        {
            edges.push_back((big {1} << k) + d);
            edges.push_back(-(big {1} << k) + d);
        }
    }
    const auto rnd = [&]() {
        const int bits {1 + static_cast<int>(rng() % static_cast<unsigned>(n - 1))};
        const big v {big {rng()} & ((big {1} << bits) - 1)};
        return (rng() & 1U) != 0 ? big {-v} : v;
    };
    for (const auto& a : edges)
    {
        for (const auto& b : edges)
        {
            signed_binary<T, ST>(type, n, a, b);
        }
    }
    signed_binary<T, ST>(type, n, big {1000}, big {7});
    for (int i {0}; i < nrandom; ++i)
    {
        signed_binary<T, ST>(type, n, rnd(), rnd());
        // pairs with a common factor, both kept inside [minv, maxv]
        const big f {abs(rnd()) % 4096 + 1};
        const big m {rnd() % 100000};
        const big second {m * f};
        signed_binary<T, ST>(type, n, rnd() / f * f, (second > maxv || second < minv) ? big {f % (maxv + 1)} : second);
    }
}

// u128 rotations: every count -300..300 and the int extremes, against cpp_int
void rot128(std::mt19937_64& rng)
{
    const big mod {big {1} << 128};
    std::vector<big> vals {big {0}, big {1}, mod - 1, big {1} << 127, big {1} << 64, big {1} << 63, (big {1} << 64) - 1};
    for (int i {0}; i < 40; ++i)
    {
        vals.push_back((big {rng()} << 64) | big {rng()});
    }
    std::vector<int> counts {};
    for (int s {-300}; s <= 300; ++s)
    {
        counts.push_back(s);
    }
    for (const int s : {INT_MAX, INT_MAX - 1, INT_MIN + 1, INT_MIN + 2, 1 << 30, -(1 << 30), 65536, -65536})
    {
        counts.push_back(s);
    }
    for (const auto& v : vals)
    {
        const u128 x {sn::opaque(so::from_z<u128>(v))};
        for (const int s : counts)
        {
            const int k {static_cast<int>(((static_cast<long long>(s) % 128) + 128) % 128)};
            const big l {k == 0 ? v : big {((v << k) | (v >> (128 - k))) % mod}};
            const big r {k == 0 ? v : big {((v >> k) | (v << (128 - k))) % mod}};
            g_cases += 2;
            if (so::to_z(rotl(x, s)) != l)
            {
                report("u128", "rotl", v, big {s}, "got " + so::to_z(rotl(x, s)).str() + ", expected " + l.str());
            }
            if (so::to_z(rotr(x, s)) != r)
            {
                report("u128", "rotr", v, big {s}, "got " + so::to_z(rotr(x, s)).str() + ", expected " + r.str());
            }
        }
    }
}

} // namespace

#ifdef SN_FUZZ

// libFuzzer entry: two 128-bit values with shaped magnitudes; every unary and binary check on
// u64 and u128, ipow with an exponent below 256, the signed checks on i64. Aborts on a violation.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 35)
    {
        return 0;
    }
    big a {0};
    big b {0};
    for (std::size_t i {0}; i < 16; ++i)
    {
        a = (a << 8) | big {static_cast<unsigned>(data[i])};
        b = (b << 8) | big {static_cast<unsigned>(data[16 + i])};
    }
    a >>= static_cast<unsigned>(data[32] % 128);
    b >>= static_cast<unsigned>(data[33] % 128);
    const unsigned sel {data[34]};
    using rh = sn::recording_handler;
    const big m64 {(big {1} << 64) - 1};
    const big a64 {a & m64};
    const big b64 {b & m64};

    unsigned_unary<u64, sat_u64, basic_u64<rh>>("u64", 64, a64);
    unsigned_unary<u128, sat_u128, basic_u128<rh>>("u128", 128, a);
    unsigned_binary<u64, sat_u64, basic_u64<rh>>("u64", 64, a64, b64, false);
    unsigned_binary<u128, sat_u128, basic_u128<rh>>("u128", 128, a, b, false);
    if ((sel & 3U) == 0U)
    {
        pow_case<u64, sat_u64, basic_u64<rh>>("u64", 64, a64, big {b & 0xFF});
        pow_case<u128, sat_u128, basic_u128<rh>>("u128", 128, a, big {b & 0xFF});
    }
    const big sa {a64 - (big {1} << 63)};
    const big sb {b64 - (big {1} << 63)};
    signed_binary<i64, sat_i64>("i64", 64, sa, sb);
    signed_binary<i64, sat_i64>("i64", 64, big {sa >> (sel % 64)}, big {sb >> ((sel / 4) % 64)});

    if (g_bad != 0)
    {
        std::fflush(stdout);
        std::abort();
    }
    return 0;
}

#else

int main(int argc, char** argv)
{
    const int nrandom {argc > 1 ? std::atoi(argv[1]) : 20000};
    const unsigned seed {argc > 2 ? static_cast<unsigned>(std::strtoul(argv[2], nullptr, 10)) : 20261212U};
    std::mt19937_64 rng {seed};
    using rh = sn::recording_handler;

    sweep_unsigned<u32, sat_u32, basic_u32<rh>>("u32", 32, rng, nrandom);
    std::printf("u32 done: checks %ld, violations %ld\n", g_cases, g_bad);
    sweep_unsigned<u64, sat_u64, basic_u64<rh>>("u64", 64, rng, nrandom);
    std::printf("u64 done: checks %ld, violations %ld\n", g_cases, g_bad);
    sweep_unsigned<u128, sat_u128, basic_u128<rh>>("u128", 128, rng, nrandom / 4);
    std::printf("u128 done: checks %ld, violations %ld\n", g_cases, g_bad);
    sweep_unsigned<u16, sat_u16, basic_u16<rh>>("u16", 16, rng, nrandom / 10);
    sweep_unsigned<u8, sat_u8, basic_u8<rh>>("u8", 8, rng, nrandom / 10);
    sweep_signed<i32, sat_i32>("i32", 32, rng, nrandom);
    sweep_signed<i64, sat_i64>("i64", 64, rng, nrandom);
    sweep_signed<i16, sat_i16>("i16", 16, rng, nrandom / 10);
    rot128(rng);

    std::printf("total checks %ld, violations %ld\n", g_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}

#endif // SN_FUZZ
