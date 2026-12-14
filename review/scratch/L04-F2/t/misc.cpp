// H10: literals, numeric_limits and bounded charconv in constant evaluation vs runtime.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <array>
#include <bit>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

// ---- literals: in range is constant, out of range is not ----
static_assert(SN_IS_CONSTANT(255_u8) && !SN_IS_CONSTANT(256_u8));
static_assert(SN_IS_CONSTANT(0xFF_u8) && SN_IS_CONSTANT(0b11111111_u8) && SN_IS_CONSTANT(0377_u8) && !SN_IS_CONSTANT(0x100_u8));
static_assert(SN_IS_CONSTANT(65535_u16) && !SN_IS_CONSTANT(65536_u16));
static_assert(SN_IS_CONSTANT(4294967295_u32) && !SN_IS_CONSTANT(4294967296_u32));
static_assert(SN_IS_CONSTANT(18446744073709551615_u64));
static_assert(SN_IS_CONSTANT(127_i8) && !SN_IS_CONSTANT(128_i8));
static_assert(SN_IS_CONSTANT(32767_i16) && !SN_IS_CONSTANT(32768_i16));
static_assert(SN_IS_CONSTANT(2147483647_i32) && !SN_IS_CONSTANT(2147483648_i32));
static_assert(SN_IS_CONSTANT(9223372036854775807_i64) && !SN_IS_CONSTANT(9223372036854775808_i64));
static_assert(SN_IS_CONSTANT(-127_i8) && !SN_IS_CONSTANT(-128_i8));
static_assert(SN_IS_CONSTANT(1.5_f32) && SN_IS_CONSTANT(1.5_f64) && SN_IS_CONSTANT(0.0_f32) && SN_IS_CONSTANT(1e-50_f32) && SN_IS_CONSTANT(1e-320_f64));
static_assert(SN_IS_CONSTANT(3.4028234663852886e38_f32) && !SN_IS_CONSTANT(3.5e38_f32) && !SN_IS_CONSTANT(1e39_f32));
static_assert(SN_IS_CONSTANT(1.7976931348623157e308_f64));

constexpr auto lit_bits {std::array<std::uint64_t, 6> {
    std::bit_cast<std::uint32_t>(static_cast<float>(1.5_f32)), std::bit_cast<std::uint32_t>(static_cast<float>(1e-50_f32)),
    std::bit_cast<std::uint32_t>(static_cast<float>(3.4028234663852886e38_f32)), std::bit_cast<std::uint32_t>(static_cast<float>(0.1_f32)),
    std::bit_cast<std::uint64_t>(static_cast<double>(0.1_f64)), std::bit_cast<std::uint64_t>(static_cast<double>(1e-320_f64))}};

// ---- numeric_limits: every function is constant ----
template <typename T>
constexpr auto limits_ok() -> bool
{
    using L = std::numeric_limits<T>;
    constexpr auto a {L::min()};
    constexpr auto b {L::max()};
    constexpr auto c {L::lowest()};
    constexpr auto d {L::epsilon()};
    constexpr auto e {L::round_error()};
    constexpr auto f {L::denorm_min()};
    static_cast<void>(a); static_cast<void>(b); static_cast<void>(c); static_cast<void>(d); static_cast<void>(e); static_cast<void>(f);
    return L::is_specialized;
}

template <typename T>
constexpr auto float_limits_ok() -> bool
{
    using L = std::numeric_limits<T>;
    constexpr auto g {L::infinity()};
    constexpr auto h {L::quiet_NaN()};
    constexpr auto i {L::signaling_NaN()};
    static_cast<void>(g); static_cast<void>(h); static_cast<void>(i);
    return limits_ok<T>();
}

static_assert(limits_ok<u8>() && limits_ok<u16>() && limits_ok<u32>() && limits_ok<u64>() && limits_ok<u128>());
static_assert(limits_ok<i8>() && limits_ok<i16>() && limits_ok<i32>() && limits_ok<i64>() && limits_ok<i128>());
static_assert(limits_ok<sat_u8>() && limits_ok<strict_i64>() && limits_ok<sat_u128>() && limits_ok<sat_i128>());
static_assert(float_limits_ok<f32>() && float_limits_ok<f64>() && float_limits_ok<sat_f32>() && float_limits_ok<sat_f64>());
static_assert(limits_ok<bounded_uint<10U, 200U>>() && limits_ok<bounded_uint<1ULL, UINT64_MAX>>() && limits_ok<bounded_int<-5, 5>>() && limits_ok<bounded_int<INT64_MIN, -1LL>>());
#ifndef SN_NO_BF_LIMITS
static_assert(limits_ok<bounded_float<-1.0, 1.0>>() && limits_ok<bounded_float<1.0f, 2.0f>>());
#endif

