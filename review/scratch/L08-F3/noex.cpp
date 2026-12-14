// Termination audit: every vector operation that can report an error through an exception
// is run in a forked child with a failing lane. A child that dies from a signal (std::terminate
// through a wrong noexcept) is a violation. Also prints noexcept(expr) for each case.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/exit_probe.hpp"

#include <cstdio>
#include <functional>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

struct my_err : std::runtime_error
{
    my_err() : std::runtime_error {"handler threw"} {}
};

struct thrower
{
    template <typename B>
    constexpr auto on_error(error_kind, B, const char*) const -> B
    {
        throw my_err {};
    }
};

struct quiet
{
    template <typename B>
    constexpr auto on_error(error_kind, B v, const char*) const noexcept -> B
    {
        return v;
    }
};

static int g_bad {};
static int g_cases {};

#define CASE(desc, expect_throw, expr)                                                              \
    do                                                                                              \
    {                                                                                               \
        ++g_cases;                                                                                  \
        const bool nx {noexcept(expr)};                                                             \
        const auto r {sn::run_in_child([&] { static_cast<void>(expr); })};                          \
        const bool threw {r.how == sn::child_end::threw};                                           \
        const bool ok {(expect_throw) ? threw : r.how == sn::child_end::returned};                 \
        if (!ok || (nx && threw) || r.how == sn::child_end::signaled)                              \
        {                                                                                           \
            ++g_bad;                                                                                \
            std::printf("VIOLATION: %s: noexcept=%d outcome=%s\n", desc, nx, r.describe().c_str()); \
        }                                                                                           \
    } while (false)

template <typename T, int N>
auto lanes(const typename T::basis_type fill, const typename T::basis_type special, const int at) -> simd::vec<T, N>
{
    std::array<typename T::basis_type, static_cast<std::size_t>(N)> a {};
    a.fill(fill);
    a[static_cast<std::size_t>(at)] = special;
    return sn::opaque(simd::vec<T, N> {a});
}

// T: an integer element type whose operators throw on error (throwing or thrower handler)
template <typename T, int N>
void int_ops(const char* name, const bool is_signed)
{
    using B = typename T::basis_type;
    using V = simd::vec<T, N>;
    constexpr auto mx {std::numeric_limits<B>::max()};
    constexpr auto mn {std::numeric_limits<B>::min()};
    const int at {N - 1};

    const V big {lanes<T, N>(B {1}, mx, at)};
    const V small {lanes<T, N>(B {1}, mn, at)};
    const V one {lanes<T, N>(B {1}, B {1}, 0)};
    const V two {lanes<T, N>(B {1}, B {2}, at)};
    const V zero {lanes<T, N>(B {1}, B {0}, at)};
    const T sone {sn::opaque(T {B {1}})};
    const T szero {sn::opaque(T {B {0}})};
    const T smx {sn::opaque(T {mx})};
    char d[128];

#define D(op) (std::snprintf(d, sizeof(d), "%s N=%d %s", name, N, op), d)

    CASE(D("big + one"), true, big + one);
    CASE(D("small - one"), true, small - one);
    CASE(D("big * two"), true, big * two);
    CASE(D("one / zero"), true, one / zero);
    CASE(D("one % zero"), true, one % zero);
    CASE(D("big + T"), true, big + sone);
    CASE(D("T + big"), true, sone + big);
    CASE(D("T - one (mn)"), true, sn::opaque(T {mn}) - one);
    CASE(D("one * T(max) lanes 2"), true, two * smx);
    CASE(D("one / T(0)"), true, one / szero);
    CASE(D("T / zero"), true, sone / zero);
    CASE(D("one % T(0)"), true, one % szero);
    CASE(D("+="), true, [&] { auto v {big}; v += one; return v; }());
    CASE(D("-="), true, [&] { auto v {small}; v -= one; return v; }());
    CASE(D("*="), true, [&] { auto v {big}; v *= two; return v; }());
    CASE(D("/="), true, [&] { auto v {one}; v /= zero; return v; }());
    CASE(D("%="), true, [&] { auto v {one}; v %= zero; return v; }());
    CASE(D("+= T"), true, [&] { auto v {big}; v += sone; return v; }());
    CASE(D("/= T"), true, [&] { auto v {one}; v /= szero; return v; }());
    CASE(D("++v"), true, [&] { auto v {big}; ++v; return v; }());
    CASE(D("v++"), true, [&] { auto v {big}; v++; return v; }());
    CASE(D("--v"), true, [&] { auto v {small}; --v; return v; }());
    CASE(D("v--"), true, [&] { auto v {small}; v--; return v; }());
    CASE(D("reduce +"), true, simd::reduce(lanes<T, N>(mx, mx, 0)));
    CASE(D("reduce *"), true, simd::reduce(lanes<T, N>(mx, mx, 0), std::multiplies<> {}));
    CASE(D("reduce lambda"), true, simd::reduce(lanes<T, N>(mx, mx, 0), [](const T a, const T b) { return a + b; }));

    if constexpr (std::is_signed_v<B>)
    {
        const V neg1 {lanes<T, N>(B {1}, static_cast<B>(-1), at)};
        CASE(D("-small"), true, -small);
        CASE(D("small / -1"), true, small / neg1);
        CASE(D("small % -1"), true, small % neg1);
        CASE(D("small /= -1"), true, [&] { auto v {small}; v /= neg1; return v; }());
    }
    else
    {
        const V wide {lanes<T, N>(B {1}, static_cast<B>(std::numeric_limits<B>::digits), at)};
        CASE(D("big << one"), true, big << one);
        CASE(D("one >> digits"), true, one >> wide);
        CASE(D("<<="), true, [&] { auto v {big}; v <<= one; return v; }());
        CASE(D(">>="), true, [&] { auto v {one}; v >>= wide; return v; }());
        CASE(D("big << T"), true, big << sone);
    }

#undef D
}

