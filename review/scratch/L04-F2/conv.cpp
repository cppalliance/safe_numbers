// H4b: safe integer -> builtin conversions, constant evaluation vs runtime.
// fits: constant, value preserved in both contexts. does not fit: not constant, std::domain_error at runtime.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;
using u128b = boost::int128::uint128;
using i128b = boost::int128::int128;

struct fb_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind, const U value, const char*) const noexcept -> U
    {
        return value;
    }
};

constexpr int NF {18};

template <typename S, typename Bt>
constexpr auto frontier() -> std::array<S, NF>
{
    using SB = typename S::basis_type;
    constexpr SB smax {std::numeric_limits<SB>::max()};
    constexpr SB smin {std::numeric_limits<SB>::min()};
    std::array<S, NF> r {};
    r.fill(S {SB {0}});
    r[1] = S {SB {1}};
    r[2] = S {smax};
    r[3] = S {static_cast<SB>(smax - SB {1})};
    r[4] = S {static_cast<SB>(smax / SB {2})};
    r[5] = S {smin};
    if constexpr (std::numeric_limits<SB>::is_signed)
    {
        r[6] = S {static_cast<SB>(smin + SB {1})};
        r[7] = S {SB {-1}};
        r[8] = S {SB {-2}};
    }
    if constexpr (sizeof(Bt) < sizeof(SB))
    {
        constexpr SB bm {static_cast<SB>(std::numeric_limits<Bt>::max())};
        constexpr SB bn {static_cast<SB>(std::numeric_limits<Bt>::min())};
        r[9] = S {static_cast<SB>(bm - SB {1})};
        r[10] = S {bm};
        r[11] = S {static_cast<SB>(bm + SB {1})};
        r[12] = S {static_cast<SB>(bm + SB {2})};
        r[13] = S {static_cast<SB>(bm + bm)};
        if constexpr (std::numeric_limits<SB>::is_signed)
        {
            r[14] = S {static_cast<SB>(bn + SB {1})};
            r[15] = S {bn};
            r[16] = S {static_cast<SB>(bn - SB {1})};
            r[17] = S {static_cast<SB>(bn - SB {2})};
        }
    }
    return r;
}

template <typename S, typename Bt>
constexpr auto fits(const S x) -> bool
{
    using SB = typename S::basis_type;
    if constexpr (sizeof(Bt) < sizeof(SB))
    {
        const auto raw {static_cast<SB>(x)};
        return raw <= static_cast<SB>(std::numeric_limits<Bt>::max()) && raw >= static_cast<SB>(std::numeric_limits<Bt>::min());
    }
    else
    {
        return true;
    }
}

template <typename S, typename Bt, int K>
concept conv_ce = requires { typename std::integral_constant<int, ((void)static_cast<Bt>(frontier<S, Bt>()[K]), 0)>; };

static long n_cases {};
static long n_bad {};

template <typename S, typename Bt, int K>
void one(const char* sname, const char* bname)
{
    using SB = typename S::basis_type;
    constexpr S x {frontier<S, Bt>()[K]};
    constexpr bool ok {fits<S, Bt>(x)};
    constexpr bool ce {conv_ce<S, Bt, K>};
    ++n_cases;

    const auto rx {sn::opaque(x)};
    bool threw_domain {};
    bool threw_other {};
    Bt rt {};
    try
    {
        rt = static_cast<Bt>(rx);
    }
    catch (const std::domain_error&)
    {
        threw_domain = true;
    }
    catch (...)
    {
        threw_other = true;
    }

    const char* why {nullptr};
    if (ok)
    {
        if (!ce)
        {
            why = "value fits but the conversion is not a constant expression";
        }
        else if (threw_domain || threw_other)
        {
            why = "value fits but the conversion throws at runtime";
        }
        else if (static_cast<SB>(rt) != static_cast<SB>(x))
        {
            why = "runtime value differs";
        }
        else if constexpr (ce)
        {
            constexpr Bt cv {static_cast<Bt>(frontier<S, Bt>()[K])};
            if (cv != rt)
            {
                why = "constant value differs from runtime value";
            }
        }
    }
    else
    {
        if (ce)
        {
            why = "value does not fit but the conversion is a constant expression";
        }
        else if (!threw_domain)
        {
            why = threw_other ? "wrong exception type at runtime" : "value does not fit but no exception at runtime";
        }
    }
    if (why != nullptr)
    {
        ++n_bad;
        std::printf("MISMATCH %s -> %s input %d: %s\n", sname, bname, K, why);
    }
}

