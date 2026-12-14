// Sanitizer and hardening sweep: every public vector operation over edge lanes, compared with
// the scalar loop. Its purpose is to run the lane kernels and the replay paths under UBSan, ASan,
// libstdc++ assertions and libc++ hardening on both backends; the comparison is a by-product.
// Usage: prog [seed]

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <optional>
#include <random>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::simd;

// A handler that returns a distinct value per call and logs its arguments
struct log_entry
{
    int kind;
    std::uint64_t bits;
    bool operator==(const log_entry&) const = default;
};

static std::vector<log_entry> g_log;
static unsigned g_tick;

template <typename B>
auto bits_of(const B v) -> std::uint64_t
{
    if constexpr (sizeof(B) == 4 && std::is_floating_point_v<B>)
    {
        std::uint32_t u;
        std::memcpy(&u, &v, 4);
        return u;
    }
    else if constexpr (std::is_floating_point_v<B>)
    {
        std::uint64_t u;
        std::memcpy(&u, &v, 8);
        return u;
    }
    else
    {
        return static_cast<std::uint64_t>(static_cast<std::make_unsigned_t<B>>(v));
    }
}

struct loud
{
    template <typename B>
    auto on_error(const error_kind k, const B v, const char*) const noexcept -> B
    {
        // NaN fallbacks are folded: which operand's payload a NaN result carries is unspecified
        g_log.push_back(log_entry {static_cast<int>(k), v != v ? 0x7ff8dead00000000ULL : bits_of(v)});
        ++g_tick;
        if constexpr (std::is_floating_point_v<B>)
        {
            return static_cast<B>(1000 + g_tick % 50U);
        }
        else
        {
            return static_cast<B>(static_cast<std::make_unsigned_t<B>>(7U + g_tick * 3U));
        }
    }
};

struct outcome
{
    std::vector<std::uint64_t> vals {};
    std::vector<int> flags {};
    bool nullopt {false};
    bool threw {false};
    std::string what {};
    std::string type {};
    std::vector<log_entry> log {};

    bool operator==(const outcome&) const = default;
};

template <typename B>
auto norm_bits(const B v) -> std::uint64_t
{
    if constexpr (std::is_floating_point_v<B>)
    {
        if (v != v)
        {
            return 0x7ff8dead00000000ULL; // every NaN folds to one pattern
        }
    }
    return bits_of(v);
}

// capture: scalar results append one lane, vector results all lanes
template <typename T>
    requires requires { typename T::basis_type; }
void capture(outcome& o, const T& x)
{
    if constexpr (requires { T::size(); })
    {
        for (int i {}; i < T::size(); ++i)
        {
            o.vals.push_back(norm_bits(static_cast<typename T::basis_type>(x[i])));
        }
    }
    else
    {
        o.vals.push_back(norm_bits(static_cast<typename T::basis_type>(x)));
    }
}

template <typename T>
void capture(outcome& o, const std::pair<T, bool>& p)
{
    capture(o, p.first);
    o.flags.push_back(p.second ? 1 : 0);
}

template <typename T, int N>
void capture(outcome& o, const std::pair<vec<T, N>, typename vec<T, N>::mask_type>& p)
{
    capture(o, p.first);
    for (int i {}; i < N; ++i)
    {
        o.flags.push_back(p.second[i] ? 1 : 0);
    }
}

template <typename T>
void capture(outcome& o, const std::optional<T>& p)
{
    if (!p)
    {
        o.nullopt = true;
    }
    else
    {
        capture(o, *p);
    }
}

inline void capture(outcome& o, const bool b)
{
    o.flags.push_back(b ? 1 : 0);
}

static long g_cases {};
static int g_bad {};

template <typename F>
auto run(F&& f) -> outcome
{
    outcome o {};
    g_log.clear();
    g_tick = 0;
    try
    {
        f(o);
    }
    catch (const std::exception& e)
    {
        o.vals.clear();
        o.flags.clear();
        o.nullopt = false;
        o.threw = true;
        o.what = e.what();
        o.type = typeid(e).name();
    }
    o.log = g_log;
    return o;
}

