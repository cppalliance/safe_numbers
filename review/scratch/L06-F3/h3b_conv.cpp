// H3b: conversions out of bounded types to builtin and safe integer targets (C.BOUNDED.CONV.1), plus
// construction (C.BOUNDED.CTOR.1). Oracle: cpp_int range checks.
#include <boost/safe_numbers.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
using boost::int128::int128;
using boost::int128::uint128;

static long long g_cases {};
static long long g_bad {};

template <class U>
big to_big(const U& v)
{
    if constexpr (std::is_integral_v<U>)
    {
        return big {v};
    }
    else if constexpr (requires { v.high; v.low; })
    {
        big r {big {static_cast<std::uint64_t>(v.high)} << 64};
        r += big {static_cast<std::uint64_t>(v.low)};
        if (std::numeric_limits<U>::is_signed && (static_cast<std::uint64_t>(v.high) >> 63) != 0)
        {
            r -= big {1} << 128;
        }
        return r;
    }
    else
    {
        return to_big(static_cast<typename U::basis_type>(v));
    }
}

template <class U>
U from_big(const big& z)
{
    if constexpr (std::is_integral_v<U>)
    {
        return static_cast<U>(z);
    }
    else
    {
        const big u {z < 0 ? big {z + (big {1} << 128)} : z};
        const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
        const auto hi {static_cast<std::uint64_t>(u >> 64)};
        if constexpr (std::numeric_limits<U>::is_signed)
        {
            return U {static_cast<std::int64_t>(hi), lo};
        }
        else
        {
            return U {hi, lo};
        }
    }
}

template <class T>
struct builtin_of
{
    using type = T;
};
template <class T>
    requires requires { typename T::basis_type; }
struct builtin_of<T>
{
    using type = typename T::basis_type;
};

template <class B, class To>
void conv(const std::string& type, const char* to_name, const B& b, const big& a)
{
    using raw_to = typename builtin_of<To>::type;
    const big tmin {to_big((std::numeric_limits<raw_to>::min)())};
    const big tmax {to_big((std::numeric_limits<raw_to>::max)())};
    const bool fits {a >= tmin && a <= tmax};
    ++g_cases;
    try
    {
        const auto r {static_cast<To>(b)};
        const big got {to_big(r)};
        if (!fits || got != a)
        {
            ++g_bad;
            std::printf("VIOLATION: %s{%s} -> %s: %s, returned %s\n", type.c_str(), a.str().c_str(), to_name,
                        fits ? "value must be preserved" : "std::domain_error due", got.str().c_str());
        }
    }
    catch (const std::domain_error&)
    {
        if (fits)
        {
            ++g_bad;
            std::printf("VIOLATION: %s{%s} -> %s: fits, but threw std::domain_error\n", type.c_str(), a.str().c_str(), to_name);
        }
    }
    catch (const std::exception& e)
    {
        ++g_bad;
        std::printf("VIOLATION: %s{%s} -> %s: threw other exception %s\n", type.c_str(), a.str().c_str(), to_name, e.what());
    }
}

