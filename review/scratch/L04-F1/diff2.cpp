// L04-F1 differential for bit, integer utility and numeric functions: constant evaluation vs runtime.
// Build: -DSN_FAM=u64 -DSN_BITS=64 -DSN_SIGNED=0 -DSN_INPUTS='"inc/inputs_u64.inc"' [-DSN_TRY]
// A predicate keeps each function inside its defined domain; it runs in both contexts.

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

#ifndef SN_STRIDE
#  define SN_STRIDE 1
#endif

struct raw2
{
    std::uint64_t ah;
    std::uint64_t al;
    std::uint64_t bh;
    std::uint64_t bl;
};

#include SN_INPUTS

using namespace boost::safe_numbers;

using t_thr = SN_FAM;
using basis_t = t_thr::basis_type;

// form: 0 value, 4 error, 5 skipped by the predicate
struct enc
{
    std::uint8_t form {0};
    std::uint64_t hi {0};
    std::uint64_t lo {0};
    std::uint64_t extra {0};

    constexpr bool operator==(const enc&) const = default;
};

template <class B>
constexpr void put_raw(enc& e, const B b)
{
    if constexpr (std::is_integral_v<B>)
    {
        if constexpr (std::is_signed_v<B>)
        {
            const auto s {static_cast<std::int64_t>(b)};
            e.lo = static_cast<std::uint64_t>(s);
            e.hi = s < 0 ? ~std::uint64_t {0} : std::uint64_t {0};
        }
        else
        {
            e.lo = static_cast<std::uint64_t>(b);
            e.hi = 0;
        }
    }
    else
    {
        e.lo = static_cast<std::uint64_t>(b.low);
        e.hi = static_cast<std::uint64_t>(b.high);
    }
}

template <class R>
constexpr enc encode(const R& r)
{
    enc e {};
    if constexpr (std::is_integral_v<R>)
    {
        put_raw(e, r);
    }
    else if constexpr (requires { r.trimmed_number; })
    {
        put_raw(e, r.trimmed_number);
        e.extra = static_cast<std::uint64_t>(r.number_of_removed_zeros);
    }
    else
    {
        put_raw(e, static_cast<typename R::basis_type>(r));
    }
    return e;
}

template <class T>
constexpr T make(const std::uint64_t hi, const std::uint64_t lo)
{
    using B = typename T::basis_type;
    if constexpr (std::is_integral_v<B>)
    {
        return T {static_cast<B>(lo)};
    }
    else if constexpr (std::numeric_limits<B>::is_signed)
    {
        return T {B {static_cast<std::int64_t>(hi), lo}};
    }
    else
    {
        return T {B {hi, lo}};
    }
}

template <class C>
constexpr enc eval_ct(const typename C::type a, const typename C::type b, const int k)
{
    enc e {};
    if (!C::pred(a, b, k))
    {
        e.form = 5;
        return e;
    }
#ifdef SN_TRY
    try
    {
        e = encode(C::apply(a, b, k));
    }
    catch (...)
    {
        e = enc {};
        e.form = 4;
    }
    return e;
#else
    return encode(C::apply(a, b, k));
#endif
}

template <class C>
enc eval_rt(const typename C::type a, const typename C::type b, const int k)
{
    enc e {};
    if (!C::pred(sn::opaque(a), sn::opaque(b), sn::opaque(k)))
    {
        e.form = 5;
        return e;
    }
    try
    {
        e = encode(C::apply(sn::opaque(a), sn::opaque(b), sn::opaque(k)));
    }
    catch (...)
    {
        e = enc {};
        e.form = 4;
    }
    return e;
}

constexpr int count_of(const raw2& r)
{
    // A rotation count in [-150, 149] derived from the second operand
    return static_cast<int>(r.bl % 300U) - 150;
}

template <class C, std::size_t N>
constexpr auto fill(const raw2 (&in)[N], const bool swap)
{
    std::array<enc, N> out {};
    for (std::size_t i {0}; i < N; i += SN_STRIDE)
    {
        const auto a {make<typename C::type>(in[i].ah, in[i].al)};
        const auto b {make<typename C::type>(in[i].bh, in[i].bl)};
        out[i] = swap ? eval_ct<C>(b, a, count_of(in[i])) : eval_ct<C>(a, b, count_of(in[i]));
    }
    return out;
}

static long g_bad {0};
static long g_cases {0};