template <typename S, typename Bt>
void pair(const char* sname, const char* bname)
{
    if constexpr (requires (S s) { static_cast<Bt>(s); })
    {
        [&]<std::size_t... I>(std::index_sequence<I...>)
        {
            (one<S, Bt, static_cast<int>(I)>(sname, bname), ...);
        }(std::make_index_sequence<NF> {});
    }
    else
    {
        std::printf("note: %s -> %s does not compile\n", sname, bname);
    }
}

template <typename S>
void unsigned_src(const char* sname)
{
    pair<S, std::uint8_t>(sname, "uint8_t");
    pair<S, std::uint16_t>(sname, "uint16_t");
    pair<S, std::uint32_t>(sname, "uint32_t");
    pair<S, std::uint64_t>(sname, "uint64_t");
    pair<S, unsigned long>(sname, "unsigned long");
    pair<S, unsigned short>(sname, "unsigned short");
    pair<S, u128b>(sname, "uint128");
    pair<S, unsigned __int128>(sname, "unsigned __int128");
}

template <typename S>
void signed_src(const char* sname)
{
    pair<S, std::int8_t>(sname, "int8_t");
    pair<S, std::int16_t>(sname, "int16_t");
    pair<S, std::int32_t>(sname, "int32_t");
    pair<S, std::int64_t>(sname, "int64_t");
    pair<S, long>(sname, "long");
    pair<S, short>(sname, "short");
    pair<S, i128b>(sname, "int128");
    pair<S, __int128>(sname, "__int128");
}

int main()
{
    unsigned_src<u8>("u8"); unsigned_src<u16>("u16"); unsigned_src<u32>("u32"); unsigned_src<u64>("u64"); unsigned_src<u128>("u128");
    unsigned_src<sat_u8>("sat_u8"); unsigned_src<sat_u16>("sat_u16"); unsigned_src<sat_u32>("sat_u32"); unsigned_src<sat_u64>("sat_u64"); unsigned_src<sat_u128>("sat_u128");
    unsigned_src<strict_u16>("strict_u16"); unsigned_src<strict_u64>("strict_u64"); unsigned_src<strict_u128>("strict_u128");
    unsigned_src<basic_u16<fb_handler>>("h_u16"); unsigned_src<basic_u64<fb_handler>>("h_u64"); unsigned_src<basic_u128<fb_handler>>("h_u128");
    signed_src<i8>("i8"); signed_src<i16>("i16"); signed_src<i32>("i32"); signed_src<i64>("i64"); signed_src<i128>("i128");
    signed_src<sat_i8>("sat_i8"); signed_src<sat_i16>("sat_i16"); signed_src<sat_i32>("sat_i32"); signed_src<sat_i64>("sat_i64"); signed_src<sat_i128>("sat_i128");
    signed_src<strict_i16>("strict_i16"); signed_src<strict_i64>("strict_i64"); signed_src<strict_i128>("strict_i128");
    signed_src<basic_i16<fb_handler>>("h_i16"); signed_src<basic_i64<fb_handler>>("h_i64"); signed_src<basic_i128<fb_handler>>("h_i128");
    std::printf("cases %ld, mismatches %ld\n", n_cases, n_bad);
    return n_bad != 0 ? 1 : 0;
}
