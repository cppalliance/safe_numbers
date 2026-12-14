// L08-F1: constant evaluation against runtime for simd::vec (values only).
// Every expression below must be a constant expression; the runtime side uses opaque operands.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"

#include <array>
#include <concepts>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <optional>
#include <utility>

namespace bsn = boost::safe_numbers;
namespace simd = boost::safe_numbers::simd;
using namespace boost::safe_numbers;

// constexpr handler: returns the fallback plus a mark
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
            return value + static_cast<X>(static_cast<int>(k) + 1);
        }
    }
};

static long g_fail {};
static long g_cases {};

template <class X, std::size_t N>
void same(const char* what, const std::array<X, N>& ce, const std::array<X, N>& rt)
{
    ++g_cases;
    if (std::memcmp(ce.data(), rt.data(), sizeof(X) * N) != 0)
    {
        ++g_fail;
        std::printf("MISMATCH constexpr vs runtime: %s\n", what);
        for (std::size_t i {}; i < N; ++i)
        {
            std::uint64_t c {};
            std::uint64_t r {};
            std::memcpy(&c, &ce[i], sizeof(X));
            std::memcpy(&r, &rt[i], sizeof(X));
            std::printf("    lane %zu: constexpr=%llx runtime=%llx\n", i, static_cast<unsigned long long>(c), static_cast<unsigned long long>(r));
        }
    }
}

template <class V>
    requires requires { typename V::mask_type; }
constexpr auto lanes_of(const V& v)
{
    return static_cast<std::array<typename V::basis_type, static_cast<std::size_t>(V::size())>>(v);
}

template <class V, class M>
constexpr auto lanes_of(const std::pair<V, M>& p)
{
    // Lanes then mask lanes, as a pair of arrays folded into one of twice the size
    using basis = typename V::basis_type;
    constexpr auto n {static_cast<std::size_t>(V::size())};
    const auto lanes {static_cast<std::array<basis, n>>(p.first)};
    std::array<basis, 2U * n> res {};
    for (std::size_t i {}; i < n; ++i)
    {
        res[i] = lanes[i];
        res[n + i] = p.second[static_cast<int>(i)] ? basis{1} : basis{0};
    }
    return res;
}

template <class V>
constexpr auto lanes_of(const std::optional<V>& o)
{
    return o ? lanes_of(*o) : std::array<typename V::basis_type, static_cast<std::size_t>(V::size())>{};
}

template <class M>
    requires (!requires { typename M::mask_type; }) && (!requires { typename M::basis_type; }) &&
             requires (const M& m) { { m[0] } -> std::same_as<bool>; M::size(); }
constexpr auto lanes_of(const M& m)
{
    std::array<int, static_cast<std::size_t>(M::size())> res {};
    for (int i {}; i < M::size(); ++i)
    {
        res[static_cast<std::size_t>(i)] = m[i] ? 1 : 0;
    }
    return res;
}

template <class S>
    requires requires { typename S::basis_type; } && (!requires { typename S::mask_type; })
constexpr auto lanes_of(const S s)
{
    return std::array<typename S::basis_type, 1U>{static_cast<typename S::basis_type>(s)};
}