template <typename T, int N>
struct ctx
{
    using B = typename T::basis_type;
    using V = vec<T, N>;
    using arr = std::array<B, static_cast<std::size_t>(N)>;

    const char* name;
    arr a {};
    arr b {};
    arr c {};

    void report(const char* op, const outcome& s, const outcome& v) const
    {
        ++g_cases;
        if (s == v)
        {
            return;
        }
        ++g_bad;
        if (g_bad <= 40)
        {
            std::printf("VIOLATION: %s N=%d %s: scalar{threw=%d %s nullopt=%d} vector{threw=%d %s nullopt=%d} a=", name, N, op,
                        s.threw, s.what.c_str(), s.nullopt, v.threw, v.what.c_str(), v.nullopt);
            for (const auto x : a) { std::printf("%llx ", static_cast<unsigned long long>(bits_of(x))); }
            std::printf("b=");
            for (const auto x : b) { std::printf("%llx ", static_cast<unsigned long long>(bits_of(x))); }
            std::printf("| s=");
            for (const auto x : s.vals) { std::printf("%llx ", static_cast<unsigned long long>(x)); }
            std::printf("v=");
            for (const auto x : v.vals) { std::printf("%llx ", static_cast<unsigned long long>(x)); }
            std::printf("\n");
        }
    }

    // f(x, y) is callable with (T, T) and with (V, V)
    template <typename F>
    void binary(const char* op, F f) const
    {
        const V va {sn::opaque(V {a})};
        const V vb {sn::opaque(V {b})};
        const auto s {run([&](outcome& o) { for (std::size_t i {}; i < a.size(); ++i) { capture(o, f(T {a[i]}, T {b[i]})); } })};
        const auto v {run([&](outcome& o) { capture(o, f(va, vb)); })};
        report(op, s, v);
    }

    // The scalar loop of checked_* is nullopt when any lane is
    template <typename F>
    void binary_opt(const char* op, F f) const
    {
        const V va {sn::opaque(V {a})};
        const V vb {sn::opaque(V {b})};
        auto s {run([&](outcome& o)
        {
            for (std::size_t i {}; i < a.size(); ++i) { capture(o, f(T {a[i]}, T {b[i]})); }
        })};
        if (s.nullopt) { s.vals.clear(); }
        const auto v {run([&](outcome& o) { capture(o, f(va, vb)); })};
        report(op, s, v);
    }

    template <typename F>
    void unary(const char* op, F f) const
    {
        const V va {sn::opaque(V {a})};
        const auto s {run([&](outcome& o) { for (std::size_t i {}; i < a.size(); ++i) { capture(o, f(T {a[i]})); } })};
        const auto v {run([&](outcome& o) { capture(o, f(va)); })};
        report(op, s, v);
    }

    // Broadcast forms against the scalar loop with one fixed operand
    template <typename F>
    void broadcast(const char* op, F f) const
    {
        const V va {sn::opaque(V {a})};
        const T sb {sn::opaque(T {b[0]})};
        const auto s1 {run([&](outcome& o) { for (std::size_t i {}; i < a.size(); ++i) { capture(o, f(T {a[i]}, sb)); } })};
        const auto v1 {run([&](outcome& o) { capture(o, f(va, sb)); })};
        report(op, s1, v1);
        const auto s2 {run([&](outcome& o) { for (std::size_t i {}; i < a.size(); ++i) { capture(o, f(sb, T {a[i]})); } })};
        const auto v2 {run([&](outcome& o) { capture(o, f(sb, va)); })};
        report(op, s2, v2);
    }