template <class C, std::size_t N>
void compare(const raw2 (&in)[N], const std::array<enc, N>& ct, const bool swap)
{
    long bad {0};
    long skipped {0};
    long errors {0};
    for (std::size_t i {0}; i < N; i += SN_STRIDE)
    {
        const auto a {make<typename C::type>(in[i].ah, in[i].al)};
        const auto b {make<typename C::type>(in[i].bh, in[i].bl)};
        const enc rt {swap ? eval_rt<C>(b, a, count_of(in[i])) : eval_rt<C>(a, b, count_of(in[i]))};
        skipped += ct[i].form == 5 ? 1 : 0;
        errors += ct[i].form == 4 ? 1 : 0;
        if (!(rt == ct[i]))
        {
            ++bad;
            if (bad <= 8)
            {
                std::printf("MISMATCH %s%s [%zu] a=0x%016llx:%016llx b=0x%016llx:%016llx k=%d\n    constant form=%d 0x%016llx:%016llx extra=%llu\n    runtime  form=%d 0x%016llx:%016llx extra=%llu\n",
                            C::name, swap ? "(swapped)" : "", i, static_cast<unsigned long long>(in[i].ah),
                            static_cast<unsigned long long>(in[i].al), static_cast<unsigned long long>(in[i].bh),
                            static_cast<unsigned long long>(in[i].bl), count_of(in[i]), static_cast<int>(ct[i].form),
                            static_cast<unsigned long long>(ct[i].hi), static_cast<unsigned long long>(ct[i].lo),
                            static_cast<unsigned long long>(ct[i].extra), static_cast<int>(rt.form),
                            static_cast<unsigned long long>(rt.hi), static_cast<unsigned long long>(rt.lo),
                            static_cast<unsigned long long>(rt.extra));
            }
        }
    }
    std::printf("%-22s%s cases=%zu skipped=%ld ct_errors=%ld mismatches=%ld\n", C::name, swap ? "(swapped)" : "", N, skipped,
                errors, bad);
    g_bad += bad;
    g_cases += static_cast<long>(N);
}

