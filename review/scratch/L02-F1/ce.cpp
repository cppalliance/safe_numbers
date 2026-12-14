// L02-F1: constant evaluation vs runtime, dense on the 128-bit frontiers.
// Each chunk digests every non-throwing form (and the throwing operators on success inputs) over
// frontier-biased pairs. The digest is computed once as a constant expression and once at runtime
// from an opaque seed; any difference is a divergence between the two contexts.
// Build: -DSN_SEED=<n> -DSN_CHUNKS=<n> -DSN_PAIRS=<n> -DSN_SIGNED=<0|1>

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <utility>

#ifndef SN_SEED
#define SN_SEED 1
#endif
#ifndef SN_CHUNKS
#define SN_CHUNKS 8
#endif
#ifndef SN_PAIRS
#define SN_PAIRS 128
#endif
#ifndef SN_SIGNED
#define SN_SIGNED 0
#endif

using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;

namespace
{

struct fallback_handler
{
    template <class T>
    constexpr T on_error(error_kind, const T v, const char*) const noexcept
    {
        return v;
    }
};

struct kind_handler
{
    template <class T>
    constexpr T on_error(const error_kind k, const T, const char*) const noexcept
    {
        return T {static_cast<std::uint64_t>(static_cast<int>(k)) + 1000U};
    }
};

struct rng
{
    std::uint64_t s;