    // Compound assignment and ++ --: the value after, and unchanged lanes when it throws
    template <typename F>
    void mutate(const char* op, F f) const
    {
        const V vb {sn::opaque(V {b})};
        const auto s {run([&](outcome& o)
        {
            for (std::size_t i {}; i < a.size(); ++i) { T x {a[i]}; f(x, T {b[i]}); capture(o, x); }
        })};
        V va {sn::opaque(V {a})};
        const auto v {run([&](outcome& o) { f(va, vb); capture(o, va); })};
        report(op, s, v);
        if (v.threw)
        {
            ++g_cases;
            for (int i {}; i < N; ++i)
            {
                if (bits_of(static_cast<B>(va[i])) != bits_of(a[static_cast<std::size_t>(i)]))
                {
                    ++g_bad;
                    std::printf("VIOLATION: %s N=%d %s: lane %d changed by an operation that threw\n", name, N, op, i);
                    break;
                }
            }
        }
    }

    void compare_all() const
    {
        const V va {sn::opaque(V {a})};
        const V vb {sn::opaque(V {b})};
        const auto one {[&](const char* op, auto f)
        {
            outcome s {};
            for (std::size_t i {}; i < a.size(); ++i) { s.flags.push_back(f(T {a[i]}, T {b[i]}) ? 1 : 0); }
            outcome v {};
            const auto m {f(va, vb)};
            for (int i {}; i < N; ++i) { v.flags.push_back(m[i] ? 1 : 0); }
            report(op, s, v);
        }};
        one("==", [](const auto& x, const auto& y) { return x == y; });
        one("!=", [](const auto& x, const auto& y) { return x != y; });
        one("<", [](const auto& x, const auto& y) { return x < y; });
        one("<=", [](const auto& x, const auto& y) { return x <= y; });
        one(">", [](const auto& x, const auto& y) { return x > y; });
        one(">=", [](const auto& x, const auto& y) { return x >= y; });

        // Mask reductions against plain loops
        const auto m {va < vb};
        int count {};
        int first {-1};
        int last {-1};
        for (int i {}; i < N; ++i)
        {
            if (T {a[static_cast<std::size_t>(i)]} < T {b[static_cast<std::size_t>(i)]})
            {
                ++count;
                if (first < 0) { first = i; }
                last = i;
            }
        }
        ++g_cases;
        if (reduce_count(m) != count || any_of(m) != (count > 0) || all_of(m) != (count == N) || none_of(m) != (count == 0) ||
            (count > 0 && (reduce_min_index(m) != first || reduce_max_index(m) != last)))
        {
            ++g_bad;
            std::printf("VIOLATION: %s N=%d mask reductions\n", name, N);
        }
    }

    void select_minmax() const
    {
        const V va {sn::opaque(V {a})};
        const V vb {sn::opaque(V {b})};
        const V vc {sn::opaque(V {c})};
        outcome s {};
        outcome v {};
        const auto m {va < vb};
        capture(v, select(m, va, vb));
        capture(v, simd::min(va, vb));
        capture(v, simd::max(va, vb));
        for (int pass {}; pass < 3; ++pass)
        {
            for (std::size_t i {}; i < a.size(); ++i)
            {
                const T x {a[i]};
                const T y {b[i]};
                const T r {pass == 0 ? (x < y ? x : y) : pass == 1 ? std::min(x, y) : std::max(x, y)};
                s.vals.push_back(bits_of(static_cast<B>(r)));
            }
        }
        // min, max, select are compared bit for bit, so use raw bits on both sides
        v.vals.clear();
        for (const auto& r : {select(m, va, vb), simd::min(va, vb), simd::max(va, vb)})
        {
            for (int i {}; i < N; ++i) { v.vals.push_back(bits_of(static_cast<B>(r[i]))); }
        }
        report("select/min/max", s, v);

        // clamp needs lo <= hi in every lane and no NaN bound
        bool ok {true};
        for (std::size_t i {}; i < a.size(); ++i)
        {
            if (!(T {b[i]} <= T {c[i]})) { ok = false; }
        }
        if (ok)
        {
            outcome cs {};
            outcome cv {};
            const auto r {simd::clamp(va, vb, vc)};
            for (std::size_t i {}; i < a.size(); ++i)
            {
                cs.vals.push_back(bits_of(static_cast<B>(std::clamp(T {a[i]}, T {b[i]}, T {c[i]}))));
                cv.vals.push_back(bits_of(static_cast<B>(r[static_cast<int>(i)])));
            }
            report("clamp", cs, cv);
        }
    }

