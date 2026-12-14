// L02-F1: conversions between the 128-bit safe types and builtin integer types (C.CONV.UINT.1,
// C.CONV.SINT.1, C.POLICY.CONV.1), and widening conversions of the narrower types into 128 bits.

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"

#include <cstdint>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <typeinfo>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

namespace
{

std::uint64_t g_cases {0};
std::uint64_t g_violations {0};

// Exact value of a builtin or Boost.Int128 result, read through words only.
template <class V>
big value_of(const V v)
{
    if constexpr (std::is_same_v<V, unsigned __int128>)
    {
        return (big {static_cast<std::uint64_t>(v >> 64)} << 64) + big {static_cast<std::uint64_t>(v)};
    }
    else if constexpr (std::is_same_v<V, __int128>)
    {
        const auto u {static_cast<unsigned __int128>(v)};
        big r {(big {static_cast<std::uint64_t>(u >> 64)} << 64) + big {static_cast<std::uint64_t>(u)}};
        if ((static_cast<std::uint64_t>(u >> 64) >> 63) != 0)
        {
            r -= big {1} << 128;
        }
        return r;
    }
    else
    {
        return so::to_z(v);
    }
}

template <class B>
big min_of()
{
    return value_of<B>(std::numeric_limits<B>::min());
}

template <class B>
big max_of()
{
    return value_of<B>(std::numeric_limits<B>::max());
}

template <class T, class B>
void one(const char* tn, const char* bn, const big& x)
{
    ++g_cases;
    const auto tx {sn::opaque(so::from_z<T>(x))};
    const auto fits {x >= min_of<B>() && x <= max_of<B>()};
    std::string got {};
    auto ok {false};
    try
    {
        const B r {static_cast<B>(tx)};
        const big rv {value_of<B>(r)};
        ok = fits && rv == x;
        got = "value " + rv.str();
    }
    catch (const std::domain_error& e)
    {
        ok = !fits;
        got = std::string {"std::domain_error \""} + e.what() + "\"";
    }
    catch (const std::exception& e)
    {
        ok = false;
        got = std::string {"other exception "} + typeid(e).name() + " \"" + e.what() + "\"";
    }
    if (!ok)
    {
        ++g_violations;
        std::printf("VIOLATION: static_cast<%s>(%s{%s}): expected %s; observed %s\n", bn, tn, x.str().c_str(),
                    fits ? "the value" : "std::domain_error", got.c_str());
    }
}

std::vector<big> values(const bool is_signed, const int bits)
{
    std::set<big> s {};
    const big one {1};
    const big lo {is_signed ? big {-(one << (bits - 1))} : big {0}};
    const big hi {is_signed ? big {(one << (bits - 1)) - 1} : big {(one << bits) - 1}};
    const auto put = [&](const big& v)
    {
        if (v >= lo && v <= hi)
        {
            s.insert(v);
        }
        if (is_signed && -v >= lo && -v <= hi)
        {
            s.insert(-v);
        }
    };
    for (const int k : {0, 1, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 95, 96, 126, 127, 128})
    {
        for (int d {-3}; d <= 3; ++d)
        {
            put((one << k) + d);
        }
        // Low part fits a narrow type, high part does not.
        for (const int low : {0, 1, 5, 127, 128, 255, 32767, 65535})
        {
            put((one << k) + low);
            put((one << k) * 3 + low);
            put((one << 64) * ((one << (k % 64))) + low);
        }
    }
    put(lo);
    put(hi);
    put(lo + 1);
    put(hi - 1);
    return {s.begin(), s.end()};
}

template <class T>
struct tname;
#define SN_TN(X) template <> struct tname<X> { static constexpr const char* v {#X}; }
SN_TN(u128); SN_TN(i128); SN_TN(sat_u128); SN_TN(sat_i128); SN_TN(strict_u128); SN_TN(strict_i128);
SN_TN(u8); SN_TN(u16); SN_TN(u32); SN_TN(u64); SN_TN(i8); SN_TN(i16); SN_TN(i32); SN_TN(i64);
using rec_u128 = basic_u128<sn::recording_handler>;
using rec_i128 = basic_i128<sn::recording_handler>;
SN_TN(rec_u128); SN_TN(rec_i128);
#undef SN_TN

template <class T>
void unsigned_targets(const int bits)
{
    for (const auto& x : values(false, bits))
    {
        one<T, std::uint8_t>(tname<T>::v, "std::uint8_t", x);
        one<T, std::uint16_t>(tname<T>::v, "std::uint16_t", x);
        one<T, std::uint32_t>(tname<T>::v, "std::uint32_t", x);
        one<T, std::uint64_t>(tname<T>::v, "std::uint64_t", x);
        one<T, unsigned short>(tname<T>::v, "unsigned short", x);
        one<T, unsigned int>(tname<T>::v, "unsigned int", x);
        one<T, unsigned long>(tname<T>::v, "unsigned long", x);
        one<T, unsigned long long>(tname<T>::v, "unsigned long long", x);
        one<T, std::size_t>(tname<T>::v, "std::size_t", x);
        one<T, unsigned __int128>(tname<T>::v, "unsigned __int128", x);
        one<T, boost::int128::uint128>(tname<T>::v, "boost::int128::uint128", x);
    }
}

template <class T>
void signed_targets(const int bits)
{
    for (const auto& x : values(true, bits))
    {
        one<T, std::int8_t>(tname<T>::v, "std::int8_t", x);
        one<T, std::int16_t>(tname<T>::v, "std::int16_t", x);
        one<T, std::int32_t>(tname<T>::v, "std::int32_t", x);
        one<T, std::int64_t>(tname<T>::v, "std::int64_t", x);
        one<T, short>(tname<T>::v, "short", x);
        one<T, int>(tname<T>::v, "int", x);
        one<T, long>(tname<T>::v, "long", x);
        one<T, long long>(tname<T>::v, "long long", x);
        one<T, std::ptrdiff_t>(tname<T>::v, "std::ptrdiff_t", x);
        one<T, __int128>(tname<T>::v, "__int128", x);
        one<T, boost::int128::int128>(tname<T>::v, "boost::int128::int128", x);
    }
}

} // namespace

int main()
{
    unsigned_targets<u128>(128);
    unsigned_targets<sat_u128>(128);
    unsigned_targets<strict_u128>(128);
    unsigned_targets<rec_u128>(128);
    signed_targets<i128>(128);
    signed_targets<sat_i128>(128);
    signed_targets<strict_i128>(128);
    signed_targets<rec_i128>(128);
    // Narrower safe types into the 128-bit builtin and Boost.Int128 types (sign extension).
    unsigned_targets<u8>(8);
    unsigned_targets<u16>(16);
    unsigned_targets<u32>(32);
    unsigned_targets<u64>(64);
    signed_targets<i8>(8);
    signed_targets<i16>(16);
    signed_targets<i32>(32);
    signed_targets<i64>(64);
    std::printf("conv: cases=%llu violations=%llu handler_calls=%d\n", static_cast<unsigned long long>(g_cases),
                static_cast<unsigned long long>(g_violations), sn::record().calls);
    return g_violations != 0 ? 1 : 0;
}