// Division by zero and conversions throw std::domain_error whatever the element policy
template <typename T, typename Narrow, int N>
void always_throw(const char* name)
{
    using B = typename T::basis_type;
    using V = simd::vec<T, N>;
    const int at {N - 1};
    const V one {lanes<T, N>(B {1}, B {1}, 0)};
    const V zero {lanes<T, N>(B {1}, B {0}, at)};
    const V big {lanes<T, N>(B {1}, std::numeric_limits<B>::max(), at)};
    char d[128];

#define D(op) (std::snprintf(d, sizeof(d), "%s N=%d %s", name, N, op), d)

    CASE(D("saturating_div by 0"), true, simd::saturating_div(one, zero));
    CASE(D("saturating_mod by 0"), true, simd::saturating_mod(one, zero));
    CASE(D("overflowing_div by 0"), true, simd::overflowing_div(one, zero));
    CASE(D("overflowing_mod by 0"), true, simd::overflowing_mod(one, zero));
    CASE(D("div<saturate> by 0"), true, simd::div<overflow_policy::saturate>(one, zero));
    CASE(D("mod<overflow_tuple> by 0"), true, simd::mod<overflow_policy::overflow_tuple>(one, zero));
    CASE(D("div<throw_exception> by 0"), true, simd::div<overflow_policy::throw_exception>(one, zero));
    CASE(D("add<throw_exception>"), true, simd::add<overflow_policy::throw_exception>(big, one));
    CASE(D("mul<throw_exception>"), true, simd::mul<overflow_policy::throw_exception>(big, big));
    CASE(D("sub<throw_exception>"), true, simd::sub<overflow_policy::throw_exception>(lanes<T, N>(B {1}, std::numeric_limits<B>::min(), at), one));
    CASE(D("narrowing conversion"), true, (simd::vec<Narrow, N> {big}));
    CASE(D("checked_div by 0"), false, simd::checked_div(one, zero));
    CASE(D("checked_add"), false, simd::checked_add(big, one));
    CASE(D("saturating_add"), false, simd::saturating_add(big, one));
    CASE(D("overflowing_mul"), false, simd::overflowing_mul(big, big));

#undef D
}

