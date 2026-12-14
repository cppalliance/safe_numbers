// L08-F1 differential driver: simd::vec lane i against the scalar loop on the same element type.
// Scratch code for the hunt, not an oracle header.

#ifndef L08_F1_DRV_HPP
#define L08_F1_DRV_HPP

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/edge_values.hpp"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

namespace bsn = boost::safe_numbers;
namespace simd = boost::safe_numbers::simd;

namespace drv {

struct hcall
{
    int kind {};
    std::uint64_t fallback {};
    std::string msg {};

    auto operator==(const hcall&) const -> bool = default;
};

inline std::vector<hcall> g_log {};
inline unsigned g_calls {};

template <class B>
auto bits_of(const B v) -> std::uint64_t
{
    std::uint64_t r {};
    std::memcpy(&r, &v, sizeof(B));
    return r;
}

// When set, every NaN is recorded as one pattern (payloads of computed NaNs are not compared)
inline bool g_canon_nan {false};

template <class B>
auto lane_bits(const B v) -> std::uint64_t
{
    if constexpr (std::is_floating_point_v<B>)
    {
        if (g_canon_nan && v != v)
        {
            return 0x7FF8DEADULL;
        }
    }
    return bits_of(v);
}

// Returns a distinct sentinel per call, so a misplaced lane or a reordered call shows
struct sent_h
{
    template <class B>
    auto on_error(const bsn::error_kind k, const B value, const char* msg) const -> B
    {
        g_log.push_back(hcall{static_cast<int>(k), lane_bits(value), msg});
        ++g_calls;
        return static_cast<B>(g_calls * 37U + 5U);
    }
};

struct outcome
{
    int kind {0}; // 0 value, 1 nullopt, 2 thrown
    std::string exc {};
    std::string msg {};
    std::string elem {};
    std::vector<std::uint64_t> lanes {};
    std::vector<int> mask {};
    std::vector<hcall> log {};