    void reductions() const
    {
        const V va {sn::opaque(V {a})};
        const auto fold {[&](const char* op, auto f)
        {
            const auto s {run([&](outcome& o) { T r {a[0]}; for (std::size_t i {1}; i < a.size(); ++i) { r = f(r, T {a[i]}); } capture(o, r); })};
            const auto v {run([&](outcome& o) { capture(o, simd::reduce(va, f)); })};
            report(op, s, v);
        }};
        fold("reduce +", std::plus<> {});
        fold("reduce *", std::multiplies<> {});
        fold("reduce -", std::minus<> {});
        const auto s {run([&](outcome& o) { T r {a[0]}; for (std::size_t i {1}; i < a.size(); ++i) { r = r + T {a[i]}; } capture(o, r); })};
        const auto v {run([&](outcome& o) { capture(o, simd::reduce(va)); })};
        report("reduce default", s, v);

        bool has_nan {false};
        for (const auto x : a) { if (x != x) { has_nan = true; } }
        if (!has_nan)
        {
            T lo {a[0]};
            T hi {a[0]};
            for (std::size_t i {1}; i < a.size(); ++i)
            {
                lo = T {a[i]} < lo ? T {a[i]} : lo;
                hi = hi < T {a[i]} ? T {a[i]} : hi;
            }
            ++g_cases;
            // by value: which zero is returned is unspecified
            if (!(simd::reduce_min(va) == lo) || !(simd::reduce_max(va) == hi))
            {
                ++g_bad;
                std::printf("VIOLATION: %s N=%d reduce_min/reduce_max\n", name, N);
            }
        }
    }

    void loads_stores() const
    {
        std::array<T, static_cast<std::size_t>(N) + 3U> buf {};
        for (std::size_t i {}; i < buf.size(); ++i) { buf[i] = T {i < a.size() ? a[i] : b[0]}; }
        for (std::size_t len {}; len <= buf.size(); ++len)
        {
            const auto v1 {partial_load<V>(std::span<const T> {buf.data(), sn::opaque(len)})};
            const auto v2 {partial_load<V>(buf.begin(), static_cast<std::ptrdiff_t>(sn::opaque(len)))};
            ++g_cases;
            for (int i {}; i < N; ++i)
            {
                const auto want {static_cast<std::size_t>(i) < len ? bits_of(static_cast<B>(buf[static_cast<std::size_t>(i)])) : bits_of(B {})};
                if (bits_of(static_cast<B>(v1[i])) != want || bits_of(static_cast<B>(v2[i])) != want)
                {
                    ++g_bad;
                    std::printf("VIOLATION: %s N=%d partial_load len=%zu lane %d\n", name, N, len, i);
                    break;
                }
            }
            std::array<T, static_cast<std::size_t>(N) + 3U> out {};
            out.fill(T {b[0]});
            partial_store(V {a}, std::span<T> {out.data(), sn::opaque(len)});
            ++g_cases;
            for (std::size_t i {}; i < out.size(); ++i)
            {
                const auto want {i < len && i < a.size() ? bits_of(a[i]) : bits_of(b[0])};
                if (bits_of(static_cast<B>(out[i])) != want)
                {
                    ++g_bad;
                    std::printf("VIOLATION: %s N=%d partial_store len=%zu elem %zu\n", name, N, len, i);
                    break;
                }
            }
        }
        const auto u {unchecked_load<V>(buf)};
        const auto back {static_cast<arr>(u)};
        ++g_cases;
        for (std::size_t i {}; i < a.size(); ++i)
        {
            if (bits_of(back[i]) != bits_of(a[i])) { ++g_bad; std::printf("VIOLATION: %s N=%d unchecked_load / array conversion lane %zu\n", name, N, i); break; }
        }
        unchecked_store(u, buf);
        const V gen {[&](const auto i) { return T {a[static_cast<std::size_t>(static_cast<int>(i))]}; }};
        ++g_cases;
        if (!all_of(gen == V {a}) && !std::is_floating_point_v<B>) { ++g_bad; std::printf("VIOLATION: %s N=%d generator\n", name, N); }
    }
};