template <typename T, int N>
void float_ops(const char* name)
{
    using B = typename T::basis_type;
    using V = simd::vec<T, N>;
    const int at {N - 1};
    const V big {lanes<T, N>(B {1}, std::numeric_limits<B>::max(), at)};
    const V one {lanes<T, N>(B {1}, B {1}, 0)};
    const V zero {lanes<T, N>(B {1}, B {0}, at)};
    const V nan {lanes<T, N>(B {1}, std::numeric_limits<B>::signaling_NaN(), at)};
    const T sbig {sn::opaque(T {std::numeric_limits<B>::max()})};
    char d[128];

#define D(op) (std::snprintf(d, sizeof(d), "%s N=%d %s", name, N, op), d)

    CASE(D("big + big"), true, big + big);
    CASE(D("-big - big"), true, (zero - big) - big);
    CASE(D("big * big"), true, big * big);
    CASE(D("one / zero"), true, one / zero);
    CASE(D("zero / zero"), true, zero / zero);
    CASE(D("nan + one"), true, nan + one);
    CASE(D("big + T"), true, big + sbig);
    CASE(D("T * big"), true, sbig * big);
    CASE(D("reduce +"), true, simd::reduce(lanes<T, N>(std::numeric_limits<B>::max(), std::numeric_limits<B>::max(), 0)));
    CASE(D("reduce *"), true, simd::reduce(lanes<T, N>(std::numeric_limits<B>::max(), std::numeric_limits<B>::max(), 0), std::multiplies<> {}));
    CASE(D("overflowing_mul"), false, simd::overflowing_mul(big, big));

#undef D
}

template <int N>
void all()
{
    int_ops<u8, N>("u8", false); int_ops<u16, N>("u16", false); int_ops<u32, N>("u32", false); int_ops<u64, N>("u64", false);
    int_ops<i8, N>("i8", true); int_ops<i16, N>("i16", true); int_ops<i32, N>("i32", true); int_ops<i64, N>("i64", true);
    int_ops<basic_u8<thrower>, N>("basic_u8<thrower>", false); int_ops<basic_u16<thrower>, N>("basic_u16<thrower>", false);
    int_ops<basic_u32<thrower>, N>("basic_u32<thrower>", false); int_ops<basic_u64<thrower>, N>("basic_u64<thrower>", false);
    int_ops<basic_i8<thrower>, N>("basic_i8<thrower>", true); int_ops<basic_i16<thrower>, N>("basic_i16<thrower>", true);
    int_ops<basic_i32<thrower>, N>("basic_i32<thrower>", true); int_ops<basic_i64<thrower>, N>("basic_i64<thrower>", true);

    always_throw<u32, u8, N>("u32"); always_throw<sat_u32, sat_u8, N>("sat_u32"); always_throw<strict_u32, strict_u8, N>("strict_u32");
    always_throw<basic_u32<quiet>, basic_u8<quiet>, N>("basic_u32<quiet>"); always_throw<basic_u64<thrower>, basic_u16<thrower>, N>("basic_u64<thrower>");
    always_throw<i32, i8, N>("i32"); always_throw<sat_i32, sat_i8, N>("sat_i32"); always_throw<strict_i32, strict_i8, N>("strict_i32");
    always_throw<basic_i32<quiet>, basic_i8<quiet>, N>("basic_i32<quiet>"); always_throw<sat_i64, sat_i16, N>("sat_i64");

    float_ops<f32, N>("f32"); float_ops<f64, N>("f64");
    float_ops<basic_f32<thrower>, N>("basic_f32<thrower>"); float_ops<basic_f64<thrower>, N>("basic_f64<thrower>");
}

int main()
{
    all<1>(); all<3>(); all<4>(); all<16>();
    std::printf("cases=%d bad=%d\n", g_cases, g_bad);
    return g_bad != 0 ? 1 : 0;
}