// A and B are the two operand arrays of the vector type V; EXPR uses a and b
#define CE(V, A, B, ...) \
    do { \
        using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; \
        constexpr auto ce {[]() constexpr { const V a {A}; const V b {B}; return lanes_of(__VA_ARGS__); }()}; \
        const auto rt {[]() { const V a {sn::opaque(A)}; const V b {sn::opaque(B)}; return lanes_of(__VA_ARGS__); }()}; \
        same(#V ": " #__VA_ARGS__, ce, rt); \
    } while (false)

template <class T, class B>
struct ops
{
    using lim = std::numeric_limits<B>;
};

#define UNSIGNED_BLOCK(T, B, N) \
    do { \
        using V = simd::vec<T, N>; \
        using VS = simd::vec<sat_##T, N>; \
        using VH = simd::vec<basic_##T<mark_h>, N>; \
        static constexpr std::array<B, N> ok_a {static_cast<B>(10), static_cast<B>(20), static_cast<B>(50)}; \
        static constexpr std::array<B, N> ok_b {static_cast<B>(1), static_cast<B>(2), static_cast<B>(1)}; \
        static constexpr std::array<B, N> big_a {std::numeric_limits<B>::max(), static_cast<B>(3), static_cast<B>(std::numeric_limits<B>::max() / 2U + 1U)}; \
        static constexpr std::array<B, N> big_b {static_cast<B>(2), std::numeric_limits<B>::max(), static_cast<B>(std::numeric_limits<B>::digits)}; \
        CE(V, ok_a, ok_b, a + b); CE(V, ok_a, ok_b, a - b); CE(V, ok_a, ok_b, a * b); CE(V, ok_a, ok_b, a / b); CE(V, ok_a, ok_b, a % b); \
        CE(V, ok_a, ok_b, a << b); CE(V, ok_a, ok_b, a >> b); CE(V, big_a, big_b, a & b); CE(V, big_a, big_b, a | b); CE(V, big_a, big_b, a ^ b); CE(V, big_a, big_b, ~a); \
        CE(V, big_a, big_b, saturating_add(a, b)); CE(V, big_a, big_b, saturating_sub(b, a)); CE(V, big_a, big_b, saturating_mul(a, b)); \
        CE(V, big_a, big_b, saturating_shl(a, b)); CE(V, big_a, big_b, saturating_shr(a, b)); CE(V, big_a, big_b, saturating_div(a, b)); \
        CE(V, big_a, big_b, overflowing_add(a, b)); CE(V, big_a, big_b, overflowing_sub(b, a)); CE(V, big_a, big_b, overflowing_sub(a, b)); CE(V, big_a, big_b, overflowing_mul(a, b)); \
        CE(V, big_a, big_b, overflowing_shl(a, b)); CE(V, big_a, big_b, overflowing_shr(a, b)); CE(V, big_a, big_b, overflowing_div(a, b)); CE(V, big_a, big_b, overflowing_mod(a, b)); \
        CE(V, big_a, big_b, checked_add(a, b)); CE(V, ok_a, ok_b, checked_add(a, b)); CE(V, big_a, big_b, checked_mul(a, b)); CE(V, ok_a, ok_b, checked_shl(a, b)); CE(V, big_a, big_b, checked_div(a, b)); \
        CE(V, big_a, big_b, a < b); CE(V, big_a, big_b, a == a); CE(V, big_a, big_b, simd::min(a, b)); CE(V, big_a, big_b, simd::max(a, b)); \
        CE(V, big_a, big_b, simd::select(a < b, a, b)); CE(V, big_a, ok_b, simd::clamp(a, b, b + b)); \
        CE(V, ok_a, ok_b, simd::reduce(a)); CE(V, big_a, big_b, simd::reduce_min(a)); CE(V, big_a, big_b, simd::reduce_max(a)); \
        CE(V, big_a, big_b, simd::reduce(a, [](const T x, const T y) { return saturating_add(x, y); })); \
        CE(VS, big_a, big_b, a + b); CE(VS, big_a, big_b, b - a); CE(VS, big_a, big_b, a * b); CE(VS, big_a, big_b, a << b); CE(VS, big_a, big_b, a >> b); CE(VS, big_a, big_b, a / b); \
        CE(VS, big_a, big_b, simd::reduce(a)); CE(VS, big_a, big_b, [](auto x) { ++x; return x; }(a)); CE(VS, ok_b, big_a, [](auto x) { --x; --x; --x; return x; }(a)); \
        CE(VH, big_a, big_b, a + b); CE(VH, big_a, big_b, b - a); CE(VH, big_a, big_b, a * b); CE(VH, big_a, big_b, a << b); CE(VH, big_a, big_b, a >> b); \
        CE(VH, big_a, big_b, [](auto x) { ++x; return x; }(a)); CE(VH, ok_b, big_a, [](auto x) { --x; --x; --x; return x; }(a)); CE(VH, big_a, big_b, simd::reduce(a)); \
        CE(V, ok_a, ok_b, [](auto x, const auto& y) { x += y; x *= y; x -= y; x /= y; x <<= y; x >>= y; return x; }(a, b)); \
    } while (false)

#define SIGNED_BLOCK(T, B, N) \
    do { \
        using V = simd::vec<T, N>; \
        using VS = simd::vec<sat_##T, N>; \
        using VH = simd::vec<basic_##T<mark_h>, N>; \
        static constexpr std::array<B, N> ok_a {static_cast<B>(10), static_cast<B>(-20), static_cast<B>(100)}; \
        static constexpr std::array<B, N> ok_b {static_cast<B>(1), static_cast<B>(2), static_cast<B>(-1)}; \
        static constexpr std::array<B, N> big_a {std::numeric_limits<B>::max(), std::numeric_limits<B>::min(), std::numeric_limits<B>::min()}; \
        static constexpr std::array<B, N> big_b {static_cast<B>(2), static_cast<B>(-1), static_cast<B>(3)}; \
        CE(V, ok_a, ok_b, a + b); CE(V, ok_a, ok_b, a - b); CE(V, ok_a, ok_b, a * b); CE(V, ok_a, ok_b, a / b); CE(V, ok_a, ok_b, a % b); CE(V, ok_a, ok_b, -a); \
        CE(V, big_a, big_b, saturating_add(a, b)); CE(V, big_a, big_b, saturating_add(a, a)); CE(V, big_a, big_b, saturating_sub(b, a)); CE(V, big_a, big_b, saturating_sub(a, b)); CE(V, big_a, big_b, saturating_mul(a, b)); \
        CE(V, big_a, big_b, saturating_div(a, b)); CE(V, big_a, big_b, saturating_mod(a, b)); \
        CE(V, big_a, big_b, overflowing_add(a, b)); CE(V, big_a, big_b, overflowing_add(a, a)); CE(V, big_a, big_b, overflowing_sub(b, a)); CE(V, big_a, big_b, overflowing_mul(a, b)); CE(V, big_a, big_b, overflowing_mul(a, a)); \
        CE(V, big_a, big_b, overflowing_div(a, b)); CE(V, big_a, big_b, overflowing_mod(a, b)); \
        CE(V, big_a, big_b, checked_add(a, b)); CE(V, ok_a, ok_b, checked_add(a, b)); CE(V, big_a, big_b, checked_mul(a, b)); CE(V, big_a, big_b, checked_div(a, b)); CE(V, ok_a, ok_b, checked_div(a, b)); \
        CE(V, big_a, big_b, a < b); CE(V, big_a, big_b, simd::min(a, b)); CE(V, big_a, big_b, simd::max(a, b)); CE(V, big_a, big_b, simd::select(a < b, a, b)); \
        CE(V, ok_a, ok_b, simd::reduce(a)); CE(V, big_a, big_b, simd::reduce_min(a)); CE(V, big_a, big_b, simd::reduce_max(a)); \
        CE(VS, big_a, big_b, a + b); CE(VS, big_a, big_b, a + a); CE(VS, big_a, big_b, b - a); CE(VS, big_a, big_b, a - b); CE(VS, big_a, big_b, a * b); CE(VS, big_a, big_b, a * a); \
        CE(VS, big_a, big_b, a / b); CE(VS, big_a, big_b, a % b); CE(VS, big_a, big_b, -a); CE(VS, big_a, big_b, simd::reduce(a)); \
        CE(VS, big_a, big_b, [](auto x) { ++x; return x; }(a)); CE(VS, big_a, big_b, [](auto x) { --x; return x; }(a)); \
        CE(VH, big_a, big_b, a + b); CE(VH, big_a, big_b, a + a); CE(VH, big_a, big_b, b - a); CE(VH, big_a, big_b, a * b); CE(VH, big_a, big_b, a * a); \
        CE(VH, big_a, big_b, a / b); CE(VH, big_a, big_b, a % b); CE(VH, big_a, big_b, -a); CE(VH, big_a, big_b, simd::reduce(a)); \
        CE(VH, big_a, big_b, [](auto x) { ++x; return x; }(a)); CE(VH, big_a, big_b, [](auto x) { --x; return x; }(a)); \
        CE(V, ok_a, ok_b, [](auto x, const auto& y) { x += y; x *= y; x -= y; x /= y; x %= y; return x; }(a, b)); \
    } while (false)

#define FLOAT_BLOCK(T, B, N) \
    do { \
        using V = simd::vec<T, N>; \
        using VS = simd::vec<sat_##T, N>; \
        using VH = simd::vec<basic_##T<mark_h>, N>; \
        static constexpr std::array<B, N> fa {static_cast<B>(1.5), static_cast<B>(-0.0), std::numeric_limits<B>::max()}; \
        static constexpr std::array<B, N> fb {static_cast<B>(0.1), static_cast<B>(0.0), static_cast<B>(3)}; \
        static constexpr std::array<B, N> fn {std::numeric_limits<B>::quiet_NaN(), static_cast<B>(0.0), static_cast<B>(-1)}; \
        static constexpr std::array<B, N> fz {static_cast<B>(2), static_cast<B>(-0.0), -std::numeric_limits<B>::infinity()}; \
        static constexpr std::array<B, N> fd {static_cast<B>(3), static_cast<B>(1), static_cast<B>(-2)}; \
        static constexpr std::array<B, N> fe {static_cast<B>(0.5), static_cast<B>(-1), static_cast<B>(0.25)}; \
        CE(V, fa, fb, a + b); CE(V, fa, fb, a - b); CE(V, fa, fd, a / b); CE(V, fa, fe, a * b); CE(V, fb, fd, a / b); \
        CE(V, fa, fb, overflowing_add(a, b)); CE(V, fa, fd, overflowing_div(a, b)); CE(V, fa, fe, overflowing_mul(a, b)); CE(V, fa, fb, overflowing_sub(a, b)); \
        CE(V, fa, fb, a < b); CE(V, fa, fb, a == b); CE(V, fn, fz, a == a); CE(V, fn, fz, a != b); CE(V, fn, fz, a <= b); \
        CE(V, fa, fb, simd::min(a, b)); CE(V, fa, fb, simd::max(a, b)); CE(V, fb, fa, simd::min(a, b)); CE(V, fb, fa, simd::max(a, b)); \
        CE(V, fn, fz, simd::min(a, b)); CE(V, fn, fz, simd::max(a, b)); CE(V, fz, fn, simd::min(a, b)); CE(V, fz, fn, simd::max(a, b)); \
        CE(V, fn, fz, simd::select(a < b, a, b)); CE(V, fn, fz, simd::select(a == b, a, b)); CE(V, fn, fz, simd::select(a == b, b, a)); \
        CE(V, fn, fz, simd::clamp(a, b, b)); CE(V, fz, fn, simd::clamp(b, a, a)); CE(V, fa, fb, simd::clamp(b, b, a)); \
        CE(V, fa, fb, simd::reduce_min(a)); CE(V, fa, fb, simd::reduce_max(a)); CE(V, fb, fa, simd::reduce(a)); \
        CE(VS, fa, fb, a + b); CE(VS, fa, fe, a * b); CE(VS, fn, fz, simd::select(a == b, b, a)); CE(VS, fa, fb, simd::vec<T, N>{a}); \
        CE(VH, fa, fb, a + b); CE(VH, fa, fe, a * b); CE(VH, fn, fz, simd::min(a, b)); CE(VH, fn, fz, simd::vec<sat_##T, N>{a}); \
    } while (false)

int main()
{
    UNSIGNED_BLOCK(u8, std::uint8_t, 3);
    UNSIGNED_BLOCK(u16, std::uint16_t, 3);
    UNSIGNED_BLOCK(u32, std::uint32_t, 3);
    UNSIGNED_BLOCK(u64, std::uint64_t, 3);
    SIGNED_BLOCK(i8, std::int8_t, 3);
    SIGNED_BLOCK(i16, std::int16_t, 3);
    SIGNED_BLOCK(i32, std::int32_t, 3);
    SIGNED_BLOCK(i64, std::int64_t, 3);
    FLOAT_BLOCK(f32, float, 3);
    FLOAT_BLOCK(f64, double, 3);

    std::printf("TOTAL cases=%ld mismatches=%ld\n", g_cases, g_fail);
    return g_fail == 0 ? 0 : 1;
}
