// L05-F1 H9: narrowing conversions on policy forms ignore the policy (C.POLICY.CONV.1):
// std::domain_error when the value does not fit, the value otherwise, no handler call, no exit.

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace bsn = boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

static int g_calls {0};

struct rec_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind, const T v, const char*) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            ++g_calls;
        }
        return v;
    }
};

static long long n_cases {0};
static long long n_bad {0};

template <class S, class D>
static void conv(const char* sn_, const char* dn, const big& v)
{
    const S x {sn::opaque(so::from_z<S>(v))};
    const big lo {so::to_z(std::numeric_limits<D>::min())};
    const big hi {so::to_z(std::numeric_limits<D>::max())};
    const bool fits {v >= lo && v <= hi};
    g_calls = 0;
    int exc {0};
    big got {};
    try
    {
        got = so::to_z(static_cast<D>(x));
    }
    catch (const std::domain_error&)
    {
        exc = 3;
    }
    catch (...)
    {
        exc = 5;
    }
    ++n_cases;
    const bool ok {fits ? (exc == 0 && got == v) : exc == 3};
    if (!ok || g_calls != 0)
    {
        ++n_bad;
        if (n_bad < 50)
        {
            std::printf("VIOLATION: %s -> %s v=%s exc %d got %s calls %d\n", sn_, dn, v.str().c_str(), exc, got.str().c_str(), g_calls);
        }
    }
}

template <class S, class... Ds>
static void all(const char* sn_)
{
    using B = typename S::basis_type;
    const big lo {so::to_z(std::numeric_limits<B>::min())};
    const big hi {so::to_z(std::numeric_limits<B>::max())};
    std::vector<big> vals {};
    for (const int bits : {7, 8, 15, 16, 31, 32, 63, 64, 127})
    {
        for (int d {-2}; d <= 2; ++d)
        {
            vals.push_back((big {1} << bits) + d);
            vals.push_back(-(big {1} << bits) + d);
        }
    }
    vals.push_back(0);
    vals.push_back(lo);
    vals.push_back(hi);
    const char* names[] {"8", "16", "32", "64"};
    for (const auto& v : vals)
    {
        if (v < lo || v > hi)
        {
            continue;
        }
        int i {0};
        (conv<S, Ds>(sn_, names[i++], v), ...);
    }
}

int main()
{
    all<bsn::sat_i16, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("sat_i16");
    all<bsn::sat_i32, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("sat_i32");
    all<bsn::sat_i64, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("sat_i64");
    all<bsn::sat_i128, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("sat_i128");
    all<bsn::strict_i16, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("strict_i16");
    all<bsn::strict_i32, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("strict_i32");
    all<bsn::strict_i64, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("strict_i64");
    all<bsn::strict_i128, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("strict_i128");
    all<bsn::basic_i16<rec_h>, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("rec_i16");
    all<bsn::basic_i32<rec_h>, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("rec_i32");
    all<bsn::basic_i64<rec_h>, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("rec_i64");
    all<bsn::basic_i128<rec_h>, std::int8_t, std::int16_t, std::int32_t, std::int64_t>("rec_i128");
    all<bsn::sat_u16, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("sat_u16");
    all<bsn::sat_u32, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("sat_u32");
    all<bsn::sat_u64, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("sat_u64");
    all<bsn::sat_u128, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("sat_u128");
    all<bsn::strict_u16, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("strict_u16");
    all<bsn::strict_u32, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("strict_u32");
    all<bsn::strict_u64, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("strict_u64");
    all<bsn::strict_u128, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("strict_u128");
    all<bsn::basic_u16<rec_h>, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("rec_u16");
    all<bsn::basic_u32<rec_h>, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("rec_u32");
    all<bsn::basic_u64<rec_h>, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("rec_u64");
    all<bsn::basic_u128<rec_h>, std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>("rec_u128");
    std::printf("total cases %lld, bad %lld\n", n_cases, n_bad);
    return n_bad == 0 ? 0 : 1;
}