template <typename T, int N>
void int_case(const ctx<T, N>& x)
{
    using B = typename T::basis_type;

#ifdef SWEEP_SELFTEST
    // Planted difference: the vector side saturates where the scalar side wraps
    x.binary("planted", [](const auto& p, const auto& q)
    {
        if constexpr (requires { p.size(); }) { return saturating_add(p, q); } else { return overflowing_add(p, q).first; }
    });
#endif
    x.binary("+", [](const auto& p, const auto& q) { return p + q; });
    x.binary("-", [](const auto& p, const auto& q) { return p - q; });
    x.binary("*", [](const auto& p, const auto& q) { return p * q; });
    x.binary("/", [](const auto& p, const auto& q) { return p / q; });
    x.binary("%", [](const auto& p, const auto& q) { return p % q; });
    x.broadcast("+ T", [](const auto& p, const auto& q) { return p + q; });
    x.broadcast("- T", [](const auto& p, const auto& q) { return p - q; });
    x.broadcast("* T", [](const auto& p, const auto& q) { return p * q; });
    x.broadcast("/ T", [](const auto& p, const auto& q) { return p / q; });
    x.broadcast("% T", [](const auto& p, const auto& q) { return p % q; });
    x.mutate("+=", [](auto& p, const auto& q) { p += q; });
    x.mutate("-=", [](auto& p, const auto& q) { p -= q; });
    x.mutate("*=", [](auto& p, const auto& q) { p *= q; });
    x.mutate("/=", [](auto& p, const auto& q) { p /= q; });
    x.mutate("%=", [](auto& p, const auto& q) { p %= q; });
    x.mutate("++p", [](auto& p, const auto&) { ++p; });
    x.mutate("p++", [](auto& p, const auto&) { p++; });
    x.mutate("--p", [](auto& p, const auto&) { --p; });
    x.mutate("p--", [](auto& p, const auto&) { p--; });
    x.binary("saturating_add", [](const auto& p, const auto& q) { return saturating_add(p, q); });
    x.binary("saturating_sub", [](const auto& p, const auto& q) { return saturating_sub(p, q); });
    x.binary("saturating_mul", [](const auto& p, const auto& q) { return saturating_mul(p, q); });
    x.binary("saturating_div", [](const auto& p, const auto& q) { return saturating_div(p, q); });
    x.binary("saturating_mod", [](const auto& p, const auto& q) { return saturating_mod(p, q); });
    x.binary("overflowing_add", [](const auto& p, const auto& q) { return overflowing_add(p, q); });
    x.binary("overflowing_sub", [](const auto& p, const auto& q) { return overflowing_sub(p, q); });
    x.binary("overflowing_mul", [](const auto& p, const auto& q) { return overflowing_mul(p, q); });
    x.binary("overflowing_div", [](const auto& p, const auto& q) { return overflowing_div(p, q); });
    x.binary("overflowing_mod", [](const auto& p, const auto& q) { return overflowing_mod(p, q); });
    x.binary_opt("checked_add", [](const auto& p, const auto& q) { return checked_add(p, q); });
    x.binary_opt("checked_sub", [](const auto& p, const auto& q) { return checked_sub(p, q); });
    x.binary_opt("checked_mul", [](const auto& p, const auto& q) { return checked_mul(p, q); });
    x.binary_opt("checked_div", [](const auto& p, const auto& q) { return checked_div(p, q); });
    x.binary_opt("checked_mod", [](const auto& p, const auto& q) { return checked_mod(p, q); });
    x.binary("add<throw>", [](const auto& p, const auto& q) { return add<overflow_policy::throw_exception>(p, q); });
    x.binary("mul<throw>", [](const auto& p, const auto& q) { return mul<overflow_policy::throw_exception>(p, q); });
    x.binary("sub<saturate>", [](const auto& p, const auto& q) { return sub<overflow_policy::saturate>(p, q); });
    x.binary("div<saturate>", [](const auto& p, const auto& q) { return div<overflow_policy::saturate>(p, q); });
    x.binary("mod<overflow_tuple>", [](const auto& p, const auto& q) { return mod<overflow_policy::overflow_tuple>(p, q); });
    x.binary_opt("mul<checked>", [](const auto& p, const auto& q) { return mul<overflow_policy::checked>(p, q); });

    if constexpr (sizeof(B) < 8)
    {
        x.binary("widening_add", [](const auto& p, const auto& q) { return widening_add(p, q); });
        x.binary("widening_mul", [](const auto& p, const auto& q) { return widening_mul(p, q); });
        x.binary("mul<widen>", [](const auto& p, const auto& q) { return mul<overflow_policy::widen>(p, q); });
    }

    if constexpr (std::is_signed_v<B>)
    {
        x.unary("unary -", [](const auto& p) { return -p; });
    }
    else
    {
        x.binary("<<", [](const auto& p, const auto& q) { return p << q; });
        x.binary(">>", [](const auto& p, const auto& q) { return p >> q; });
        x.binary("&", [](const auto& p, const auto& q) { return p & q; });
        x.binary("|", [](const auto& p, const auto& q) { return p | q; });
        x.binary("^", [](const auto& p, const auto& q) { return p ^ q; });
        x.unary("~", [](const auto& p) { return ~p; });
        x.broadcast("<< T", [](const auto& p, const auto& q) { return p << q; });
        x.broadcast(">> T", [](const auto& p, const auto& q) { return p >> q; });
        x.mutate("<<=", [](auto& p, const auto& q) { p <<= q; });
        x.mutate(">>=", [](auto& p, const auto& q) { p >>= q; });
        x.mutate("&=", [](auto& p, const auto& q) { p &= q; });
        x.mutate("|=", [](auto& p, const auto& q) { p |= q; });
        x.mutate("^=", [](auto& p, const auto& q) { p ^= q; });
        x.binary("saturating_shl", [](const auto& p, const auto& q) { return saturating_shl(p, q); });
        x.binary("saturating_shr", [](const auto& p, const auto& q) { return saturating_shr(p, q); });
        x.binary("overflowing_shl", [](const auto& p, const auto& q) { return overflowing_shl(p, q); });
        x.binary("overflowing_shr", [](const auto& p, const auto& q) { return overflowing_shr(p, q); });
        x.binary_opt("checked_shl", [](const auto& p, const auto& q) { return checked_shl(p, q); });
        x.binary_opt("checked_shr", [](const auto& p, const auto& q) { return checked_shr(p, q); });
        x.binary("shl<throw>", [](const auto& p, const auto& q) { return shl<overflow_policy::throw_exception>(p, q); });
        x.binary("shr<saturate>", [](const auto& p, const auto& q) { return shr<overflow_policy::saturate>(p, q); });
    }

    x.compare_all();
    x.select_minmax();
    x.reductions();
    x.loads_stores();
}

