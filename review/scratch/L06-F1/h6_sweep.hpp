// H6: arithmetic sweep over many bound shapes. Oracle in __int128 (bases up to 64 bits), independent of the library.
#include <boost/safe_numbers/bounded_integers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;
using wide = __int128;

static long g_cases {}, g_fail {};

enum class kind { value, overflow, underflow, domain };

struct outcome
{
    kind k;
    wide v;
};

static const char* kname(const kind k)
{
    switch (k) { case kind::value: return "value"; case kind::overflow: return "overflow_error"; case kind::underflow: return "underflow_error"; default: return "domain_error"; }
}

static void print_wide(const wide v)
{
    if (v < 0) { std::printf("-%llu", static_cast<unsigned long long>(-v)); }
    else if (v > static_cast<wide>(UINT64_MAX)) { std::printf("(big)"); }
    else { std::printf("%llu", static_cast<unsigned long long>(v)); }
}

template <class T, class F>
static outcome observe(F&& f)
{
    using U = typename T::basis_type::basis_type;
    try
    {
        const T r {f()};
        return {kind::value, static_cast<wide>(static_cast<U>(r))};
    }
    catch (const std::overflow_error&) { return {kind::overflow, 0}; }
    catch (const std::underflow_error&) { return {kind::underflow, 0}; }
    catch (const std::domain_error&) { return {kind::domain, 0}; }
}

template <class U>
static outcome classify(const wide r, const wide lo, const wide hi)
{
    const wide tmin {std::numeric_limits<U>::min()}, tmax {std::numeric_limits<U>::max()};
    if (r > tmax) { return {kind::overflow, 0}; }
    if (r < tmin) { return {kind::underflow, 0}; }
    if (r < lo || r > hi) { return {kind::domain, 0}; }
    return {kind::value, r};
}

// exact product; a magnitude beyond __int128 only happens for two large non-negative operands
template <class U>
static outcome mul_outcome(const wide a, const wide b, const wide lo, const wide hi)
{
    wide r {};
    if (__builtin_mul_overflow(a, b, &r)) { return {kind::overflow, 0}; }
    return classify<U>(r, lo, hi);
}

static void check(const char* type, const char* op, const wide a, const wide b, const outcome want, const outcome got)
{
    ++g_cases;
    if (want.k != got.k || (want.k == kind::value && want.v != got.v))
    {
        ++g_fail;
        if (g_fail < 40)
        {
            std::printf("VIOLATION: %s: ", type); print_wide(a); std::printf(" %s ", op); print_wide(b);
            std::printf(": got %s ", kname(got.k)); print_wide(got.v); std::printf(", want %s ", kname(want.k)); print_wide(want.v); std::printf("\n");
        }
    }
}

template <class T>
static void ops(const char* name, const wide lo, const wide hi, const wide a, const wide b, const T x, const T y)
{
    using U = typename T::basis_type::basis_type;
    constexpr bool sgn {std::numeric_limits<U>::is_signed};
    const wide tmin {std::numeric_limits<U>::min()};
    check(name, "+", a, b, classify<U>(a + b, lo, hi), observe<T>([&] { return x + y; }));
    check(name, "-", a, b, classify<U>(a - b, lo, hi), observe<T>([&] { return x - y; }));
    check(name, "*", a, b, mul_outcome<U>(a, b, lo, hi), observe<T>([&] { return x * y; }));
    {
        outcome w {};
        if (b == 0) { w = {kind::domain, 0}; }
        else if (sgn && a == tmin && b == -1) { w = {kind::overflow, 0}; }
        else { w = classify<U>(a / b, lo, hi); }
        check(name, "/", a, b, w, observe<T>([&] { return x / y; }));
        if (b == 0) { w = {kind::domain, 0}; }
        else if (sgn && a == tmin && b == -1) { w = {kind::overflow, 0}; }
        else { w = classify<U>(a % b, lo, hi); }
        check(name, "%", a, b, w, observe<T>([&] { return x % y; }));
    }
    // compound forms, with the strong guarantee
    {
        T z {x};
        const outcome g {observe<T>([&] { z += y; return z; })};
        check(name, "+=", a, b, classify<U>(a + b, lo, hi), g);
        if (g.k != kind::value && static_cast<wide>(static_cast<U>(z)) != a) { ++g_fail; std::printf("VIOLATION: %s += changed the object on a throw\n", name); }
    }
    {
        T z {x};
        const outcome g {observe<T>([&] { z -= y; return z; })};
        check(name, "-=", a, b, classify<U>(a - b, lo, hi), g);
        if (g.k != kind::value && static_cast<wide>(static_cast<U>(z)) != a) { ++g_fail; std::printf("VIOLATION: %s -= changed the object on a throw\n", name); }
    }
    {
        T z {x};
        const outcome g {observe<T>([&] { z *= y; return z; })};
        check(name, "*=", a, b, mul_outcome<U>(a, b, lo, hi), g);
        if (g.k != kind::value && static_cast<wide>(static_cast<U>(z)) != a) { ++g_fail; std::printf("VIOLATION: %s *= changed the object on a throw\n", name); }
    }
}

