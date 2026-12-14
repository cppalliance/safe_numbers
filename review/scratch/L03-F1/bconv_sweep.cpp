// Sweep: bounded_uint / bounded_int of every basis width to builtin targets (incl. 128-bit) and
// to library targets (default, sat, strict, handler forms). C.BOUNDED.CONV.1.
#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using boost::int128::uint128;
using boost::int128::int128;

static long checks {0};
static long violations {0};
static long not_compiled {0};

template <class B>
big any_to_z(const B v)
{
    if constexpr (std::is_integral_v<B> && sizeof(B) <= 8)
    {
        return big {v};
    }
    else if constexpr (requires { typename B::basis_type; } || requires { v.high; v.low; })
    {
        return so::to_z(v);
    }
    else
    {
#ifdef __SIZEOF_INT128__
        const auto u {static_cast<unsigned __int128>(v)};
        big r {big {static_cast<std::uint64_t>(u >> 64)} << 64};
        r += big {static_cast<std::uint64_t>(u)};
        if (static_cast<B>(-1) < static_cast<B>(0) && (static_cast<std::uint64_t>(u >> 64) >> 63) != 0)
        {
            r -= big {1} << 128;
        }
        return r;
#else
        return big {0};
#endif
    }
}

template <class Src, class Dst>
void one(const big& v, const char* sn_, const char* dn, const int bits, const bool target_signed)
{
    if constexpr (requires (Src x) { static_cast<Dst>(x); })
    {
        const big lo {target_signed ? big {-(big {1} << (bits - 1))} : big {0}};
        const big hi {target_signed ? big {(big {1} << (bits - 1)) - 1} : big {(big {1} << bits) - 1}};
        const auto x {sn::opaque(Src {so::from_z<typename Src::basis_type>(v)})};
        const bool fits {v >= lo && v <= hi};
        ++checks;
        std::string got;
        bool ok {false};
        try
        {
            const Dst r {static_cast<Dst>(x)};
            const big rz {any_to_z(r)};
            got = rz.str();
            ok = fits && rz == v;
        }
        catch (const std::domain_error& e)
        {
            got = std::string {"domain_error: "} + e.what();
            ok = !fits;
        }
        catch (const std::exception& e)
        {
            got = std::string {"other exception: "} + e.what();
        }
        if (!ok)
        {
            ++violations;
            if (violations < 60)
            {
                std::printf("VIOLATION: static_cast<%s>(%s{%s}) -> %s (fits=%d)\n", dn, sn_, v.str().c_str(), got.c_str(), static_cast<int>(fits));
            }
        }
    }
    else
    {
        ++not_compiled;
    }
}

using H = sn::recording_handler;

template <class Src>
void run_u(const char* name, const big& min, const big& max)
{
    auto vals {sn::edges::int_edges_z(128, false)};
    vals.push_back(min); vals.push_back(max); vals.push_back(min + 1); vals.push_back(max - 1);
    for (const auto& v : vals)
    {
        if (v < min || v > max) { continue; }
        one<Src, unsigned char>(v, name, "unsigned char", 8, false);
        one<Src, unsigned short>(v, name, "unsigned short", 16, false);
        one<Src, unsigned int>(v, name, "unsigned int", 32, false);
        one<Src, unsigned long>(v, name, "unsigned long", static_cast<int>(sizeof(long) * 8), false);
        one<Src, unsigned long long>(v, name, "unsigned long long", 64, false);
#ifdef __SIZEOF_INT128__
        one<Src, unsigned __int128>(v, name, "unsigned __int128", 128, false);
#endif
        one<Src, uint128>(v, name, "uint128", 128, false);
        one<Src, u8>(v, name, "u8", 8, false);
        one<Src, u16>(v, name, "u16", 16, false);
        one<Src, u32>(v, name, "u32", 32, false);
        one<Src, u64>(v, name, "u64", 64, false);
        one<Src, u128>(v, name, "u128", 128, false);
        one<Src, sat_u8>(v, name, "sat_u8", 8, false);
        one<Src, sat_u16>(v, name, "sat_u16", 16, false);
        one<Src, sat_u64>(v, name, "sat_u64", 64, false);
        one<Src, strict_u8>(v, name, "strict_u8", 8, false);
        one<Src, strict_u32>(v, name, "strict_u32", 32, false);
        one<Src, strict_u128>(v, name, "strict_u128", 128, false);
        one<Src, basic_u8<H>>(v, name, "basic_u8<H>", 8, false);
        one<Src, basic_u16<H>>(v, name, "basic_u16<H>", 16, false);
        one<Src, basic_u32<H>>(v, name, "basic_u32<H>", 32, false);
    }
}