template <typename T, int N>
void float_case(const ctx<T, N>& x)
{
    x.binary("+", [](const auto& p, const auto& q) { return p + q; });
    x.binary("-", [](const auto& p, const auto& q) { return p - q; });
    x.binary("*", [](const auto& p, const auto& q) { return p * q; });
    x.binary("/", [](const auto& p, const auto& q) { return p / q; });
    x.broadcast("+ T", [](const auto& p, const auto& q) { return p + q; });
    x.broadcast("- T", [](const auto& p, const auto& q) { return p - q; });
    x.broadcast("* T", [](const auto& p, const auto& q) { return p * q; });
    x.broadcast("/ T", [](const auto& p, const auto& q) { return p / q; });
    x.binary("overflowing_add", [](const auto& p, const auto& q) { return overflowing_add(p, q); });
    x.binary("overflowing_sub", [](const auto& p, const auto& q) { return overflowing_sub(p, q); });
    x.binary("overflowing_mul", [](const auto& p, const auto& q) { return overflowing_mul(p, q); });
    x.binary("overflowing_div", [](const auto& p, const auto& q) { return overflowing_div(p, q); });
    x.compare_all();
    x.select_minmax();
    x.reductions();
    x.loads_stores();
}

template <typename B>
auto int_edges() -> std::vector<B>
{
    constexpr auto mx {std::numeric_limits<B>::max()};
    constexpr auto mn {std::numeric_limits<B>::min()};
    constexpr int d {std::numeric_limits<B>::digits};
    std::vector<B> e {B {0}, B {1}, B {2}, B {3}, B {7}, mx, static_cast<B>(mx - 1), static_cast<B>(mx / 2), static_cast<B>(mx / 2 + 1),
                      static_cast<B>(mx / 3), static_cast<B>(d), static_cast<B>(d - 1), static_cast<B>(d / 2), mn, static_cast<B>(mn + 1),
                      static_cast<B>(B {1} << (d / 2)), static_cast<B>((B {1} << (d / 2)) - 1), static_cast<B>((B {1} << (d / 2)) + 1),
                      static_cast<B>(B {1} << (d - 1)), static_cast<B>(B {1} << (d - 2))};
    if constexpr (std::is_signed_v<B>)
    {
        for (const B v : {B {-1}, B {-2}, B {-3}, static_cast<B>(-(mx / 2)), static_cast<B>(mn / 2), static_cast<B>(mn / 3), static_cast<B>(-(B {1} << (d / 2)))})
        {
            e.push_back(v);
        }
    }
    else
    {
        e.push_back(static_cast<B>(B {1} << (d - 1)));
        e.push_back(static_cast<B>(mx >> 1));
        e.push_back(static_cast<B>(mx >> (d / 2)));
        e.push_back(static_cast<B>(static_cast<B>(mx >> (d / 2)) + 1));
        e.push_back(static_cast<B>(static_cast<B>(mx >> (d / 2)) + 2));
    }
    return e;
}

