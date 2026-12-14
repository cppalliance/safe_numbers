// L02-F1: bit, integer-utility, numeric and byte functions on the 128-bit types against cpp_int.
// Only inputs whose exact result is representable (the known leads D-15, D-16, D-23 are excluded).
// Usage: util [n_random] [seed]

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/opaque.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <set>
#include <span>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

namespace
{

std::uint64_t g_cases {0};
std::uint64_t g_violations {0};
const big one {1};
const big umax {(one << 128) - 1};
const big imax {(one << 127) - 1};
const big imin {-(one << 127)};

void fail(const char* what, const big& a, const big& b, const std::string& detail)
{
    ++g_violations;
    if (g_violations <= 60)
    {
        std::printf("VIOLATION: %s a=%s b=%s: %s\n", what, a.str().c_str(), b.str().c_str(), detail.c_str());
        std::fflush(stdout);
    }
}

void eq(const char* what, const big& a, const big& b, const big& want, const big& got)
{
    ++g_cases;
    if (want != got)
    {
        fail(what, a, b, "expected " + want.str() + "; observed " + got.str());
    }
}

int bw(const big& v)
{
    return so::bit_width(v);
}

big rot(const big& v, const int count, const bool left)
{
    const int c {((count % 128) + 128) % 128};
    if (c == 0)
    {
        return v;
    }
    const int l {left ? c : 128 - c};
    return ((v << l) | (v >> (128 - l))) & umax;
}

big bytes_reversed(const big& v)
{
    big r {0};
    for (int i {0}; i < 16; ++i)
    {
        r = (r << 8) | ((v >> (8 * i)) & 0xFF);
    }
    return r;
}

big bits_reversed(const big& v)
{
    big r {0};
    for (int i {0}; i < 128; ++i)
    {
        r = (r << 1) | ((v >> i) & 1);
    }
    return r;
}

big to_pattern(const big& v)
{
    return v < 0 ? big {v + (one << 128)} : v;
}

big from_pattern_signed(const big& p)
{
    return p > imax ? big {p - (one << 128)} : p;
}

void unary_u(const big& a)
{
    const auto x {sn::opaque(so::from_z<u128>(a))};
    eq("has_single_bit", a, 0, (a != 0 && (a & (a - 1)) == 0) ? 1 : 0, has_single_bit(x) ? 1 : 0);
    eq("is_power_2", a, 0, (a != 0 && (a & (a - 1)) == 0) ? 1 : 0, is_power_2(x) ? 1 : 0);
    eq("bit_width", a, 0, bw(a), bit_width(x));
    eq("bit_floor", a, 0, a == 0 ? big {0} : big {one << (bw(a) - 1)}, so::to_z(bit_floor(x)));
    if (a <= (one << 127))
    {
        big c {1};
        while (c < a)
        {
            c <<= 1;
        }
        eq("bit_ceil", a, 0, c, so::to_z(bit_ceil(x)));
    }
    eq("countl_zero", a, 0, 128 - bw(a), countl_zero(x));
    eq("countl_one", a, 0, 128 - bw(umax - a), countl_one(x));
    int tz {0};
    if (a == 0)
    {
        tz = 128;
    }
    else
    {
        while (((a >> tz) & 1) == 0)
        {
            ++tz;
        }
    }
    eq("countr_zero", a, 0, tz, countr_zero(x));
    int to {0};
    while (to < 128 && ((a >> to) & 1) == 1)
    {
        ++to;
    }
    eq("countr_one", a, 0, to, countr_one(x));
    int pc {0};
    for (int i {0}; i < 128; ++i)
    {
        pc += static_cast<int>((a >> i) & 1);
    }
    eq("popcount", a, 0, pc, popcount(x));
    eq("byteswap(u128)", a, 0, bytes_reversed(a), so::to_z(byteswap(x)));
    eq("bitswap(u128)", a, 0, bits_reversed(a), so::to_z(bitswap(x)));
    for (const int c : {0, 1, 2, 31, 32, 33, 63, 64, 65, 100, 127, 128, 129, 191, 192, 255, 256, 257, 1000, -1, -2, -63,
                        -64, -65, -127, -128, -129, -256, -1000})
    {
        eq("rotl", a, c, rot(a, c, true), so::to_z(rotl(x, c)));
        eq("rotr", a, c, rot(a, c, false), so::to_z(rotr(x, c)));
    }
    eq("isqrt", a, 0, so::isqrt_of(a), so::to_z(isqrt(x)));
    {
        const auto r {remove_trailing_zeros(x)};
        big t {a};
        big z {0};
        while (t != 0 && t % 10 == 0)
        {
            t /= 10;
            ++z;
        }
        eq("remove_trailing_zeros.trimmed", a, 0, t, so::to_z(r.trimmed_number));
        eq("remove_trailing_zeros.count", a, 0, z, big {static_cast<std::uint64_t>(r.number_of_removed_zeros)});
        eq("is_power_10", a, 0, (t == 1) ? 1 : 0, is_power_10(x) ? 1 : 0);
    }
    if (a != 0)
    {
        eq("ilog2", a, 0, bw(a) - 1, ilog2(x));
        int d {0};
        big p {10};
        while (p <= a)
        {
            p *= 10;
            ++d;
        }
        eq("ilog10", a, 0, d, ilog10(x));
    }
    // Byte conversions.
    eq("to_be(u128)", a, 0, bytes_reversed(a), so::to_z(to_be(x)));
    eq("to_le(u128)", a, 0, a, so::to_z(to_le(x)));
    eq("from_be(u128)", a, 0, bytes_reversed(a), so::to_z(from_be(x)));
    {
        const auto be {to_be_bytes(x)};
        const auto le {to_le_bytes(x)};
        const auto ne {to_ne_bytes(x)};
        big vb {0};
        big vl {0};
        big vn {0};
        for (int i {0}; i < 16; ++i)
        {
            vb = (vb << 8) | static_cast<unsigned>(be[static_cast<std::size_t>(i)]);
            vl |= big {static_cast<unsigned>(le[static_cast<std::size_t>(i)])} << (8 * i);
            vn |= big {static_cast<unsigned>(ne[static_cast<std::size_t>(i)])} << (8 * i);
        }
        eq("to_be_bytes(u128)", a, 0, a, vb);
        eq("to_le_bytes(u128)", a, 0, a, vl);
        eq("to_ne_bytes(u128)", a, 0, a, vn);
        eq("from_be_bytes(u128)", a, 0, a, so::to_z(from_be_bytes<u128>(std::span<const std::byte, 16> {be})));
        eq("from_le_bytes(u128)", a, 0, a, so::to_z(from_le_bytes<u128>(std::span<const std::byte, 16> {le})));
        eq("from_ne_bytes(u128)", a, 0, a, so::to_z(from_ne_bytes<u128>(std::span<const std::byte, 16> {ne})));
        eq("from_be_bytes(u128,dynamic)", a, 0, a, so::to_z(from_be_bytes<u128>(std::span<const std::byte> {be})));
    }
}

void unary_i(const big& a)
{
    // byteswap, bitswap, to_be, from_be, to_be_bytes and from_be_bytes do not compile for i128 (see the hunt log).
    const auto x {sn::opaque(so::from_z<i128>(a))};
    const big p {to_pattern(a)};
    eq("to_le(i128)", a, 0, a, so::to_z(to_le(x)));
    eq("from_le(i128)", a, 0, a, so::to_z(from_le(x)));
    const auto le {to_le_bytes(x)};
    const auto ne {to_ne_bytes(x)};
    big vl {0};
    big vn {0};
    for (int i {0}; i < 16; ++i)
    {
        vl |= big {static_cast<unsigned>(le[static_cast<std::size_t>(i)])} << (8 * i);
        vn |= big {static_cast<unsigned>(ne[static_cast<std::size_t>(i)])} << (8 * i);
    }
    eq("to_le_bytes(i128)", a, 0, p, vl);
    eq("to_ne_bytes(i128)", a, 0, p, vn);
    eq("from_le_bytes(i128)", a, 0, a, so::to_z(from_le_bytes<i128>(std::span<const std::byte, 16> {le})));
    eq("from_ne_bytes(i128)", a, 0, a, so::to_z(from_ne_bytes<i128>(std::span<const std::byte, 16> {ne})));
}

big mid(const big& a, const big& b)
{
    // Rounded toward a.
    const big d {b - a};
    big h {d / 2}; // cpp_int truncates toward zero
    return a + h;
}

void binary_u(const big& a, const big& b)
{
    const auto x {sn::opaque(so::from_z<u128>(a))};
    const auto y {sn::opaque(so::from_z<u128>(b))};
    eq("abs_diff(u128)", a, b, a > b ? big {a - b} : big {b - a}, so::to_z(abs_diff(x, y)));
    eq("midpoint(u128)", a, b, mid(a, b), so::to_z(midpoint(x, y)));
    const big g {so::gcd_of(a, b)};
    eq("gcd(u128)", a, b, g, so::to_z(gcd(x, y)));
    if (g != 0)
    {
        const big l {a / g * b};
        if (l <= umax)
        {
            eq("lcm(u128)", a, b, l, so::to_z(lcm(x, y)));
        }
    }
    else
    {
        eq("lcm(u128)", a, b, 0, so::to_z(lcm(x, y)));
    }
    if (b != 0)
    {
        const big dc {(a + b - 1) / b};
        eq("div_ceil(u128)", a, b, dc, so::to_z(div_ceil(x, y)));
        if (dc * b <= umax)
        {
            eq("next_multiple_of(u128)", a, b, dc * b, so::to_z(next_multiple_of(x, y)));
        }
    }
    if (a != 0 && b >= 2)
    {
        int d {0};
        big p {b};
        while (p <= a)
        {
            p *= b;
            ++d;
        }
        eq("ilog", a, b, d, ilog(x, y));
    }
}

void binary_i(const big& a, const big& b)
{
    const auto x {sn::opaque(so::from_z<i128>(a))};
    const auto y {sn::opaque(so::from_z<i128>(b))};
    const big ad {a > b ? big {a - b} : big {b - a}};
    if (ad <= imax)
    {
        eq("abs_diff(i128)", a, b, ad, so::to_z(abs_diff(x, y)));
    }
    eq("midpoint(i128)", a, b, mid(a, b), so::to_z(midpoint(x, y)));
    const big g {so::gcd_of(so::abs_of(a), so::abs_of(b))};
    if (g <= imax)
    {
        eq("gcd(i128)", a, b, g, so::to_z(gcd(x, y)));
        if (g != 0)
        {
            const big l {so::abs_of(a) / g * so::abs_of(b)};
            if (l <= imax && a != imin && b != imin)
            {
                eq("lcm(i128)", a, b, l, so::to_z(lcm(x, y)));
            }
        }
        else
        {
            eq("lcm(i128)", a, b, 0, so::to_z(lcm(x, y)));
        }
    }
}

void pow_u(const big& a, const big& b)
{
    // b is small here; the result must be exact when representable and an overflow_error otherwise.
    big r {1};
    auto over {false};
    for (big i {0}; i < b; ++i)
    {
        r *= a;
        if (r > umax)
        {
            over = true;
            break;
        }
    }
    const auto x {sn::opaque(so::from_z<u128>(a))};
    const auto y {sn::opaque(so::from_z<u128>(b))};
    ++g_cases;
    try
    {
        const auto got {so::to_z(ipow(x, y))};
        if (over || got != r)
        {
            fail("ipow", a, b, std::string {"expected "} + (over ? "std::overflow_error" : r.str()) + "; observed " + got.str());
        }
    }
    catch (const std::overflow_error&)
    {
        if (!over)
        {
            fail("ipow", a, b, "expected " + r.str() + "; observed std::overflow_error");
        }
    }
}

} // namespace