#define SN_FN(NAME, PRED, EXPR)                                                                                        \
    struct NAME                                                                                                        \
    {                                                                                                                  \
        using type = t_thr;                                                                                            \
        static constexpr const char* name {#NAME};                                                                     \
        static constexpr bool pred([[maybe_unused]] const t_thr a, [[maybe_unused]] const t_thr b,                     \
                                   [[maybe_unused]] const int k)                                                       \
        {                                                                                                              \
            return PRED;                                                                                               \
        }                                                                                                              \
        static constexpr auto apply([[maybe_unused]] const t_thr a, [[maybe_unused]] const t_thr b,                    \
                                    [[maybe_unused]] const int k)                                                      \
        {                                                                                                              \
            return EXPR;                                                                                               \
        }                                                                                                              \
    };

#define SN_RUN1(NAME)                                                                                                  \
    {                                                                                                                  \
        static constexpr auto tab_a {fill<NAME>(in_bin, false)};                                                       \
        compare<NAME>(in_bin, tab_a, false);                                                                           \
        static constexpr auto tab_b {fill<NAME>(in_bin, true)};                                                        \
        compare<NAME>(in_bin, tab_b, true);                                                                            \
    }

#define SN_RUN2(NAME)                                                                                                  \
    {                                                                                                                  \
        static constexpr auto tab_a {fill<NAME>(in_bin, false)};                                                       \
        compare<NAME>(in_bin, tab_a, false);                                                                           \
    }

constexpr basis_t raw(const t_thr v)
{
    return static_cast<basis_t>(v);
}

constexpr basis_t zero {};
constexpr basis_t top_pow {static_cast<basis_t>(static_cast<basis_t>(1) << (SN_BITS - 1 - SN_SIGNED))};
constexpr basis_t t_min {std::numeric_limits<basis_t>::min()};
constexpr basis_t t_max {std::numeric_limits<basis_t>::max()};

// A conservative width of |v|, written without library bit functions
constexpr int mag_bits(basis_t v)
{
    int n {0};
    if (v < zero)
    {
        if (v == t_min)
        {
            return SN_BITS;
        }
        v = static_cast<basis_t>(zero - v);
    }
    while (v != zero)
    {
        v = static_cast<basis_t>(v / static_cast<basis_t>(2));
        ++n;
    }
    return n;
}

// Signed bitswap and i128 byteswap do not compile (out-of-framing note in the hunt log)
#if !(SN_SIGNED && SN_BITS == 128)
SN_FN(f_byteswap, true, byteswap(a))
#endif
#if !SN_SIGNED
SN_FN(f_bitswap, true, bitswap(a))
#endif
SN_FN(f_midpoint, true, midpoint(a, b))
SN_FN(f_gcd, !SN_SIGNED || (raw(a) != t_min && raw(b) != t_min), gcd(a, b))
SN_FN(f_lcm, (!SN_SIGNED || (raw(a) != t_min && raw(b) != t_min)) && mag_bits(raw(a)) + mag_bits(raw(b)) <= SN_BITS - SN_SIGNED,
      lcm(a, b))
#if SN_SIGNED
SN_FN(f_abs_diff, (raw(a) < zero) == (raw(b) < zero), abs_diff(a, b))
#else
SN_FN(f_abs_diff, true, abs_diff(a, b))
SN_FN(f_has_single_bit, true, has_single_bit(a))
SN_FN(f_bit_ceil, raw(a) <= top_pow, bit_ceil(a))
SN_FN(f_bit_floor, true, bit_floor(a))
SN_FN(f_bit_width, true, bit_width(a))
SN_FN(f_rotl, true, rotl(a, k))
SN_FN(f_rotr, true, rotr(a, k))
SN_FN(f_countl_zero, true, countl_zero(a))
SN_FN(f_countl_one, true, countl_one(a))
SN_FN(f_countr_zero, true, countr_zero(a))
SN_FN(f_countr_one, true, countr_one(a))
SN_FN(f_popcount, true, popcount(a))
SN_FN(f_isqrt, true, isqrt(a))
SN_FN(f_rtz, true, remove_trailing_zeros(a))
SN_FN(f_is_power_10, raw(a) != zero, is_power_10(a))
SN_FN(f_is_power_2, true, is_power_2(a))
SN_FN(f_ilog2, raw(a) != zero, ilog2(a))
SN_FN(f_ilog10, raw(a) != zero, ilog10(a))
SN_FN(f_ilog, raw(a) != zero && raw(b) >= static_cast<basis_t>(2), ilog(a, b))
#  ifdef SN_TRY
SN_FN(f_ipow, mag_bits(raw(b)) <= 9, ipow(a, b))
#  else
SN_FN(f_ipow, mag_bits(raw(b)) <= 9 && mag_bits(raw(a)) * static_cast<int>(static_cast<std::uint64_t>(raw(b))) <= SN_BITS,
      ipow(a, b))
#  endif
SN_FN(f_div_ceil, raw(b) != zero, div_ceil(a, b))
SN_FN(f_next_multiple,
      raw(b) != zero && (raw(a) % raw(b) == zero || static_cast<basis_t>(raw(a) - raw(a) % raw(b)) <= static_cast<basis_t>(t_max - raw(b))),
      next_multiple_of(a, b))
#endif

int main()
{
#if !(SN_SIGNED && SN_BITS == 128)
    SN_RUN1(f_byteswap)
#endif
#if !SN_SIGNED
    SN_RUN1(f_bitswap)
#endif
    SN_RUN2(f_midpoint)
    SN_RUN2(f_gcd)
    SN_RUN2(f_lcm)
    SN_RUN2(f_abs_diff)
#if !SN_SIGNED
    SN_RUN1(f_has_single_bit)
    SN_RUN1(f_bit_ceil)
    SN_RUN1(f_bit_floor)
    SN_RUN1(f_bit_width)
    SN_RUN1(f_rotl)
    SN_RUN1(f_rotr)
    SN_RUN1(f_countl_zero)
    SN_RUN1(f_countl_one)
    SN_RUN1(f_countr_zero)
    SN_RUN1(f_countr_one)
    SN_RUN1(f_popcount)
    SN_RUN1(f_isqrt)
    SN_RUN1(f_rtz)
    SN_RUN1(f_is_power_10)
    SN_RUN1(f_is_power_2)
    SN_RUN1(f_ilog2)
    SN_RUN1(f_ilog10)
    SN_RUN2(f_ilog)
    SN_RUN2(f_ipow)
    SN_RUN2(f_div_ceil)
    SN_RUN2(f_next_multiple)
#endif
    std::printf("TOTAL cases=%ld mismatches=%ld\n", g_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}