template <typename B>
auto float_edges() -> std::vector<B>
{
    using L = std::numeric_limits<B>;
    return {B {0}, -B {0}, B {1}, B {-1}, B {2}, B {0.5}, L::max(), L::lowest(), L::min(), L::denorm_min(), -L::denorm_min(),
            L::infinity(), -L::infinity(), L::quiet_NaN(), -L::quiet_NaN(), L::signaling_NaN(), L::max() / 2, L::epsilon(), B {3},
            static_cast<B>(1e30), static_cast<B>(-1e30), static_cast<B>(1e-30)};
}

template <typename T, int N, typename Rng, typename Case>
void drive(const char* name, const std::vector<typename T::basis_type>& e, Rng& rng, const int random_rounds, Case run_case)
{
    using B = typename T::basis_type;
    ctx<T, N> x {};
    x.name = name;
    const auto pick {[&] { return e[static_cast<std::size_t>(rng() % e.size())]; }};

    // 1: one edge pair in one lane (first, middle, last), benign values elsewhere
    for (const B ea : e)
    {
        for (const B eb : e)
        {
            for (const int at : {0, N / 2, N - 1})
            {
                x.a.fill(B {5});
                x.b.fill(B {3});
                x.c.fill(B {9});
                x.a[static_cast<std::size_t>(at)] = ea;
                x.b[static_cast<std::size_t>(at)] = eb;
                x.c[static_cast<std::size_t>(at)] = eb < ea ? ea : eb;
                run_case(x);
                if (N == 1) { break; }
            }
        }
    }

    // 2: random edge lanes everywhere
    for (int r {}; r < random_rounds; ++r)
    {
        for (std::size_t i {}; i < x.a.size(); ++i)
        {
            x.a[i] = pick();
            x.b[i] = pick();
            x.c[i] = pick();
        }
        run_case(x);
    }
}