template <class Src>
void run_s(const char* name, const big& min, const big& max)
{
    auto vals {sn::edges::int_edges_z(128, true)};
    vals.push_back(min); vals.push_back(max); vals.push_back(min + 1); vals.push_back(max - 1);
    for (const auto& v : vals)
    {
        if (v < min || v > max) { continue; }
        one<Src, signed char>(v, name, "signed char", 8, true);
        one<Src, short>(v, name, "short", 16, true);
        one<Src, int>(v, name, "int", 32, true);
        one<Src, long>(v, name, "long", static_cast<int>(sizeof(long) * 8), true);
        one<Src, long long>(v, name, "long long", 64, true);
#ifdef __SIZEOF_INT128__
        one<Src, __int128>(v, name, "__int128", 128, true);
#endif
        one<Src, int128>(v, name, "int128", 128, true);
        one<Src, i8>(v, name, "i8", 8, true);
        one<Src, i16>(v, name, "i16", 16, true);
        one<Src, i32>(v, name, "i32", 32, true);
        one<Src, i64>(v, name, "i64", 64, true);
        one<Src, i128>(v, name, "i128", 128, true);
        one<Src, sat_i8>(v, name, "sat_i8", 8, true);
        one<Src, sat_i16>(v, name, "sat_i16", 16, true);
        one<Src, sat_i64>(v, name, "sat_i64", 64, true);
        one<Src, strict_i8>(v, name, "strict_i8", 8, true);
        one<Src, strict_i32>(v, name, "strict_i32", 32, true);
        one<Src, strict_i128>(v, name, "strict_i128", 128, true);
        one<Src, basic_i8<H>>(v, name, "basic_i8<H>", 8, true);
        one<Src, basic_i16<H>>(v, name, "basic_i16<H>", 16, true);
        one<Src, basic_i32<H>>(v, name, "basic_i32<H>", 32, true);
    }
}

constexpr uint128 u128_hi {UINT64_C(0xC000000000000000), UINT64_C(0)};
constexpr uint128 u128_all {UINT64_MAX, UINT64_MAX};
constexpr int128 i128_lo {INT64_MIN, UINT64_C(0)};
constexpr int128 i128_hi {INT64_MAX, UINT64_MAX};
constexpr int128 i128_mid_lo {INT64_C(-4611686018427387904), UINT64_C(0)};
constexpr int128 i128_mid_hi {INT64_C(4611686018427387904), UINT64_C(0)};

int main()
{
    const big two64 {big {1} << 64};
    run_u<bounded_uint<0U, 200U>>("bounded_uint<0,200>", 0, 200);
    run_u<bounded_uint<0U, 255U>>("bounded_uint<0,255>", 0, 255);
    run_u<bounded_uint<10U, 60000U>>("bounded_uint<10,60000>", 10, 60000);
    run_u<bounded_uint<0U, 65535U>>("bounded_uint<0,65535>", 0, 65535);
    run_u<bounded_uint<0U, 4000000000U>>("bounded_uint<0,4e9>", 0, big {4000000000U});
    run_u<bounded_uint<5ULL, 18000000000000000000ULL>>("bounded_uint<5,1.8e19>", 5, big {18000000000000000000ULL});
    run_u<bounded_uint<0ULL, UINT64_MAX>>("bounded_uint<0,2^64-1>", 0, two64 - 1);
    run_u<bounded_uint<uint128 {0}, u128_hi>>("bounded_uint<0,0xC0..0>", 0, big {3} << 126);
    run_u<bounded_uint<uint128 {1000}, u128_all>>("bounded_uint<1000,2^128-1>", 1000, (big {1} << 128) - 1);

    run_s<bounded_int<-100, 100>>("bounded_int<-100,100>", -100, 100);
    run_s<bounded_int<-128, 127>>("bounded_int<-128,127>", -128, 127);
    run_s<bounded_int<-129, 100>>("bounded_int<-129,100>", -129, 100);
    run_s<bounded_int<-100, 128>>("bounded_int<-100,128>", -100, 128);
    run_s<bounded_int<-32768, 32767>>("bounded_int<-32768,32767>", -32768, 32767);
    run_s<bounded_int<-40000, 40000>>("bounded_int<-40000,40000>", -40000, 40000);
    run_s<bounded_int<INT32_MIN, INT32_MAX>>("bounded_int<i32 full>", big {INT32_MIN}, big {INT32_MAX});
    run_s<bounded_int<-5000000000LL, 5000000000LL>>("bounded_int<-5e9,5e9>", big {-5000000000LL}, big {5000000000LL});
    run_s<bounded_int<INT64_MIN, INT64_MAX>>("bounded_int<i64 full>", big {INT64_MIN}, big {INT64_MAX});
    run_s<bounded_int<i128_mid_lo, i128_mid_hi>>("bounded_int<-2^126,2^126>", -(big {1} << 126), big {1} << 126);
    run_s<bounded_int<i128_lo, i128_hi>>("bounded_int<i128 full>", -(big {1} << 127), (big {1} << 127) - 1);

    std::printf("checks=%ld violations=%ld not-compiled(value,target)=%ld\n", checks, violations, not_compiled);
    std::printf("basis sizes: %zu %zu %zu %zu\n", sizeof(bounded_int<-129, 100>), sizeof(bounded_int<-100, 128>), sizeof(bounded_int<-128, 127>), sizeof(bounded_uint<uint128 {0}, u128_hi>));
    return violations != 0 ? 1 : 0;
}
