// L08-F1: compile-only. Lane i of a vector expression in constant evaluation must equal the scalar
// expression in constant evaluation. Usable with instruction sets the test machine cannot run
// (the checks are static_asserts). Build with any backend; -DNLANES=<N> picks the lane count.

#include <boost/safe_numbers/simd.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace bsn = boost::safe_numbers;
namespace simd = boost::safe_numbers::simd;
using namespace boost::safe_numbers;

#ifndef NLANES
#  define NLANES 3
#endif

constexpr int N {NLANES};
constexpr auto n {static_cast<std::size_t>(N)};

struct mark_h
{
    template <class X>
    constexpr auto on_error(const bsn::error_kind k, const X value, const char*) const noexcept -> X
    {
        if constexpr (std::is_integral_v<X>)
        {
            return static_cast<X>(value ^ static_cast<X>(static_cast<int>(k) + 1));
        }
        else
        {
            return value;
        }
    }
};

template <class B>
constexpr auto edge_lanes(const std::size_t shift) -> std::array<B, n>
{
    using lim = std::numeric_limits<B>;
    const B e[] {B{0}, B{1}, B{2}, lim::max(), static_cast<B>(lim::max() - 1), lim::min(), static_cast<B>(lim::min() + 1),
                 static_cast<B>(lim::max() / 2), static_cast<B>(lim::max() / 2 + 1), B{7}, B{100},
                 static_cast<B>(lim::digits), static_cast<B>(lim::digits - 1),
                 static_cast<B>(std::is_signed_v<B> ? -1 : 3), static_cast<B>(std::is_signed_v<B> ? -2 : 5)};
    std::array<B, n> res {};
    for (std::size_t i {}; i < n; ++i)
    {
        res[i] = e[(i * 7U + shift) % std::size(e)];
    }
    return res;
}

// Nonzero small lanes; signed ones include -1
template <class B>
constexpr auto small_lanes(const std::size_t shift) -> std::array<B, n>
{
    const B e[] {B{1}, B{3}, static_cast<B>(std::is_signed_v<B> ? -1 : 2), B{5}, B{2}, static_cast<B>(std::is_signed_v<B> ? -3 : 7), B{11}};
    std::array<B, n> res {};
    for (std::size_t i {}; i < n; ++i)
    {
        res[i] = e[(i * 3U + shift) % std::size(e)];
    }
    return res;
}

// Positive small lanes
template <class B>
constexpr auto positive_lanes(const std::size_t shift) -> std::array<B, n>
{
    const B e[] {B{1}, B{3}, B{2}, B{5}, B{4}, B{7}, B{6}};
    std::array<B, n> res {};
    for (std::size_t i {}; i < n; ++i)
    {
        res[i] = e[(i * 3U + shift) % std::size(e)];
    }
    return res;
}

template <class X>
constexpr auto bits(const X x)
{
    if constexpr (sizeof(X) == 4 && std::is_floating_point_v<X>)
    {
        return std::bit_cast<std::uint32_t>(x);
    }
    else if constexpr (std::is_floating_point_v<X>)
    {
        return std::bit_cast<std::uint64_t>(x);
    }
    else
    {
        return x;
    }
}

template <class T, class FV, class FS>
constexpr auto agree(const std::array<typename T::basis_type, n>& a, const std::array<typename T::basis_type, n>& b, FV fv, FS fs) -> bool
{
    const simd::vec<T, N> va {a};
    const simd::vec<T, N> vb {b};
    const auto r {fv(va, vb)};
    for (int i {}; i < N; ++i)
    {
        const auto idx {static_cast<std::size_t>(i)};
        const auto want {fs(T{a[idx]}, T{b[idx]})};
        using RB = typename decltype(want)::basis_type;
        if (bits(static_cast<RB>(r[i])) != bits(static_cast<RB>(want)))
        {
            return false;
        }
    }
    return true;
}

#define L(expr) [](const auto& x, const auto& y) { static_cast<void>(y); return expr; }
#define SAME(T, A, B, expr) static_assert(agree<T>(A, B, L(expr), L(expr)), #T ": " #expr)
#define DIFF(T, A, B, vexpr, sexpr) static_assert(agree<T>(A, B, L(vexpr), L(sexpr)), #T ": " #vexpr)