template <typename U, int N, typename Rng>
void int_types(const char* base, Rng& rng, const int rounds)
{
    using B = typename U::basis_type;
    const auto e {int_edges<B>()};
    const std::string n1 {base};
    const std::string n2 {std::string {"sat_"} + base};
    const std::string n3 {std::string {"handler_"} + base};
    const auto run_case {[](const auto& x) { int_case(x); }};

    drive<U, N>(n1.c_str(), e, rng, rounds, run_case);
    if constexpr (std::is_signed_v<B>)
    {
        drive<detail::signed_integer_basis<B, overflow_policy::saturate>, N>(n2.c_str(), e, rng, rounds, run_case);
        drive<detail::signed_integer_basis<B, detail::type_policy_v<loud>>, N>(n3.c_str(), e, rng, rounds, run_case);
    }
    else
    {
        drive<detail::unsigned_integer_basis<B, overflow_policy::saturate>, N>(n2.c_str(), e, rng, rounds, run_case);
        drive<detail::unsigned_integer_basis<B, detail::type_policy_v<loud>>, N>(n3.c_str(), e, rng, rounds, run_case);
    }
}

template <typename U, int N, typename Rng>
void float_types(const char* base, Rng& rng, const int rounds)
{
    using B = typename U::basis_type;
    const auto e {float_edges<B>()};
    const std::string n1 {base};
    const std::string n2 {std::string {"sat_"} + base};
    const std::string n3 {std::string {"handler_"} + base};
    const auto run_case {[](const auto& x) { float_case(x); }};

    drive<U, N>(n1.c_str(), e, rng, rounds, run_case);
    drive<detail::float_basis<B, overflow_policy::saturate>, N>(n2.c_str(), e, rng, rounds, run_case);
    drive<detail::float_basis<B, detail::type_policy_v<loud>>, N>(n3.c_str(), e, rng, rounds, run_case);
}

#ifndef SWEEP_N
#define SWEEP_N 3
#endif

#ifndef SWEEP_ROUNDS
#define SWEEP_ROUNDS 300
#endif

int main(int argc, char** argv)
{
    std::mt19937_64 rng {argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 12345ULL};
    constexpr int n {SWEEP_N};

#ifdef SWEEP_ONLY
    SWEEP_ONLY
#else
    int_types<u8, n>("u8", rng, SWEEP_ROUNDS);
    int_types<u16, n>("u16", rng, SWEEP_ROUNDS);
    int_types<u32, n>("u32", rng, SWEEP_ROUNDS);
    int_types<u64, n>("u64", rng, SWEEP_ROUNDS);
    int_types<i8, n>("i8", rng, SWEEP_ROUNDS);
    int_types<i16, n>("i16", rng, SWEEP_ROUNDS);
    int_types<i32, n>("i32", rng, SWEEP_ROUNDS);
    int_types<i64, n>("i64", rng, SWEEP_ROUNDS);
    float_types<f32, n>("f32", rng, SWEEP_ROUNDS);
    float_types<f64, n>("f64", rng, SWEEP_ROUNDS);
#endif

    std::printf("N=%d cases=%ld bad=%d\n", n, g_cases, g_bad);
    return g_bad != 0 ? 1 : 0;
}
