// L02-F1: numeric_limits and std::hash of the 128-bit types (C.LIMITS.INT.1, C.UTIL.HASH.1).
#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include <cstdio>
#include <functional>
#include <limits>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

struct h { template <class T> constexpr T on_error(error_kind, T v, const char*) const noexcept { return v; } };

int bad {0};

template <class T>
void limits(const char* tn, const bool is_signed)
{
    using L = std::numeric_limits<T>;
    const big one {1};
    const big lo {is_signed ? big {-(one << 127)} : big {0}};
    const big hi {is_signed ? big {(one << 127) - 1} : big {(one << 128) - 1}};
    const auto ok {L::is_specialized && L::is_integer && L::is_exact && L::is_bounded && L::radix == 2 &&
                   L::is_signed == is_signed && L::digits == (is_signed ? 127 : 128) && L::digits10 == 38 &&
                   so::to_z((L::min)()) == lo && so::to_z((L::max)()) == hi && so::to_z(L::lowest()) == lo};
    if (!ok)
    {
        ++bad;
        std::printf("VIOLATION: numeric_limits<%s>: digits=%d digits10=%d is_signed=%d min=%s max=%s lowest=%s\n", tn,
                    L::digits, L::digits10, static_cast<int>(L::is_signed), so::to_z((L::min)()).str().c_str(),
                    so::to_z((L::max)()).str().c_str(), so::to_z(L::lowest()).str().c_str());
    }
}

template <class T>
void hashes(const char* tn)
{
    using B = typename T::basis_type;
    for (const big& v : {big {0}, big {1}, big {(big {1} << 64)}, big {(big {1} << 64) + 1}, big {(big {1} << 100) + 7}, big {(big {1} << 127) - 1}})
    {
        const auto x {so::from_z<T>(v)};
        const auto y {so::from_z<T>(v)};
        if (std::hash<T> {}(x) != std::hash<T> {}(y) || std::hash<T> {}(x) != std::hash<B> {}(static_cast<B>(x)))
        {
            ++bad;
            std::printf("VIOLATION: std::hash<%s> of %s differs from the Boost.Int128 hash or between equal values\n", tn, v.str().c_str());
        }
    }
}

int main()
{
    limits<u128>("u128", false);
    limits<sat_u128>("sat_u128", false);
    limits<strict_u128>("strict_u128", false);
    limits<basic_u128<h>>("basic_u128<h>", false);
    limits<i128>("i128", true);
    limits<sat_i128>("sat_i128", true);
    limits<strict_i128>("strict_i128", true);
    limits<basic_i128<h>>("basic_i128<h>", true);
    hashes<u128>("u128");
    hashes<i128>("i128");
    hashes<sat_u128>("sat_u128");
    std::printf("misc: violations=%d\n", bad);
    return bad != 0 ? 1 : 0;
}
