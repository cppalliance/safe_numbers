// Boundary input sets (PLAN 6.2; HARNESS.md "edge values").
//
//   constexpr auto e {sn::edges::int_edges<std::int16_t>()};   // e.v[0 .. e.n), constexpr, builtins <= 64 bits
//   auto z {sn::edges::int_edges_z(128, false)};               // std::vector<cpp_int>, any width
//   sn::edges::float_edges<double>                              // constexpr array of bit patterns
//
// Integers: 0, +-1, +-2, MIN, MIN+1, MAX, MAX-1, +-2^k and +-(2^k +- 1), floor(sqrt(MAX)) +- 1,
// floor(sqrt(|MIN|)) +- 1, and the multiplication frontiers floor(MAX/b), +1 (and floor(|MIN|/b),
// +1 negated) for a spread of b. Floats: +-0, subnormal extremes, MIN/MAX normal, +-1, +-inf,
// quiet and signaling NaNs of both signs with several payloads. No safe_numbers header is used.

#ifndef SN_HARNESS_EDGE_VALUES_HPP
#define SN_HARNESS_EDGE_VALUES_HPP

#include <boost/multiprecision/cpp_int.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

namespace sn::edges
{

// Divisors used for the multiplication frontiers.
inline constexpr std::uint64_t frontier_divisors[] {2,
                                                    3,
                                                    5,
                                                    7,
                                                    10,
                                                    15,
                                                    16,
                                                    17,
                                                    100,
                                                    127,
                                                    128,
                                                    255,
                                                    256,
                                                    257,
                                                    1000,
                                                    4095,
                                                    65535,
                                                    65536,
                                                    65537,
                                                    1000000,
                                                    2147483647ULL,
                                                    2147483648ULL,
                                                    4294967295ULL,
                                                    4294967296ULL,
                                                    4294967297ULL,
                                                    9007199254740992ULL,
                                                    9223372036854775807ULL};

template <class M>
constexpr M isqrt_m(const M& v)
{
    M lo {0};
    M hi {v};
    while (lo < hi)
    {
        M mid {hi - (hi - lo) / 2}; // upper middle, never overflows
        if (mid <= v / mid)
        {
            lo = mid;
        }
        else
        {
            hi = mid - 1;
        }
    }
    return lo;
}

// Applies every rule; add(neg, magnitude) receives candidate values, the sink filters the range.
// M is the magnitude type: std::uint64_t (bits <= 64, constexpr) or cpp_int.
template <class M, class Add>
constexpr void edge_rules(const int bits, const bool is_signed, Add&& add)
{
    const int vb {is_signed ? bits - 1 : bits};
    const M maxm {(((M {1} << (vb - 1)) - 1) * 2) + 1};
    const M minm {is_signed ? M {M {1} << (bits - 1)} : M {0}};
    const auto both = [&](const M& m)
    {
        add(false, m);
        if (is_signed)
        {
            add(true, m);
        }
    };
    both(M {0});
    both(M {1});
    both(M {2});
    add(false, maxm);
    add(false, maxm - 1);
    if (is_signed)
    {
        add(true, minm);
        add(true, minm - 1);
    }
    for (int k {0}; k < bits; ++k)
    {
        const M p {M {1} << k};
        both(p - 1);
        both(p);
        both(p + 1);
    }
    const M s {isqrt_m(maxm)};
    both(s - 1);
    both(s);
    both(s + 1);
    if (is_signed)
    {
        const M t {isqrt_m(minm)};
        add(true, t - 1);
        add(true, t);
        add(true, t + 1);
    }
    for (const auto d : frontier_divisors)
    {
        const M b {d};
        if (b > maxm)
        {
            continue;
        }
        both(b);
        add(false, maxm / b);
        add(false, maxm / b + 1);
        if (is_signed)
        {
            add(true, minm / b);
            add(true, minm / b + 1);
        }
    }
}

template <class B, std::size_t Cap = 640>
struct edge_set
{
    std::array<B, Cap> v {};
    std::size_t n {0};