// ---- bounded charconv ----
struct cc_t
{
    std::array<char, 80> text {};
    int len {};
    int to_ec {};
    int from_ec {};
    bool round {};
    constexpr bool operator==(const cc_t&) const = default;
};

template <typename BT>
constexpr auto cc(const BT x, const int base) -> cc_t
{
    cc_t r {};
    const auto t {boost::charconv::to_chars(r.text.data(), r.text.data() + r.text.size(), x, base)};
    r.to_ec = static_cast<int>(t.ec);
    r.len = static_cast<int>(t.ptr - r.text.data());
    BT back {x};
    const auto f {boost::charconv::from_chars(r.text.data(), t.ptr, back, base)};
    r.from_ec = static_cast<int>(f.ec);
    r.round = back == x;
    return r;
}

template <typename BT, typename U, std::size_t NVAL>
int run_cc(const char* name, const std::array<U, NVAL>& vals)
{
    int bad {};
    constexpr std::array<int, 5> bases {3, 8, 10, 16, 36};
    static constexpr auto tab {[]
    {
        std::array<cc_t, 5 * NVAL> t {};
        constexpr std::array<int, 5> bs {3, 8, 10, 16, 36};
        const auto vs {BT::template_values()};
        for (std::size_t b {}; b < 5; ++b)
        {
            for (std::size_t i {}; i < NVAL; ++i)
            {
                t[b * NVAL + i] = cc(typename BT::type {vs[i]}, bs[b]);
            }
        }
        return t;
    }()};
    for (std::size_t b {}; b < 5; ++b)
    {
        for (std::size_t i {}; i < NVAL; ++i)
        {
            const auto rt {cc(typename BT::type {sn::opaque(vals[i])}, bases[b])};
            if (!(rt == tab[b * NVAL + i]) || !rt.round || rt.to_ec != 0 || rt.from_ec != 0)
            {
                ++bad;
                std::printf("MISMATCH %s base %d value index %zu: runtime \"%.*s\" round %d\n", name, bases[b], i, rt.len, rt.text.data(), rt.round ? 1 : 0);
            }
        }
    }
    std::printf("%s: %zu cases, %d mismatches\n", name, 5 * NVAL, bad);
    return bad;
}

struct bu_case
{
    using type = bounded_uint<10U, 60000U>;
    static constexpr auto template_values() { return std::array<std::uint16_t, 5> {10, 11, 255, 256, 60000}; }
};
struct bi_case
{
    using type = bounded_int<-100000, 100000>;
    static constexpr auto template_values() { return std::array<std::int32_t, 6> {-100000, -1, 0, 1, 99999, 100000}; }
};
struct bu64_case
{
    using type = bounded_uint<1ULL, UINT64_MAX - 1ULL>;
    static constexpr auto template_values() { return std::array<std::uint64_t, 4> {1, 2, UINT64_MAX / 2, UINT64_MAX - 1}; }
};

int main()
{
    int bad {};
    const std::array<std::uint64_t, 6> rt_bits {
        std::bit_cast<std::uint32_t>(static_cast<float>(sn::opaque(1.5_f32))), std::bit_cast<std::uint32_t>(static_cast<float>(sn::opaque(1e-50_f32))),
        std::bit_cast<std::uint32_t>(static_cast<float>(sn::opaque(3.4028234663852886e38_f32))), std::bit_cast<std::uint32_t>(static_cast<float>(sn::opaque(0.1_f32))),
        std::bit_cast<std::uint64_t>(static_cast<double>(sn::opaque(0.1_f64))), std::bit_cast<std::uint64_t>(static_cast<double>(sn::opaque(1e-320_f64)))};
    if (rt_bits != lit_bits)
    {
        ++bad;
        std::printf("MISMATCH float literal bits\n");
    }
    bad += run_cc<bu_case, std::uint16_t, 5>("bounded_uint<10,60000>", bu_case::template_values());
    bad += run_cc<bi_case, std::int32_t, 6>("bounded_int<-1e5,1e5>", bi_case::template_values());
    bad += run_cc<bu64_case, std::uint64_t, 4>("bounded_uint<1,2^64-2>", bu64_case::template_values());
    std::printf("mismatches %d\n", bad);
    return bad != 0 ? 1 : 0;
}
