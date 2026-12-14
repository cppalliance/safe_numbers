// Input generator for the L04-F1 constexpr-vs-runtime differential.
// Usage: gen <bits> <signed 0|1> <scale> > inputs_<type>.inc
// Emits input pairs as 128-bit two's-complement words plus the oracle's error class per op,
// which the differential TU uses only to skip erroring inputs inside constexpr loops.

#include "oracle/edge_values.hpp"
#include "oracle/int_oracle.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace so = sn::oracle;
using so::big;

static int g_bits {};
static bool g_signed {};
static big g_min {};
static big g_max {};

static bool in_range(const big& v)
{
    return v >= g_min && v <= g_max;
}

static void words(const big& v, std::uint64_t& hi, std::uint64_t& lo)
{
    const big u {v < 0 ? big {v + (big {1} << 128)} : v};
    lo = static_cast<std::uint64_t>(u & big {UINT64_MAX});
    hi = static_cast<std::uint64_t>((u >> 64) & big {UINT64_MAX});
}

struct pair_set
{
    std::vector<std::pair<big, big>> v {};
    std::set<std::pair<big, big>> seen {};

    void add(const big& a, const big& b)
    {
        if (in_range(a) && in_range(b) && seen.insert({a, b}).second)
        {
            v.emplace_back(a, b);
        }
    }
};

static big from_limbs(const std::vector<std::uint64_t>& limbs, const int limb_bits)
{
    big u {0};
    for (const auto l : limbs)
    {
        u = (u << limb_bits) | big {l};
    }
    // Reinterpret as the type's two's-complement value
    if (g_signed && u > g_max)
    {
        u -= big {1} << g_bits;
    }
    return u;
}

static void emit_cls(const char* name, const so::op o, const std::vector<std::pair<big, big>>& v)
{
    const so::int_type t {g_bits, g_signed};
    std::printf("inline constexpr unsigned char %s[] {", name);
    for (std::size_t i {0}; i < v.size(); ++i)
    {
        const auto x {so::exact(o, t, v[i].first, v[i].second)};
        std::printf("%s%d", i == 0 ? "" : ",", static_cast<int>(x.e));
    }
    std::printf("};\n");
}

static void emit_pairs(const char* name, const std::vector<std::pair<big, big>>& v)
{
    std::printf("inline constexpr raw2 %s[] {\n", name);
    for (const auto& p : v)
    {
        std::uint64_t ah {};
        std::uint64_t al {};
        std::uint64_t bh {};
        std::uint64_t bl {};
        words(p.first, ah, al);
        words(p.second, bh, bl);
        std::printf("{0x%llxULL,0x%llxULL,0x%llxULL,0x%llxULL},\n", static_cast<unsigned long long>(ah),
                    static_cast<unsigned long long>(al), static_cast<unsigned long long>(bh),
                    static_cast<unsigned long long>(bl));
    }
    std::printf("};\n");
}