    constexpr void insert(const B x)
    {
        for (std::size_t i {0}; i < n; ++i)
        {
            if (v[i] == x)
            {
                return;
            }
        }
        v[n++] = x;
    }
};

// Edge values of a builtin integer type up to 64 bits, as a constant expression.
template <class B>
constexpr edge_set<B> int_edges()
{
    static_assert(std::is_integral_v<B> && sizeof(B) <= 8);
    using U = std::make_unsigned_t<B>;
    constexpr bool sgn {std::is_signed_v<B>};
    constexpr int bits {static_cast<int>(sizeof(B) * 8)};
    constexpr std::uint64_t maxm {static_cast<std::uint64_t>(std::numeric_limits<B>::max())};
    constexpr std::uint64_t minm {sgn ? maxm + 1 : 0};
    edge_set<B> s {};
    edge_rules<std::uint64_t>(bits, sgn,
                              [&](const bool neg, const std::uint64_t m)
                              {
                                  if (!neg && m <= maxm)
                                  {
                                      s.insert(static_cast<B>(m));
                                  }
                                  else if (neg && m > 0 && m <= minm)
                                  {
                                      s.insert(static_cast<B>(static_cast<U>(U {0} - static_cast<U>(m))));
                                  }
                              });
    return s;
}

// Edge values of any width (128 included) as exact integers.
inline std::vector<boost::multiprecision::cpp_int> int_edges_z(const int bits, const bool is_signed)
{
    using big = boost::multiprecision::cpp_int;
    const big maxm {(big {1} << (is_signed ? bits - 1 : bits)) - 1};
    const big minm {is_signed ? big {big {1} << (bits - 1)} : big {0}};
    std::vector<big> out {};
    edge_rules<big>(bits, is_signed,
                    [&](const bool neg, const big& m)
                    {
                        const big v {neg ? big {-m} : m};
                        if ((!neg && m <= maxm) || (neg && m > 0 && m <= minm))
                        {
                            for (const auto& x : out)
                            {
                                if (x == v)
                                {
                                    return;
                                }
                            }
                            out.push_back(v);
                        }
                    });
    return out;
}

template <class F>
struct float_bits_table;

template <>
struct float_bits_table<float>
{
    static constexpr std::uint32_t v[] {
        0x00000000, 0x80000000,             // +0, -0
        0x00000001, 0x80000001,             // +-denorm_min
        0x007fffff, 0x807fffff,             // +-largest subnormal
        0x00800000, 0x80800000,             // +-min normal
        0x7f7fffff, 0xff7fffff,             // +-max
        0x7f7ffffe, 0x7f000000,             // max - ulp, 2^127
        0x3f800000, 0xbf800000,             // +-1
        0x3f800001, 0x40000000, 0x3f000000, // 1 + ulp, 2, 0.5
        0x34000000, 0x5f800000,             // epsilon, 2^64
        0x7f800000, 0xff800000,             // +-inf
        0x7fc00000, 0xffc00000,             // +-qNaN
        0x7fc00001, 0x7fffffff,             // qNaN with payloads
        0x7f800001, 0xff800001,             // +-sNaN, payload 1
        0x7fbfffff, 0x7fa00000,             // sNaN max payload, sNaN high payload
    };
};

template <>
struct float_bits_table<double>
{
    static constexpr std::uint64_t v[] {
        0x0000000000000000ULL, 0x8000000000000000ULL,                        // +0, -0
        0x0000000000000001ULL, 0x8000000000000001ULL,                        // +-denorm_min
        0x000fffffffffffffULL, 0x800fffffffffffffULL,                        // +-largest subnormal
        0x0010000000000000ULL, 0x8010000000000000ULL,                        // +-min normal
        0x7fefffffffffffffULL, 0xffefffffffffffffULL,                        // +-max
        0x7feffffffffffffeULL, 0x7fe0000000000000ULL,                        // max - ulp, 2^1023
        0x3ff0000000000000ULL, 0xbff0000000000000ULL,                        // +-1
        0x3ff0000000000001ULL, 0x4000000000000000ULL, 0x3fe0000000000000ULL, // 1 + ulp, 2, 0.5
        0x3cb0000000000000ULL, 0x43f0000000000000ULL,                        // epsilon, 2^64
        0x7ff0000000000000ULL, 0xfff0000000000000ULL,                        // +-inf
        0x7ff8000000000000ULL, 0xfff8000000000000ULL,                        // +-qNaN
        0x7ff8000000000001ULL, 0x7fffffffffffffffULL,                        // qNaN with payloads
        0x7ff0000000000001ULL, 0xfff0000000000001ULL,                        // +-sNaN, payload 1
        0x7ff7ffffffffffffULL, 0x7ff4000000000000ULL,                        // sNaN max payload, high payload
    };
};

// Bit patterns; convert with std::bit_cast<F> or sn::fp::from_bits<F>.
template <class F>
inline constexpr auto& float_edges {float_bits_table<F>::v};

} // namespace sn::edges

#endif // SN_HARNESS_EDGE_VALUES_HPP