#define COMMON_INT(T, ST, HT, B) \
    SAME(ST, edge_lanes<B>(0), edge_lanes<B>(3), x + y); \
    SAME(ST, edge_lanes<B>(1), edge_lanes<B>(5), x - y); \
    SAME(ST, edge_lanes<B>(2), edge_lanes<B>(4), x * y); \
    SAME(ST, edge_lanes<B>(0), small_lanes<B>(0), x / y); \
    SAME(ST, edge_lanes<B>(5), small_lanes<B>(1), x / y); \
    SAME(ST, edge_lanes<B>(0), small_lanes<B>(2), x % y); \
    SAME(ST, edge_lanes<B>(5), small_lanes<B>(0), x % y); \
    SAME(HT, edge_lanes<B>(0), edge_lanes<B>(3), x + y); \
    SAME(HT, edge_lanes<B>(1), edge_lanes<B>(5), x - y); \
    SAME(HT, edge_lanes<B>(2), edge_lanes<B>(4), x * y); \
    SAME(HT, edge_lanes<B>(5), small_lanes<B>(0), x / y); \
    SAME(HT, edge_lanes<B>(5), small_lanes<B>(0), x % y); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(3), saturating_add(x, y)); \
    SAME(T, edge_lanes<B>(1), edge_lanes<B>(5), saturating_sub(x, y)); \
    SAME(T, edge_lanes<B>(2), edge_lanes<B>(4), saturating_mul(x, y)); \
    SAME(T, edge_lanes<B>(5), small_lanes<B>(0), saturating_div(x, y)); \
    SAME(T, edge_lanes<B>(5), small_lanes<B>(0), saturating_mod(x, y)); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(3), overflowing_add(x, y).first); \
    SAME(T, edge_lanes<B>(1), edge_lanes<B>(5), overflowing_sub(x, y).first); \
    SAME(T, edge_lanes<B>(2), edge_lanes<B>(4), overflowing_mul(x, y).first); \
    SAME(T, edge_lanes<B>(5), small_lanes<B>(0), overflowing_div(x, y).first); \
    SAME(T, edge_lanes<B>(5), small_lanes<B>(0), overflowing_mod(x, y).first); \
    SAME(T, positive_lanes<B>(0), positive_lanes<B>(1), x + y); \
    SAME(T, positive_lanes<B>(2), positive_lanes<B>(1), x * y); \
    SAME(T, positive_lanes<B>(2), positive_lanes<B>(1), x / y); \
    SAME(T, positive_lanes<B>(2), positive_lanes<B>(1), x % y); \
    SAME(T, edge_lanes<B>(6), positive_lanes<B>(1), x / y); \
    SAME(T, edge_lanes<B>(6), positive_lanes<B>(1), x % y); \
    DIFF(T, edge_lanes<B>(0), edge_lanes<B>(3), simd::min(x, y), std::min(x, y)); \
    DIFF(T, edge_lanes<B>(0), edge_lanes<B>(3), simd::max(x, y), std::max(x, y)); \
    DIFF(T, edge_lanes<B>(0), edge_lanes<B>(3), simd::select(x < y, x, y), (x < y ? x : y)); \
    DIFF(T, edge_lanes<B>(0), edge_lanes<B>(3), simd::select(x == y, y, x), (x == y ? y : x))

#define UNSIGNED_ONLY(T, ST, HT, B) \
    SAME(ST, edge_lanes<B>(0), edge_lanes<B>(4), x << y); \
    SAME(ST, edge_lanes<B>(0), edge_lanes<B>(4), x >> y); \
    SAME(HT, edge_lanes<B>(0), edge_lanes<B>(4), x << y); \
    SAME(HT, edge_lanes<B>(0), edge_lanes<B>(4), x >> y); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(4), saturating_shl(x, y)); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(4), overflowing_shl(x, y).first); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(4), overflowing_shr(x, y).first); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(4), x & y); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(4), x ^ y); \
    SAME(T, edge_lanes<B>(0), edge_lanes<B>(4), ~x)

#define SIGNED_ONLY(T, ST, HT, B) \
    SAME(ST, edge_lanes<B>(0), edge_lanes<B>(4), -x); \
    SAME(HT, edge_lanes<B>(0), edge_lanes<B>(4), -x); \
    SAME(T, positive_lanes<B>(0), edge_lanes<B>(4), -x)

COMMON_INT(u8, sat_u8, basic_u8<mark_h>, std::uint8_t);
COMMON_INT(u16, sat_u16, basic_u16<mark_h>, std::uint16_t);
COMMON_INT(u32, sat_u32, basic_u32<mark_h>, std::uint32_t);
COMMON_INT(u64, sat_u64, basic_u64<mark_h>, std::uint64_t);
COMMON_INT(i8, sat_i8, basic_i8<mark_h>, std::int8_t);
COMMON_INT(i16, sat_i16, basic_i16<mark_h>, std::int16_t);
COMMON_INT(i32, sat_i32, basic_i32<mark_h>, std::int32_t);
COMMON_INT(i64, sat_i64, basic_i64<mark_h>, std::int64_t);
UNSIGNED_ONLY(u8, sat_u8, basic_u8<mark_h>, std::uint8_t);
UNSIGNED_ONLY(u16, sat_u16, basic_u16<mark_h>, std::uint16_t);
UNSIGNED_ONLY(u32, sat_u32, basic_u32<mark_h>, std::uint32_t);
UNSIGNED_ONLY(u64, sat_u64, basic_u64<mark_h>, std::uint64_t);
SIGNED_ONLY(i8, sat_i8, basic_i8<mark_h>, std::int8_t);
SIGNED_ONLY(i16, sat_i16, basic_i16<mark_h>, std::int16_t);
SIGNED_ONLY(i32, sat_i32, basic_i32<mark_h>, std::int32_t);
SIGNED_ONLY(i64, sat_i64, basic_i64<mark_h>, std::int64_t);

