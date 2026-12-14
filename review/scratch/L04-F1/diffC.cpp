// L04-F1 charconv differential: to_chars and from_chars of the safe integer types in constant
// evaluation vs runtime. Build: -DSN_FAM=u64 -DSN_BITS=64 -DSN_SIGNED=0 -DSN_INPUTS='"inc/inputs_u64.inc"'

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <system_error>
#include <type_traits>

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

struct enc
{
    int to_ec {0};
    int len {0};
    std::uint64_t hash {0};
    int short_ec {0};   // to_chars into a buffer one byte too small
    int from_ec {0};
    int consumed {0};
    std::uint64_t hi {0};
    std::uint64_t lo {0};
    int trunc_ec {0};   // from_chars of the text with one more digit appended
    std::uint64_t trunc_hi {0};
    std::uint64_t trunc_lo {0};

    constexpr bool operator==(const enc&) const = default;
};

template <class B>
constexpr void put_raw(std::uint64_t& hi, std::uint64_t& lo, const B b)
{
    if constexpr (std::is_integral_v<B>)
    {
        if constexpr (std::is_signed_v<B>)
        {
            const auto s {static_cast<std::int64_t>(b)};
            lo = static_cast<std::uint64_t>(s);
            hi = s < 0 ? ~std::uint64_t {0} : std::uint64_t {0};
        }
        else
        {
            lo = static_cast<std::uint64_t>(b);
            hi = 0;
        }
    }
    else
    {
        lo = static_cast<std::uint64_t>(b.low);
        hi = static_cast<std::uint64_t>(b.high);
    }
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

constexpr enc eval(const t_thr v, const int base)
{
    enc e {};
    char buf[160] {};
#ifdef SN_SKIP_BASE2_FULL
    // Clang rejects base 2 of a value that uses every bit (see finding); keep the rest comparable
    if (base == 2)
    {
        std::uint64_t vh {};
        std::uint64_t vl {};
        put_raw(vh, vl, static_cast<basis_t>(v));
        const bool top {SN_BITS == 128 ? (vh >> 63) != 0 : ((vl >> (SN_BITS - 1)) & 1U) != 0};
        const bool is_min {SN_SIGNED && top && (SN_BITS == 128 ? (vh << 1) == 0 && vl == 0 : (vl & ((std::uint64_t {1} << (SN_BITS - 1)) - 1)) == 0)};
        if (SN_SIGNED ? is_min : top)
        {
            e.to_ec = -77;
            return e;
        }
    }
#endif
    const auto r {boost::charconv::to_chars(buf, buf + 150, v, base)};
    e.to_ec = static_cast<int>(r.ec);
    e.len = static_cast<int>(r.ptr - buf);
    std::uint64_t h {1469598103934665603ULL};
    for (int i {0}; i < e.len && i < 150; ++i)
    {
        h = (h ^ static_cast<unsigned char>(buf[i])) * 1099511628211ULL;
    }
    e.hash = h;
    if (r.ec != std::errc {} || e.len <= 0)
    {
        return e;
    }
    char small[160] {};
    const auto rs {boost::charconv::to_chars(small, small + (e.len - 1), v, base)};
    e.short_ec = static_cast<int>(rs.ec);

    t_thr back {make<t_thr>(0, 5)};
    const auto rf {boost::charconv::from_chars(buf, buf + e.len, back, base)};
    e.from_ec = static_cast<int>(rf.ec);
    e.consumed = static_cast<int>(rf.ptr - buf);
    put_raw(e.hi, e.lo, static_cast<basis_t>(back));

    // One more digit: the largest digit of the base, which overflows for values near the limits
    buf[e.len] = base <= 10 ? static_cast<char>('0' + base - 1) : static_cast<char>('a' + base - 11);
    t_thr more {make<t_thr>(0, 5)};
    const auto rm {boost::charconv::from_chars(buf, buf + e.len + 1, more, base)};
    e.trunc_ec = static_cast<int>(rm.ec);
    put_raw(e.trunc_hi, e.trunc_lo, static_cast<basis_t>(more));
    return e;
}

constexpr int bases[] {2, 3, 5, 7, 8, 10, 11, 16, 17, 32, 35, 36};
constexpr std::size_t n_bases {std::size(bases)};

template <std::size_t N>
constexpr auto fill(const raw2 (&in)[N], const int base)
{
    std::array<enc, N> out {};
    for (std::size_t i {0}; i < N; ++i)
    {
        out[i] = eval(make<t_thr>(in[i].ah, in[i].al), base);
    }
    return out;
}

static long g_bad {0};
static long g_cases {0};
static long g_roundtrip_bad {0};

template <std::size_t N>
void compare(const raw2 (&in)[N], const std::array<enc, N>& ct, const int base)
{
    for (std::size_t i {0}; i < N; ++i)
    {
        const auto v {make<t_thr>(in[i].ah, in[i].al)};
        const enc rt {eval(sn::opaque(v), sn::opaque(base))};
        ++g_cases;
        // Round trip inside one context: the parsed value must be the value printed
        std::uint64_t vh {};
        std::uint64_t vl {};
        put_raw(vh, vl, static_cast<basis_t>(v));
        if (rt.to_ec == -77 && ct[i].to_ec == -77)
        {
            continue;
        }
        if (rt.to_ec != 0 || rt.from_ec != 0 || rt.hi != vh || rt.lo != vl || rt.consumed != rt.len ||
            ct[i].to_ec != 0 || ct[i].from_ec != 0 || ct[i].hi != vh || ct[i].lo != vl)
        {
            ++g_roundtrip_bad;
            if (g_roundtrip_bad <= 5)
            {
                std::printf("ROUNDTRIP base=%d v=0x%016llx:%016llx rt(to_ec=%d from_ec=%d 0x%llx:%llx len=%d consumed=%d) ct(to_ec=%d from_ec=%d 0x%llx:%llx)\n",
                            base, static_cast<unsigned long long>(vh), static_cast<unsigned long long>(vl), rt.to_ec, rt.from_ec,
                            static_cast<unsigned long long>(rt.hi), static_cast<unsigned long long>(rt.lo), rt.len, rt.consumed,
                            ct[i].to_ec, ct[i].from_ec, static_cast<unsigned long long>(ct[i].hi),
                            static_cast<unsigned long long>(ct[i].lo));
            }
        }
        if (!(rt == ct[i]))
        {
            ++g_bad;
            if (g_bad <= 10)
            {
                std::printf("MISMATCH base=%d v=0x%016llx:%016llx\n    constant to_ec=%d len=%d hash=%llx short_ec=%d from_ec=%d consumed=%d 0x%llx:%llx trunc_ec=%d 0x%llx:%llx\n    runtime  to_ec=%d len=%d hash=%llx short_ec=%d from_ec=%d consumed=%d 0x%llx:%llx trunc_ec=%d 0x%llx:%llx\n",
                            base, static_cast<unsigned long long>(vh), static_cast<unsigned long long>(vl), ct[i].to_ec, ct[i].len,
                            static_cast<unsigned long long>(ct[i].hash), ct[i].short_ec, ct[i].from_ec, ct[i].consumed,
                            static_cast<unsigned long long>(ct[i].hi), static_cast<unsigned long long>(ct[i].lo), ct[i].trunc_ec,
                            static_cast<unsigned long long>(ct[i].trunc_hi), static_cast<unsigned long long>(ct[i].trunc_lo),
                            rt.to_ec, rt.len, static_cast<unsigned long long>(rt.hash), rt.short_ec, rt.from_ec, rt.consumed,
                            static_cast<unsigned long long>(rt.hi), static_cast<unsigned long long>(rt.lo), rt.trunc_ec,
                            static_cast<unsigned long long>(rt.trunc_hi), static_cast<unsigned long long>(rt.trunc_lo));
            }
        }
    }
}

template <int Base>
void run()
{
    static constexpr auto tab {fill(in_un, Base)};
    compare(in_un, tab, Base);
    static constexpr auto tab2 {fill(in_bin, Base)};
    compare(in_bin, tab2, Base);
}

int main()
{
    run<2>();
    run<3>();
    run<5>();
    run<7>();
    run<8>();
    run<10>();
    run<11>();
    run<16>();
    run<17>();
    run<32>();
    run<35>();
    run<36>();
    std::printf("TOTAL cases=%ld mismatches=%ld roundtrip_bad=%ld\n", g_cases, g_bad, g_roundtrip_bad);
    return (g_bad == 0 && g_roundtrip_bad == 0) ? 0 : 1;
}