    constexpr std::uint64_t next() noexcept
    {
        s += 0x9E3779B97F4A7C15ULL;
        auto z {s};
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
};

constexpr void mix(std::uint64_t& h, const std::uint64_t v) noexcept
{
    h ^= v;
    h *= 0x100000001B3ULL;
    h ^= h >> 29;
}

template <class T>
constexpr void mixv(std::uint64_t& h, const T& x) noexcept
{
    const auto b {static_cast<typename T::basis_type>(x)};
    mix(h, static_cast<std::uint64_t>(b.low));
    mix(h, static_cast<std::uint64_t>(b.high));
}

template <class T>
constexpr void mixo(std::uint64_t& h, const std::optional<T>& x) noexcept
{
    mix(h, x.has_value() ? 1U : 2U);
    if (x.has_value())
    {
        mixv(h, *x);
    }
}

template <class T>
constexpr void mixp(std::uint64_t& h, const std::pair<T, bool>& x) noexcept
{
    mixv(h, x.first);
    mix(h, x.second ? 3U : 4U);
}

// A 128-bit pattern with a uniformly drawn bit length, built from words only.
constexpr U gen_u(rng& r) noexcept
{
    const auto sel {r.next() % 16};
    if (sel == 0)
    {
        constexpr std::uint64_t f {UINT64_MAX};
        const U specials[] {U {0, 0}, U {0, 1}, U {f, f}, U {f, f - 1}, U {0, f}, U {1, 0}, U {1, 1},
                            U {f >> 1, f}, U {1ULL << 63, 0}, U {1ULL << 63, 1}, U {0, 1ULL << 63}, U {0, 2},
                            U {0, 0xFFFFFFFFULL}, U {0, 0x100000000ULL}, U {0xFFFFFFFFULL, 0}, U {f, 0}};
        return specials[r.next() % 16];
    }
    const auto len {r.next() % 129};
    if (len == 0)
    {
        return U {0, 0};
    }
    auto hi {r.next()};
    auto lo {r.next()};
    const auto style {r.next() % 6};
    if (style == 0)
    {
        lo = UINT64_MAX;
    }
    else if (style == 1)
    {
        lo = 0;
    }
    else if (style == 2)
    {
        lo |= 0xFFFFFFFF00000000ULL;
    }
    if (len <= 64)
    {
        hi = 0;
        if (len < 64)
        {
            lo &= (1ULL << len) - 1;
        }
        lo |= 1ULL << (len - 1);
    }
    else
    {
        const auto hl {len - 64};
        if (hl < 64)
        {
            hi &= (1ULL << hl) - 1;
        }
        hi |= 1ULL << (hl - 1);
    }
    return U {hi, lo};
}

constexpr I to_i(const U v) noexcept
{
    return I {static_cast<std::int64_t>(v.high), v.low};
}

// Two's complement negation on words.
constexpr U neg_words(const U v) noexcept
{
    const auto lo {~v.low + 1U};
    const auto hi {~v.high + (lo == 0U ? 1U : 0U)};
    return U {hi, lo};
}

#if SN_SIGNED == 0

using T = u128;
using S = sat_u128;
using X = strict_u128;
using HF = basic_u128<fallback_handler>;
using HK = basic_u128<kind_handler>;
using B = U;

constexpr void gen_pair(rng& r, B& a, B& b) noexcept
{
    a = gen_u(r);
    b = gen_u(r);
    const auto mode {r.next() % 4};
    if (mode == 0 && b != U {0, 0})
    {
        // Multiplication frontier: a = floor(MAX / b) + {-1, 0, 1, 2}.
        const U q {U {UINT64_MAX, UINT64_MAX} / b};
        a = q + U {0, r.next() % 4} - U {0, 1};
    }
    else if (mode == 1)
    {
        // Addition frontier: a + b = MAX + {-1, 0, 1, 2}.
        b = U {UINT64_MAX, UINT64_MAX} - a + U {0, r.next() % 4} - U {0, 1};
    }
}

#else

using T = i128;
using S = sat_i128;
using X = strict_i128;
using HF = basic_i128<fallback_handler>;
using HK = basic_i128<kind_handler>;
using B = I;

constexpr void gen_pair(rng& r, B& a, B& b) noexcept
{
    auto ua {gen_u(r)};
    auto ub {gen_u(r)};
    const auto mode {r.next() % 4};
    if (mode == 0)
    {
        // Multiplication frontier in magnitudes, with M by sign.
        const auto neg_a {(r.next() & 1U) != 0U};
        const auto neg_b {(r.next() & 1U) != 0U};
        auto mb {ub};
        mb.high &= UINT64_MAX >> 1; // |b| <= 2^127 - 1
        if (mb != U {0, 0})
        {
            const U m {neg_a != neg_b ? U {1ULL << 63, 0} : U {UINT64_MAX >> 1, UINT64_MAX}};
            auto ma {m / mb + U {0, r.next() % 4} - U {0, 1}};
            if (ma.high > (1ULL << 63) || (ma.high == (1ULL << 63) && ma.low != 0U))
            {
                ma = U {1ULL << 63, 0};
            }
            if (!neg_a && ma.high == (1ULL << 63))
            {
                ma = U {UINT64_MAX >> 1, UINT64_MAX};
            }
            ua = neg_a ? neg_words(ma) : ma;
            ub = neg_b ? neg_words(mb) : mb;
        }
    }
    else if (mode == 1)
    {
        // Addition frontier: b = MAX - a + d or MIN - a + d, as bit patterns.
        const U target {(r.next() & 1U) != 0U ? U {UINT64_MAX >> 1, UINT64_MAX} : U {1ULL << 63, 0}};
        ub = target - ua + U {0, r.next() % 4} - U {0, 1};
    }
    else if (mode == 2)
    {
        // Bit-length-uniform magnitudes with random signs.
        ua.high &= UINT64_MAX >> 1;
        ub.high &= UINT64_MAX >> 1;
        if ((r.next() & 1U) != 0U)
        {
            ua = neg_words(ua);
        }
        if ((r.next() & 1U) != 0U)
        {
            ub = neg_words(ub);
        }
    }
    a = to_i(ua);
    b = to_i(ub);
}

#endif

constexpr std::uint64_t chunk(const std::uint64_t seed, const std::uint64_t idx)
{
    rng r {seed * 0x2545F4914F6CDD1DULL + idx * 0x9E3779B97F4A7C15ULL + 12345U};
    std::uint64_t h {0xCBF29CE484222325ULL};
    for (int i {0}; i < SN_PAIRS; ++i)
    {
        B ra {};
        B rb {};
        gen_pair(r, ra, rb);
        mix(h, static_cast<std::uint64_t>(ra.low));
        mix(h, static_cast<std::uint64_t>(ra.high));
        mix(h, static_cast<std::uint64_t>(rb.low));
        mix(h, static_cast<std::uint64_t>(rb.high));
        const T a {ra};
        const T b {rb};
        const S sa {ra};
        const S sb {rb};
        const HF fa {ra};
        const HF fb {rb};
        const HK ka {ra};
        const HK kb {rb};
        const auto b_zero {rb == B {0}};

        const auto c_add {checked_add(a, b)};
        const auto c_sub {checked_sub(a, b)};
        const auto c_mul {checked_mul(a, b)};
        const auto c_div {checked_div(a, b)};
        const auto c_mod {checked_mod(a, b)};
        mixo(h, c_add);
        mixo(h, c_sub);
        mixo(h, c_mul);
        mixo(h, c_div);
        mixo(h, c_mod);
        mixp(h, overflowing_add(a, b));
        mixp(h, overflowing_sub(a, b));
        mixp(h, overflowing_mul(a, b));
        mixv(h, saturating_add(a, b));
        mixv(h, saturating_sub(a, b));
        mixv(h, saturating_mul(a, b));
        mixv(h, sa + sb);
        mixv(h, sa - sb);
        mixv(h, sa * sb);
        if (!b_zero)
        {
            mixp(h, overflowing_div(a, b));
            mixp(h, overflowing_mod(a, b));
            mixv(h, saturating_div(a, b));
            mixv(h, saturating_mod(a, b));
            mixv(h, sa / sb);
            mixv(h, sa % sb);
        }
        mixv(h, fa + fb);
        mixv(h, fa - fb);
        mixv(h, fa * fb);
        mixv(h, fa / fb);
        mixv(h, fa % fb);
        mixv(h, ka + kb);
        mixv(h, ka - kb);
        mixv(h, ka * kb);
        mixv(h, ka / kb);
        mixv(h, ka % kb);

        // Throwing and strict operators on success inputs only.
        if (c_add.has_value())
        {
            mixv(h, a + b);
            mixv(h, X {ra} + X {rb});
            mixv(h, add<overflow_policy::throw_exception>(a, b));
        }
        if (c_sub.has_value())
        {
            mixv(h, a - b);
            mixv(h, X {ra} - X {rb});
        }
        if (c_mul.has_value())
        {
            mixv(h, a * b);
            mixv(h, X {ra} * X {rb});
            mixv(h, mul<overflow_policy::throw_exception>(a, b));
            mixv(h, strict_mul(a, b));
        }
        if (c_div.has_value())
        {
            mixv(h, a / b);
            mixv(h, X {ra} / X {rb});
        }
        if (c_mod.has_value())
        {
            mixv(h, a % b);
            mixv(h, X {ra} % X {rb});
        }

#ifdef SN_PLANT
        // Planted fault: one pair of chunk 3 digests differently at runtime.
        if (!std::is_constant_evaluated() && idx == 3 && i == 17)
        {
            mix(h, 99U);
        }
#endif
        const auto ord {a <=> b};
        mix(h, ord < 0 ? 5U : (ord > 0 ? 6U : 7U));
        mix(h, (a == b ? 1U : 0U) | (a < b ? 2U : 0U) | (a <= b ? 4U : 0U) | (a > b ? 8U : 0U) | (a >= b ? 16U : 0U));

        {
            auto y {sa};
            ++y;
            mixv(h, y);
            auto z {sa};
            --z;
            mixv(h, z);
            auto p {fa};
            mixv(h, p++);
            mixv(h, p);
            auto q {ka};
            mixv(h, --q);
        }

#if SN_SIGNED == 0
        {
            // Shift counts: small, around the width, and the raw second operand.
            const T cnt {U {0, static_cast<std::uint64_t>(rb.low % 140U)}};
            const S scnt {U {0, static_cast<std::uint64_t>(rb.low % 140U)}};
            const HF fcnt {U {0, static_cast<std::uint64_t>(rb.low % 140U)}};
            const auto c_shl {checked_shl(a, cnt)};
            const auto c_shr {checked_shr(a, cnt)};
            mixo(h, c_shl);
            mixo(h, c_shr);
            mixo(h, checked_shl(a, b));
            mixo(h, checked_shr(a, b));
            mixp(h, overflowing_shl(a, cnt));
            mixp(h, overflowing_shr(a, cnt));
            mixp(h, overflowing_shl(a, b));
            mixv(h, saturating_shl(a, cnt));
            mixv(h, saturating_shr(a, cnt));
            mixv(h, sa << scnt);
            mixv(h, sa >> scnt);
            mixv(h, fa << fcnt);
            mixv(h, fa >> fcnt);
            mixv(h, fa << fb);
            mixv(h, ka >> kb);
            if (c_shl.has_value())
            {
                mixv(h, a << cnt);
            }
            if (c_shr.has_value())
            {
                mixv(h, a >> cnt);
            }
            mixv(h, a & b);
            mixv(h, a | b);
            mixv(h, a ^ b);
            mixv(h, ~a);
        }
#else
        mixv(h, -sa);
        mixv(h, -fa);
        mixv(h, -ka);
        if (ra != std::numeric_limits<I>::min())
        {
            mixv(h, -a);
        }
#endif
    }
    return h;
}

template <std::uint64_t Seed, std::uint64_t Idx>
inline constexpr std::uint64_t ce_digest {chunk(Seed, Idx)};

template <std::size_t... Is>
constexpr auto ce_table(std::index_sequence<Is...>)
{
    return std::array<std::uint64_t, sizeof...(Is)> {ce_digest<SN_SEED, Is>...};
}

} // namespace

int main()
{
    static constexpr auto ce {ce_table(std::make_index_sequence<SN_CHUNKS> {})};
    auto bad {0};
    for (std::uint64_t i {0}; i < SN_CHUNKS; ++i)
    {
        const auto rt {chunk(sn::opaque(static_cast<std::uint64_t>(SN_SEED)), sn::opaque(i))};
        if (rt != ce[i])
        {
            ++bad;
            std::printf("VIOLATION: constexpr and runtime digests differ: signed=%d seed=%llu chunk=%llu pairs=%d ce=%016llx rt=%016llx\n",
                        SN_SIGNED, static_cast<unsigned long long>(SN_SEED), static_cast<unsigned long long>(i),
                        SN_PAIRS, static_cast<unsigned long long>(ce[i]), static_cast<unsigned long long>(rt));
        }
    }
    std::printf("ce: signed=%d seed=%d chunks=%d pairs=%d mismatching_chunks=%d\n", SN_SIGNED, SN_SEED, SN_CHUNKS,
                SN_PAIRS, bad);
    return bad != 0 ? 1 : 0;
}