template <class B>
void sweep(const std::string& type, const big& lo, const big& hi)
{
    using basis = typename B::basis_type;
    using under = typename basis::basis_type;
    const big tmin {to_big((std::numeric_limits<under>::min)())};
    const big tmax {to_big((std::numeric_limits<under>::max)())};

    std::vector<big> cand {};
    const std::vector<big> bases {lo, hi, big {(lo + hi) / 2}, big {0}, tmin, tmax, big {127}, big {128}, big {255}, big {256}, big {32767}, big {32768},
                                  big {65535}, big {65536}, big {2147483647}, big {2147483648LL}, big {4294967295LL}, big {4294967296LL},
                                  big {(big {1} << 63) - 1}, big {big {1} << 63}, big {(big {1} << 64) - 1}, big {big {1} << 64},
                                  big {(big {1} << 127) - 1}, big {big {1} << 127}, big {-128}, big {-129}, big {-32768}, big {-32769},
                                  big {-2147483648LL}, big {-2147483649LL}, big {-(big {1} << 63)}, big {-(big {1} << 63) - 1}};
    for (const auto& base : bases)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            cand.push_back(big {base + d});
        }
    }

    const auto before {g_bad};
    for (const auto& a : cand)
    {
        if (a < tmin || a > tmax)
        {
            continue;
        }
        // construction: basis type and underlying type
        const bool in_dom {a >= lo && a <= hi};
        for (int form {}; form < 2; ++form)
        {
            ++g_cases;
            try
            {
                const auto u {sn::opaque(from_big<under>(a))};
                const B b {form == 0 ? B {basis {u}} : B {u}};
                if (!in_dom || to_big(static_cast<under>(b)) != a)
                {
                    ++g_bad;
                    std::printf("VIOLATION: %s constructed from %s (in domain: %d), holds %s\n", type.c_str(), a.str().c_str(), static_cast<int>(in_dom),
                                to_big(static_cast<under>(b)).str().c_str());
                }
            }
            catch (const std::domain_error&)
            {
                if (in_dom)
                {
                    ++g_bad;
                    std::printf("VIOLATION: %s construction from in-domain %s threw\n", type.c_str(), a.str().c_str());
                }
            }
        }
        if (!in_dom)
        {
            continue;
        }
        const B b {sn::opaque(from_big<under>(a))};
        if constexpr (std::numeric_limits<under>::is_signed)
        {
            conv<B, std::int8_t>(type, "int8_t", b, a);
            conv<B, std::int16_t>(type, "int16_t", b, a);
            conv<B, std::int32_t>(type, "int32_t", b, a);
            conv<B, std::int64_t>(type, "int64_t", b, a);
            conv<B, int128>(type, "int128", b, a);
            conv<B, long>(type, "long", b, a);
            conv<B, long long>(type, "long long", b, a);
            conv<B, i8>(type, "i8", b, a);
            conv<B, i16>(type, "i16", b, a);
            conv<B, i32>(type, "i32", b, a);
            conv<B, i64>(type, "i64", b, a);
            conv<B, i128>(type, "i128", b, a);
            conv<B, sat_i8>(type, "sat_i8", b, a);
            conv<B, strict_i16>(type, "strict_i16", b, a);
        }
        else
        {
            conv<B, std::uint8_t>(type, "uint8_t", b, a);
            conv<B, std::uint16_t>(type, "uint16_t", b, a);
            conv<B, std::uint32_t>(type, "uint32_t", b, a);
            conv<B, std::uint64_t>(type, "uint64_t", b, a);
            conv<B, uint128>(type, "uint128", b, a);
            conv<B, unsigned long>(type, "unsigned long", b, a);
            conv<B, unsigned long long>(type, "unsigned long long", b, a);
            conv<B, u8>(type, "u8", b, a);
            conv<B, u16>(type, "u16", b, a);
            conv<B, u32>(type, "u32", b, a);
            conv<B, u64>(type, "u64", b, a);
            conv<B, u128>(type, "u128", b, a);
            conv<B, sat_u8>(type, "sat_u8", b, a);
            conv<B, strict_u16>(type, "strict_u16", b, a);
        }
    }
    std::printf("%-44s mismatches=%lld\n", type.c_str(), g_bad - before);
}

int main()
{
    const big u128max {(big {1} << 128) - 1};
    sweep<bounded_uint<0U, 255U>>("bounded_uint<0,255>", 0, 255);
    sweep<bounded_uint<10U, 200U>>("bounded_uint<10,200>", 10, 200);
    sweep<bounded_uint<0U, 65535U>>("bounded_uint<0,65535>", 0, 65535);
    sweep<bounded_uint<100U, 300U>>("bounded_uint<100,300>", 100, 300);
    sweep<bounded_uint<0U, 4294967295U>>("bounded_uint<0,2^32-1>", 0, 4294967295LL);
    sweep<bounded_uint<70000U, 4000000000U>>("bounded_uint<70000,4e9>", 70000, 4000000000LL);
    sweep<bounded_uint<0ULL, 18446744073709551615ULL>>("bounded_uint<0,2^64-1>", 0, UINT64_MAX);
    sweep<bounded_uint<uint128 {0U, 0U}, uint128 {UINT64_MAX, UINT64_MAX}>>("bounded_uint<0,2^128-1>", 0, u128max);
    sweep<bounded_uint<uint128 {0U, 5U}, uint128 {1U, 0U}>>("bounded_uint<5,2^64>", 5, big {1} << 64);
    sweep<bounded_int<-128, 127>>("bounded_int<-128,127>", -128, 127);
    sweep<bounded_int<-100, 100>>("bounded_int<-100,100>", -100, 100);
    sweep<bounded_int<-32768, 32767>>("bounded_int<-32768,32767>", -32768, 32767);
    sweep<bounded_int<-1000, 50>>("bounded_int<-1000,50>", -1000, 50);
    sweep<bounded_int<INT32_MIN, INT32_MAX>>("bounded_int<INT32_MIN,INT32_MAX>", INT32_MIN, INT32_MAX);
    sweep<bounded_int<-100000, 100000>>("bounded_int<-100000,100000>", -100000, 100000);
    sweep<bounded_int<INT64_MIN, INT64_MAX>>("bounded_int<INT64_MIN,INT64_MAX>", INT64_MIN, INT64_MAX);
    sweep<bounded_int<-5000000000LL, 5000000000LL>>("bounded_int<-5e9,5e9>", -5000000000LL, 5000000000LL);
    sweep<bounded_int<(std::numeric_limits<int128>::min)(), (std::numeric_limits<int128>::max)()>>("bounded_int<I128_MIN,I128_MAX>", -(big {1} << 127), (big {1} << 127) - 1);
    sweep<bounded_int<int128 {-1, 0U}, int128 {1, 0U}>>("bounded_int<-2^64,2^64>", -(big {1} << 64), big {1} << 64);
    std::printf("cases=%lld bad=%lld\n", g_cases, g_bad);
    return g_bad != 0 ? 1 : 0;
}