    auto operator==(const outcome&) const -> bool = default;
};

template <class X>
struct is_optional : std::false_type {};
template <class X>
struct is_optional<std::optional<X>> : std::true_type {};

template <class X>
struct is_pair : std::false_type {};
template <class X, class Y>
struct is_pair<std::pair<X, Y>> : std::true_type {};

template <class X>
struct is_vec : std::false_type {};
template <class T, int N>
struct is_vec<simd::vec<T, N>> : std::true_type {};

// A mask of either backend: indexable to bool, sized, and not a safe scalar or a vec
template <class X>
concept mask_like = !is_vec<X>::value && !is_pair<X>::value && !is_optional<X>::value && !std::is_same_v<X, bool> &&
                    !requires { typename X::basis_type; } &&
                    requires (const X& m) { { m[0] } -> std::convertible_to<bool>; X::size(); };

template <class X>
void absorb(outcome& o, const X& r)
{
    if constexpr (is_optional<X>::value)
    {
        if (!r)
        {
            o.kind = 1;
        }
        else
        {
            absorb(o, *r);
        }
    }
    else if constexpr (is_pair<X>::value)
    {
        absorb(o, r.first);
        absorb(o, r.second);
    }
    else if constexpr (std::is_same_v<X, bool>)
    {
        o.mask.push_back(r ? 1 : 0);
    }
    else if constexpr (is_vec<X>::value)
    {
        using basis = typename X::basis_type;
        const auto arr {static_cast<std::array<basis, static_cast<std::size_t>(X::size())>>(r)};
        o.elem = typeid(typename X::value_type).name();
        for (int i {}; i < X::size(); ++i)
        {
            const auto via_index {static_cast<basis>(r[i])};
            if (bits_of(via_index) != bits_of(arr[static_cast<std::size_t>(i)]))
            {
                o.msg += "[operator[] and array conversion disagree]";
            }
            o.lanes.push_back(lane_bits(arr[static_cast<std::size_t>(i)]));
        }
    }
    else if constexpr (mask_like<X>)
    {
        for (int i {}; i < X::size(); ++i)
        {
            o.mask.push_back(r[i] ? 1 : 0);
        }
    }
    else
    {
        using basis = typename X::basis_type;
        o.elem = typeid(X).name();
        o.lanes.push_back(lane_bits(static_cast<basis>(r)));
    }
}

inline void finish(outcome& o)
{
    if (o.kind != 0)
    {
        o.lanes.clear();
        o.mask.clear();
        o.elem.clear();
    }
    o.log = g_log;
}

inline void reset()
{
    g_log.clear();
    g_calls = 0;
}

template <class F>
auto guarded(F&& body) -> outcome
{
    outcome o {};
    reset();
    try
    {
        body(o);
    }
    catch (const std::exception& e)
    {
        o.kind = 2;
        o.exc = typeid(e).name();
        o.msg = e.what();
    }
    catch (...)
    {
        o.kind = 2;
        o.exc = "unknown";
    }
    finish(o);
    return o;
}

inline void print_outcome(const char* label, const outcome& o)
{
    std::printf("    %s: kind=%d", label, o.kind);
    if (o.kind == 2)
    {
        std::printf(" exc=%s msg=\"%s\"", o.exc.c_str(), o.msg.c_str());
    }
    std::printf(" elem=%s lanes=[", o.elem.c_str());
    for (const auto l : o.lanes)
    {
        std::printf("%" PRIx64 " ", l);
    }
    std::printf("] mask=[");
    for (const auto m : o.mask)
    {
        std::printf("%d", m);
    }
    std::printf("] handler=[");
    for (const auto& c : o.log)
    {
        std::printf("(%d,%" PRIx64 ",%s)", c.kind, c.fallback, c.msg.c_str());
    }
    std::printf("]\n");
}

inline long g_cases {};
inline long g_mismatches {};

template <class B, std::size_t N>
void print_array(const char* label, const std::array<B, N>& a)
{
    std::printf("    %s=[", label);
    for (const auto x : a)
    {
        std::printf("%" PRIx64 " ", bits_of(x));
    }
    std::printf("]\n");
}

struct site
{
    const char* name;
    const char* type;
    int n;
    int printed {0};
};

template <class B, std::size_t N>
void compare(site& s, const outcome& expected, const outcome& observed,
             const std::array<B, N>& a, const std::array<B, N>& b)
{
    ++g_cases;
    if (!(expected == observed))
    {
        ++g_mismatches;
        if (s.printed < 3)
        {
            ++s.printed;
            std::printf("MISMATCH %s on %s N=%d\n", s.name, s.type, s.n);
            print_array("a", a);
            print_array("b", b);
            print_outcome("scalar", expected);
            print_outcome("vector", observed);
        }
    }
}

// Binary operation: fv on vectors, fs on scalars, lane by lane
template <class T, int N, class In, class FV, class FS>
void check2(const char* name, const char* tname, const In& inputs, FV fv, FS fs)
{
    using basis = typename T::basis_type;
    using V = simd::vec<T, N>;
    site s {name, tname, N};

    for (const auto& [a, b] : inputs)
    {
        const auto expected {guarded([&](outcome& o)
        {
            for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
            {
                absorb(o, fs(T{sn::opaque(a[i])}, T{sn::opaque(b[i])}));
            }
        })};
        const auto observed {guarded([&](outcome& o)
        {
            const V va {sn::opaque(a)};
            const V vb {sn::opaque(b)};
            absorb(o, fv(va, vb));
        })};
        compare(s, expected, observed, a, b);
    }
}

template <class T, int N, class In, class F>
void check2(const char* name, const char* tname, const In& inputs, F f)
{
    check2<T, N>(name, tname, inputs, f, f);
}

// Whole-vector operation: fv on vectors, fe on the arrays of scalars (for folds and conversions)
template <class T, int N, class In, class FV, class FE>
void check_whole(const char* name, const char* tname, const In& inputs, FV fv, FE fe)
{
    using V = simd::vec<T, N>;
    site s {name, tname, N};

    for (const auto& [a, b] : inputs)
    {
        const auto expected {guarded([&](outcome& o)
        {
            std::array<T, static_cast<std::size_t>(N)> sa {};
            std::array<T, static_cast<std::size_t>(N)> sb {};
            for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
            {
                sa[i] = T{sn::opaque(a[i])};
                sb[i] = T{sn::opaque(b[i])};
            }
            fe(o, sa, sb);
        })};
        const auto observed {guarded([&](outcome& o)
        {
            const V va {sn::opaque(a)};
            const V vb {sn::opaque(b)};
            absorb(o, fv(va, vb));
        })};
        compare(s, expected, observed, a, b);
    }
}

// splitmix64
struct rng
{
    std::uint64_t s;

    auto next() -> std::uint64_t
    {
        s += 0x9E3779B97F4A7C15ULL;
        auto z {s};
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
};

} // namespace drv

#endif // L08_F1_DRV_HPP