template <class B>
constexpr auto float_lanes_a(const std::size_t shift) -> std::array<B, n>
{
    const B e[] {B{1.5}, B{-0.0}, B{0.0}, B{-2.25}, B{1e10}, B{0.1}, std::numeric_limits<B>::denorm_min(), B{-7}, std::numeric_limits<B>::max(),
                 std::numeric_limits<B>::quiet_NaN(), std::numeric_limits<B>::infinity(), -std::numeric_limits<B>::infinity()};
    std::array<B, n> res {};
    for (std::size_t i {}; i < n; ++i)
    {
        res[i] = e[(i * 5U + shift) % std::size(e)];
    }
    return res;
}

// Finite, nonzero, moderate lanes: every + - * / of two of them is finite
template <class B>
constexpr auto float_lanes_ok(const std::size_t shift) -> std::array<B, n>
{
    const B e[] {B{1.5}, B{-2.25}, B{1e10}, B{0.1}, B{-7}, B{3}, B{-0.3}};
    std::array<B, n> res {};
    for (std::size_t i {}; i < n; ++i)
    {
        res[i] = e[(i * 3U + shift) % std::size(e)];
    }
    return res;
}

#define FLOATS(T, ST, HT, B) \
    SAME(T, float_lanes_ok<B>(0), float_lanes_ok<B>(1), x + y); \
    SAME(T, float_lanes_ok<B>(0), float_lanes_ok<B>(2), x - y); \
    SAME(T, float_lanes_ok<B>(3), float_lanes_ok<B>(1), x * y); \
    SAME(T, float_lanes_ok<B>(0), float_lanes_ok<B>(4), x / y); \
    SAME(ST, float_lanes_ok<B>(0), float_lanes_ok<B>(4), x / y); \
    SAME(HT, float_lanes_ok<B>(0), float_lanes_ok<B>(4), x * y); \
    SAME(T, float_lanes_ok<B>(0), float_lanes_ok<B>(4), overflowing_div(x, y).first); \
    DIFF(T, float_lanes_a<B>(0), float_lanes_a<B>(1), simd::min(x, y), std::min(x, y)); \
    DIFF(T, float_lanes_a<B>(0), float_lanes_a<B>(1), simd::max(x, y), std::max(x, y)); \
    DIFF(T, float_lanes_a<B>(1), float_lanes_a<B>(0), simd::min(x, y), std::min(x, y)); \
    DIFF(T, float_lanes_a<B>(1), float_lanes_a<B>(0), simd::max(x, y), std::max(x, y)); \
    DIFF(T, float_lanes_a<B>(2), float_lanes_a<B>(1), simd::min(x, y), std::min(x, y)); \
    DIFF(T, float_lanes_a<B>(2), float_lanes_a<B>(1), simd::max(x, y), std::max(x, y)); \
    DIFF(T, float_lanes_a<B>(0), float_lanes_a<B>(1), simd::select(x < y, x, y), (x < y ? x : y)); \
    DIFF(T, float_lanes_a<B>(0), float_lanes_a<B>(1), simd::select(x == y, y, x), (x == y ? y : x)); \
    DIFF(T, float_lanes_a<B>(2), float_lanes_a<B>(1), simd::select(x == y, y, x), (x == y ? y : x)); \
    DIFF(T, float_lanes_a<B>(0), float_lanes_a<B>(1), simd::clamp(x, y, y), std::clamp(x, y, y)); \
    DIFF(ST, float_lanes_a<B>(2), float_lanes_a<B>(1), simd::clamp(x, y, y), std::clamp(x, y, y)); \
    DIFF(HT, float_lanes_a<B>(1), float_lanes_a<B>(2), simd::min(x, y), std::min(x, y))

FLOATS(f32, sat_f32, basic_f32<mark_h>, float);
FLOATS(f64, sat_f64, basic_f64<mark_h>, double);

int main()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("ce_static N=%d backend: std::simd: all static_asserts hold\n", N);
#else
    std::printf("ce_static N=%d backend: array: all static_asserts hold\n", N);
#endif
    return 0;
}
