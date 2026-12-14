// Sweep: static_cast from every U and S policy form to every builtin integer target of the same
// signedness (including long, long long, builtin __int128 and Boost.Int128), at edge values.
// Expect the value when it fits, else std::domain_error (C.CONV.UINT.1, C.CONV.SINT.1, C.POLICY.CONV.1).
#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <random>
#include <stdexcept>
#include <string>
#include <typeinfo>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

static long checks {0};
static long violations {0};
static long skipped_pairs {0};

template <class B>
big builtin_to_z(const B v)
{
    if constexpr (sizeof(B) <= 8 && std::is_integral_v<B>)
    {
        return big {v};
    }
    else if constexpr (requires { v.high; v.low; })
    {
        return so::to_z(v);
    }
    else
    {
        // builtin 128-bit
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

template <class T, class B>
void one(const big& v, const char* tn, const char* bn, const bool target_signed)
{
    if constexpr (requires (T x) { static_cast<B>(x); })
    {
        const int bits {static_cast<int>(sizeof(B) * 8)};
        const big lo {target_signed ? big {-(big {1} << (bits - 1))} : big {0}};
        const big hi {target_signed ? big {(big {1} << (bits - 1)) - 1} : big {(big {1} << bits) - 1}};
        const auto x {sn::opaque(so::from_z<T>(v))};
        const bool fits {v >= lo && v <= hi};
        ++checks;
        std::string got;
        bool ok {false};
        try
        {
            const B r {static_cast<B>(x)};
            const big rz {builtin_to_z(r)};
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
                std::printf("VIOLATION: static_cast<%s>(%s{%s}) -> %s (fits=%d)\n", bn, tn, v.str().c_str(), got.c_str(), static_cast<int>(fits));
            }
        }
    }
    else
    {
        ++skipped_pairs;
    }
}

template <class T>
void run_unsigned(const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    auto vals {sn::edges::int_edges_z(t.bits, false)};
    std::mt19937_64 gen {42};
    for (int i {0}; i < 200; ++i)
    {
        big r {big {gen()} << 64};
        r += gen();
        r >>= static_cast<unsigned>(gen() % 128);
        r &= (big {1} << t.bits) - 1;
        vals.push_back(r);
    }
    for (const auto& v : vals)
    {
        one<T, unsigned char>(v, tn, "unsigned char", false);
        one<T, unsigned short>(v, tn, "unsigned short", false);
        one<T, unsigned int>(v, tn, "unsigned int", false);
        one<T, unsigned long>(v, tn, "unsigned long", false);
        one<T, unsigned long long>(v, tn, "unsigned long long", false);
#ifdef __SIZEOF_INT128__
        one<T, unsigned __int128>(v, tn, "unsigned __int128", false);
#endif
        one<T, boost::int128::uint128>(v, tn, "int128::uint128", false);
    }
}

template <class T>
void run_signed(const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    auto vals {sn::edges::int_edges_z(t.bits, true)};
    std::mt19937_64 gen {43};
    for (int i {0}; i < 200; ++i)
    {
        big r {big {gen()} << 64};
        r += gen();
        r >>= static_cast<unsigned>(gen() % 128);
        r &= (big {1} << (t.bits - 1)) - 1;
        if ((gen() & 1U) != 0)
        {
            r = -r - 1;
        }
        vals.push_back(r);
    }
    for (const auto& v : vals)
    {
        one<T, signed char>(v, tn, "signed char", true);
        one<T, short>(v, tn, "short", true);
        one<T, int>(v, tn, "int", true);
        one<T, long>(v, tn, "long", true);
        one<T, long long>(v, tn, "long long", true);
#ifdef __SIZEOF_INT128__
        one<T, __int128>(v, tn, "__int128", true);
#endif
        one<T, boost::int128::int128>(v, tn, "int128::int128", true);
    }
}

int main()
{
    using H = sn::recording_handler;
    run_unsigned<u8>("u8"); run_unsigned<u16>("u16"); run_unsigned<u32>("u32"); run_unsigned<u64>("u64"); run_unsigned<u128>("u128");
    run_unsigned<sat_u8>("sat_u8"); run_unsigned<sat_u16>("sat_u16"); run_unsigned<sat_u32>("sat_u32"); run_unsigned<sat_u64>("sat_u64"); run_unsigned<sat_u128>("sat_u128");
    run_unsigned<strict_u8>("strict_u8"); run_unsigned<strict_u16>("strict_u16"); run_unsigned<strict_u32>("strict_u32"); run_unsigned<strict_u64>("strict_u64"); run_unsigned<strict_u128>("strict_u128");
    run_unsigned<basic_u8<H>>("basic_u8<H>"); run_unsigned<basic_u16<H>>("basic_u16<H>"); run_unsigned<basic_u32<H>>("basic_u32<H>"); run_unsigned<basic_u64<H>>("basic_u64<H>"); run_unsigned<basic_u128<H>>("basic_u128<H>");
    run_signed<i8>("i8"); run_signed<i16>("i16"); run_signed<i32>("i32"); run_signed<i64>("i64"); run_signed<i128>("i128");
    run_signed<sat_i8>("sat_i8"); run_signed<sat_i16>("sat_i16"); run_signed<sat_i32>("sat_i32"); run_signed<sat_i64>("sat_i64"); run_signed<sat_i128>("sat_i128");
    run_signed<strict_i8>("strict_i8"); run_signed<strict_i16>("strict_i16"); run_signed<strict_i32>("strict_i32"); run_signed<strict_i64>("strict_i64"); run_signed<strict_i128>("strict_i128");
    run_signed<basic_i8<H>>("basic_i8<H>"); run_signed<basic_i16<H>>("basic_i16<H>"); run_signed<basic_i32<H>>("basic_i32<H>"); run_signed<basic_i64<H>>("basic_i64<H>"); run_signed<basic_i128<H>>("basic_i128<H>");
    std::printf("checks=%ld violations=%ld skipped(value,target) pairs=%ld handler calls=%ld\n", checks, violations, skipped_pairs, static_cast<long>(sn::record().calls));
#ifdef __SIZEOF_INT128__
    std::printf("is_unsigned_v<unsigned __int128>=%d is_signed_v<__int128>=%d\n", static_cast<int>(std::is_unsigned_v<unsigned __int128>), static_cast<int>(std::is_signed_v<__int128>));
#endif
    std::printf("sizeof(long)=%zu sizeof(void*)=%zu\n", sizeof(long), sizeof(void*));
    return violations != 0 ? 1 : 0;
}