template <class T>
static void unary(const char* name, const wide lo, const wide hi, const wide a, const T x)
{
    using U = typename T::basis_type::basis_type;
    {
        T z {x};
        const outcome g {observe<T>([&] { ++z; return z; })};
        check(name, "++", a, 0, classify<U>(a + 1, lo, hi), g);
        if (g.k != kind::value && static_cast<wide>(static_cast<U>(z)) != a) { ++g_fail; std::printf("VIOLATION: %s ++ changed the object on a throw\n", name); }
    }
    {
        T z {x};
        const outcome g {observe<T>([&] { --z; return z; })};
        check(name, "--", a, 0, classify<U>(a - 1, lo, hi), g);
        if (g.k != kind::value && static_cast<wide>(static_cast<U>(z)) != a) { ++g_fail; std::printf("VIOLATION: %s -- changed the object on a throw\n", name); }
    }
    {
        T z {x};
        const outcome g {observe<T>([&] { return z++; })};
        const outcome w {classify<U>(a + 1, lo, hi)};
        check(name, "post++ (old value)", a, 0, w.k == kind::value ? outcome {kind::value, a} : w, g);
        if (w.k == kind::value && static_cast<wide>(static_cast<U>(z)) != a + 1) { ++g_fail; std::printf("VIOLATION: %s post++ stored a wrong value\n", name); }
    }
    {
        T z {x};
        const outcome g {observe<T>([&] { return z--; })};
        const outcome w {classify<U>(a - 1, lo, hi)};
        check(name, "post-- (old value)", a, 0, w.k == kind::value ? outcome {kind::value, a} : w, g);
        if (w.k == kind::value && static_cast<wide>(static_cast<U>(z)) != a - 1) { ++g_fail; std::printf("VIOLATION: %s post-- stored a wrong value\n", name); }
    }
    if constexpr (std::numeric_limits<U>::is_signed)
    {
        const wide tmin {std::numeric_limits<U>::min()};
        outcome w {};
        if (a == tmin) { w = {kind::overflow, 0}; }
        else { w = classify<U>(-a, lo, hi); }
        check(name, "neg", a, 0, w, observe<T>([&] { return -x; }));
        check(name, "pos", a, 0, {kind::value, a}, observe<T>([&] { return +x; }));
    }
}

static std::uint64_t g_rng {0x9E3779B97F4A7C15ULL};
static std::uint64_t next_rand()
{
    g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17;
    return g_rng;
}

static std::vector<wide> domain_values(const wide lo, const wide hi, const int extra)
{
    std::vector<wide> v;
    const auto add {[&](const wide x) { if (x >= lo && x <= hi) { for (const auto y : v) { if (y == x) { return; } } v.push_back(x); } }};
    for (int d {}; d <= 3; ++d) { add(lo + d); add(hi - d); add(d); add(-d); add((lo + hi) / 2 + d); }
    for (int k {1}; k < 64; ++k)
    {
        if (next_rand() % 4 != 0) { continue; }
        const wide p {static_cast<wide>(1) << k};
        add(p); add(p - 1); add(p + 1); add(-p); add(-p + 1); add(-p - 1);
    }
    // roots and quotients of the bounds
    for (const wide t : {hi, lo < 0 ? -lo : lo})
    {
        if (t <= 0) { continue; }
        wide r {1};
        while (r * r <= t && r < (static_cast<wide>(1) << 33)) { r *= 2; }
        wide a {r / 2}, b {r};
        while (a + 1 < b) { const wide m {(a + b) / 2}; if (m * m <= t) { a = m; } else { b = m; } }
        for (int d {-1}; d <= 1; ++d) { add(a + d); add(-(a + d)); }
        for (const wide q : {2, 3, 5, 7, 10}) { add(t / q); add(t / q + 1); add(-(t / q)); add(-(t / q) - 1); }
    }
    const wide span {hi - lo + 1};
    for (int i {}; i < extra; ++i)
    {
        const unsigned __int128 r {(static_cast<unsigned __int128>(next_rand()) << 64) | next_rand()};
        add(lo + static_cast<wide>(r % static_cast<unsigned __int128>(span)));
    }
    return v;
}

template <class T>
static void sweep(const char* name, const wide lo, const wide hi)
{
    using U = typename T::basis_type::basis_type;
    const std::vector<wide> vals {domain_values(lo, hi, 12)};
    // opaque operands
    for (const wide a : vals)
    {
        const T x {sn::opaque(T {static_cast<U>(a)})};
        unary<T>(name, lo, hi, a, x);
        for (const wide b : vals)
        {
            const T y {sn::opaque(T {static_cast<U>(b)})};
            ops<T>(name, lo, hi, a, b, x, y);
        }
    }
    // operands the optimizer can see: a window at each end of the domain, built from loop counters
    const wide w {hi - lo < 24 ? hi - lo : 24};
    for (wide i {}; i <= w; ++i)
    {
        for (wide j {}; j <= w; ++j)
        {
            const wide a1 {lo + i}, b1 {lo + j}, a2 {hi - i}, b2 {hi - j};
            ops<T>(name, lo, hi, a1, b1, T {static_cast<U>(a1)}, T {static_cast<U>(b1)});
            ops<T>(name, lo, hi, a2, b2, T {static_cast<U>(a2)}, T {static_cast<U>(b2)});
            ops<T>(name, lo, hi, a1, b2, T {static_cast<U>(a1)}, T {static_cast<U>(b2)});
            ops<T>(name, lo, hi, a2, b1, T {static_cast<U>(a2)}, T {static_cast<U>(b1)});
        }
        unary<T>(name, lo, hi, lo + i, T {static_cast<U>(lo + i)});
        unary<T>(name, lo, hi, hi - i, T {static_cast<U>(hi - i)});
    }
}