int main(int argc, char** argv)
{
    const std::uint64_t n_random {argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20000};
    std::mt19937_64 rng {argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1};
    std::set<big> us {};
    const auto put = [&](const big& v)
    {
        if (v >= 0 && v <= umax)
        {
            us.insert(v);
        }
    };
    for (int k {0}; k <= 128; ++k)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            put((one << k) + d);
        }
    }
    {
        big p {1};
        for (int k {0}; k <= 38; ++k)
        {
            for (int d {-2}; d <= 2; ++d)
            {
                put(p + d);
                put(p * 2 + d);
                put(p * 3 + d);
                put(p * 5 + d);
                put(p * 34 + d);
                put(p * 340282366ULL + d);
            }
            p *= 10;
        }
    }
    // Squares: k^2 - 1, k^2, k^2 + 1 for k around the limb edges and at the top.
    for (const big& k : {big {(one << 64) - 1}, big {one << 64}, big {(one << 64) + 1}, big {(one << 32)},
                         big {(one << 63)}, big {(one << 63) + 1}, big {so::isqrt_of(umax)},
                         big {so::isqrt_of(umax) - 1}, big {(one << 48) + 12345}, big {0xFFFFFFFFFFFFFFFEULL},
                         big {0xB504F333F9DE6484ULL}, big {0xB504F333F9DE6485ULL}})
    {
        for (int d {-2}; d <= 2; ++d)
        {
            put(k * k + d);
            put(k * (k + 1) + d);
        }
    }
    const auto random_value = [&]
    {
        const auto len {static_cast<int>(rng() % 129)};
        if (len == 0)
        {
            return big {0};
        }
        big v {(big {rng()} << 64) | big {rng()}};
        v &= (one << len) - 1;
        v |= one << (len - 1);
        return v;
    };
    std::vector<big> uv {us.begin(), us.end()};
    std::printf("edge values: %zu\n", uv.size());
    for (const auto& a : uv)
    {
        unary_u(a);
        unary_i(from_pattern_signed(a));
    }
    for (std::uint64_t i {0}; i < n_random; ++i)
    {
        const auto a {random_value()};
        unary_u(a);
        unary_i(from_pattern_signed(a));
        // Perfect squares and neighbours for isqrt.
        const big k {random_value() >> 64};
        for (int d {-1}; d <= 1; ++d)
        {
            const big s {k * k + d};
            if (s >= 0 && s <= umax)
            {
                const auto x {sn::opaque(so::from_z<u128>(s))};
                eq("isqrt(square)", s, 0, so::isqrt_of(s), so::to_z(isqrt(x)));
            }
        }
    }
    // Binary functions: a thinned cross of the edges plus random pairs.
    std::vector<big> thin {};
    for (std::size_t i {0}; i < uv.size(); i += 3)
    {
        thin.push_back(uv[i]);
    }
    thin.push_back(umax);
    thin.push_back(imax);
    thin.push_back(imax + 1);
    for (const auto& a : thin)
    {
        for (const auto& b : thin)
        {
            binary_u(a, b);
            binary_i(from_pattern_signed(a), from_pattern_signed(b));
        }
    }
    for (std::uint64_t i {0}; i < n_random; ++i)
    {
        const auto a {random_value()};
        const auto b {random_value()};
        binary_u(a, b);
        binary_i(from_pattern_signed(a), from_pattern_signed(b));
        // Common factors for gcd and lcm.
        const big f {random_value() >> 70};
        const big p {(random_value() >> 80) * f};
        const big q {(random_value() >> 80) * f};
        binary_u(p, q);
        binary_i(p, -q);
        binary_i(-p, -q);
    }
    // ipow: every base edge with small exponents, and bases at the roots of MAX.
    for (int e {0}; e <= 130; ++e)
    {
        for (const auto& base : {big {0}, big {1}, big {2}, big {3}, big {5}, big {7}, big {10}, big {15}, big {16},
                                 big {255}, big {256}, big {65535}, big {65536}, big {(one << 32) - 1}, big {one << 32},
                                 big {(one << 32) + 1}, big {(one << 64) - 1}, big {one << 64}, big {(one << 64) + 1},
                                 big {umax}, big {umax - 1}, big {so::isqrt_of(umax)}, big {so::isqrt_of(umax) + 1}})
        {
            pow_u(base, big {e});
        }
    }
    for (int e {2}; e <= 128; ++e)
    {
        // Largest base whose e-th power fits, and its successor.
        big lo {1};
        big hi {one << (128 / e + 1)};
        while (lo < hi)
        {
            const big m {(lo + hi + 1) / 2};
            big r {1};
            for (int i {0}; i < e && r <= umax; ++i)
            {
                r *= m;
            }
            if (r <= umax)
            {
                lo = m;
            }
            else
            {
                hi = m - 1;
            }
        }
        pow_u(lo, big {e});
        pow_u(lo + 1, big {e});
        pow_u(lo - 1, big {e});
    }
    std::printf("util: cases=%llu violations=%llu\n", static_cast<unsigned long long>(g_cases),
                static_cast<unsigned long long>(g_violations));
    return g_violations != 0 ? 1 : 0;
}