int main(const int argc, char** argv)
{
    if (argc < 4)
    {
        return 2;
    }
    g_bits = std::atoi(argv[1]);
    g_signed = std::atoi(argv[2]) != 0;
    const int scale {std::atoi(argv[3])};
    const so::int_type t {g_bits, g_signed};
    g_min = so::min_of<big>(t);
    g_max = so::max_of<big>(t);
    const int n {g_bits};

    // Core values: small, extremes, half-width boundaries, limb-structured patterns
    std::vector<big> core {};
    const auto push = [&](const big& v)
    {
        if (!in_range(v))
        {
            return;
        }
        for (const auto& x : core)
        {
            if (x == v)
            {
                return;
            }
        }
        core.push_back(v);
    };
    for (int i {0}; i <= 3; ++i)
    {
        push(big {i});
        push(big {-i});
        push(g_max - i);
        push(g_min + i);
    }
    const big half {big {1} << (n / 2)};
    for (int d {-1}; d <= 1; ++d)
    {
        push(half + d);
        push(-(half + d));
        push((big {1} << (n - 1)) + d);
        push((big {1} << (n - 2)) + d);
        push(-((big {1} << (n - 2)) + d));
    }
    const big root {so::isqrt_of(g_max)};
    push(root);
    push(root + 1);
    push(-root);
    push(-(root + 1));
    push(big {10});
    push(big {-10});
    push(big {7});
    push(big {-7});
    // Limb patterns: two limbs of n/2 bits each from a small alphabet
    {
        const int lb {n / 2};
        const std::uint64_t ones {lb == 64 ? ~std::uint64_t {0} : ((std::uint64_t {1} << lb) - 1)};
        const std::uint64_t top {std::uint64_t {1} << (lb - 1)};
        const std::vector<std::uint64_t> alpha {0, 1, 2, top - 1, top, top + 1, ones - 1, ones};
        for (const auto h : alpha)
        {
            for (const auto l : alpha)
            {
                push(from_limbs({h, l}, lb));
            }
        }
    }

    pair_set ps {};
    for (const auto& a : core)
    {
        for (const auto& b : core)
        {
            ps.add(a, b);
        }
    }

    // The 8-bit space is small enough to take whole
    if (n == 8)
    {
        for (big a {g_min}; a <= g_max; ++a)
        {
            for (big b {g_min}; b <= g_max; ++b)
            {
                ps.add(a, b);
            }
        }
    }

    // Wider value set for frontiers
    const auto edges {sn::edges::int_edges_z(n, g_signed)};
    std::vector<big> wide {core};
    for (std::size_t i {0}; i < edges.size(); i += static_cast<std::size_t>(n >= 64 ? 3 : 1))
    {
        wide.push_back(edges[i]);
    }

    // Addition and subtraction frontiers
    for (const auto& a : wide)
    {
        for (int d {-1}; d <= 1; ++d)
        {
            ps.add(a, g_max - a + d);
            ps.add(a, g_min - a + d);
            ps.add(a, a - g_max + d);
            ps.add(a, a - g_min + d);
        }
    }
    // Multiplication frontiers: floor(MAX / |a|) and floor(|MIN| / |a|) with neighbours and signs
    for (const auto& a : wide)
    {
        if (a == 0)
        {
            continue;
        }
        const big m {so::abs_of(a)};
        for (const big& lim : {g_max, big {-g_min}, big {g_max + 1}})
        {
            if (lim == 0)
            {
                continue;
            }
            const big q {lim / m};
            for (int d {-1}; d <= 1; ++d)
            {
                ps.add(a, q + d);
                ps.add(a, -(q + d));
                ps.add(q + d, a);
                ps.add(-(q + d), a);
            }
        }
    }
    // Division: dividends against divisors near them and near their roots
    for (const auto& a : wide)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            ps.add(a, a + d);
            ps.add(a, -(a + d));
            ps.add(a, a / 2 + d);
            ps.add(a, a / 3 + d);
            ps.add(a, so::isqrt_of(so::abs_of(a)) + d);
        }
    }

    // Random: limb-structured (4 limbs of n/4 bits) and bit-length-uniform values
    std::mt19937_64 rng {20261211ULL + static_cast<std::uint64_t>(n) * 2 + (g_signed ? 1 : 0)};
    {
        const int lb {n / 4};
        const std::uint64_t ones {(std::uint64_t {1} << lb) - 1};
        const std::uint64_t top {std::uint64_t {1} << (lb - 1)};
        const std::vector<std::uint64_t> alpha {0, 1, 2, top - 1, top, top + 1, ones - 1, ones};
        const auto pick = [&]
        {
            std::vector<std::uint64_t> l {};
            for (int i {0}; i < 4; ++i)
            {
                l.push_back(alpha[rng() % alpha.size()]);
            }
            return from_limbs(l, lb);
        };
        for (int i {0}; i < 600 * scale; ++i)
        {
            ps.add(pick(), pick());
        }
    }
    {
        const auto pick = [&]
        {
            const int len {static_cast<int>(rng() % static_cast<std::uint64_t>(n + 1))};
            big u {0};
            for (int i {0}; i < 4; ++i)
            {
                u = (u << 64) | big {rng()};
            }
            u &= (big {1} << len) - 1;
            if (len > 0 && (rng() & 1) != 0)
            {
                u |= big {1} << (len - 1);
            }
            if (g_signed)
            {
                if (u > g_max)
                {
                    u = g_max;
                }
                if ((rng() & 1) != 0)
                {
                    u = -u;
                }
            }
            return u;
        };
        for (int i {0}; i < 600 * scale; ++i)
        {
            ps.add(pick(), pick());
        }
    }

    // Constructed division inputs (argv[4] present): u = v * q + r for divisors with every
    // normalization shift and quotients and remainders at the ends of their ranges, which
    // reach the quotient-estimate correction and add-back paths of a multiword division
    if (argc > 4)
    {
        const int hb {n / 2};
        const big hmax {(big {1} << hb) - 1};
        std::vector<big> vhs {};
        for (int k {0}; k < hb; k += (hb > 16 ? 3 : 1))
        {
            vhs.emplace_back(big {1} << k);
            vhs.emplace_back((big {1} << (k + 1)) - 1);
            vhs.emplace_back((big {1} << k) + 1);
        }
        vhs.push_back(hmax);
        vhs.push_back(hmax - 1);
        const std::vector<big> vls {big {0}, big {1}, big {2}, big {(big {1} << (hb - 1)) - 1}, big {big {1} << (hb - 1)},
                                    big {(big {1} << (hb - 1)) + 1}, big {hmax - 1}, hmax};
        const std::vector<big> qs {big {1}, big {2}, big {3}, big {(big {1} << (hb - 1)) - 1}, big {big {1} << (hb - 1)},
                                   big {(big {1} << (hb - 1)) + 1}, big {hmax - 2}, big {hmax - 1}, hmax, big {hmax + 1},
                                   big {hmax + 2}};
        const big umax {g_signed ? g_max : g_max};
        for (const auto& vh : vhs)
        {
            for (const auto& vl : vls)
            {
                for (const big& v : {big {(vh << hb) | vl}, vh, big {vl + 1}})
                {
                    if (v == 0)
                    {
                        continue;
                    }
                    for (const auto& q : qs)
                    {
                        for (const big& r : {big {0}, big {1}, big {v - 1}, big {v - 2}, big {v / 2}})
                        {
                            if (r < 0 || r >= v)
                            {
                                continue;
                            }
                            const big u {v * q + r};
                            if (u > umax)
                            {
                                continue;
                            }
                            ps.add(u, v);
                            if (g_signed)
                            {
                                ps.add(-u, v);
                                ps.add(u, -v);
                                ps.add(-u, -v);
                            }
                        }
                    }
                    // The largest dividends against this divisor
                    ps.add(umax, v);
                    ps.add(umax - 1, v);
                    ps.add(umax - v, v);
                    ps.add(umax - v + 1, v);
                }
            }
        }
    }

    std::printf("// generated by gen.cpp: bits=%d signed=%d pairs=%zu\n", n, g_signed ? 1 : 0, ps.v.size());
    emit_pairs("in_bin", ps.v);
    emit_cls("cls_add", so::op::add, ps.v);
    emit_cls("cls_sub", so::op::sub, ps.v);
    emit_cls("cls_mul", so::op::mul, ps.v);
    emit_cls("cls_div", so::op::div, ps.v);
    emit_cls("cls_mod", so::op::mod, ps.v);

    // Unary inputs (the second word is unused)
    pair_set us {};
    for (const auto& a : wide)
    {
        us.add(a, big {0});
    }
    emit_pairs("in_un", us.v);
    emit_cls("cls_inc", so::op::inc, us.v);
    emit_cls("cls_dec", so::op::dec, us.v);
    if (g_signed)
    {
        emit_cls("cls_neg", so::op::neg, us.v);
    }
    else
    {
        // Shift inputs: value against count
        pair_set ss {};
        std::vector<big> counts {};
        for (int s {0}; s <= n + 2; ++s)
        {
            counts.emplace_back(s);
        }
        for (const big& s : {big {2 * n - 1}, big {2 * n}, big {2 * n + 1}, big {255}, big {256}, big {257},
                             big {65535}, big {65536}, big {(big {1} << 32) - 1}, big {big {1} << 32},
                             big {(big {1} << 32) + 1}, big {(big {1} << 63)}, big {(big {1} << 64) - 1},
                             big {big {1} << 64}, big {(big {1} << 64) + 1}, big {(big {1} << 64) + 127},
                             big {(big {1} << 127)}, g_max, big {g_max - 1}, big {g_max - n}, big {g_max - n + 1}})
        {
            if (in_range(s))
            {
                counts.push_back(s);
            }
        }
        std::vector<big> vals {};
        for (int k {0}; k < n; ++k)
        {
            // Thin the single-bit values for wide types; the all-ones values keep every bit width
            vals.emplace_back((big {1} << k) - 1);
            if (n <= 32 || k % 4 == 0 || k <= 2 || k >= n - 3 || (k >= 62 && k <= 66))
            {
                vals.emplace_back(big {1} << k);
                vals.emplace_back((big {1} << k) + 1);
            }
        }
        vals.push_back(g_max);
        vals.push_back(g_max - 1);
        vals.emplace_back(0);
        for (const auto& a : vals)
        {
            for (const auto& s : counts)
            {
                ss.add(a, s);
            }
        }
        emit_pairs("in_sh", ss.v);
        emit_cls("cls_shl", so::op::shl, ss.v);
        emit_cls("cls_shr", so::op::shr, ss.v);
    }
    return 0;
}
