// L07-F2 H2/H3: noexcept clauses of the float forms, handlers with per-type noexcept,
// numeric_limits<bounded_float> members on domains that exclude 0.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

// noexcept depends on the basis type: noexcept for float, throwing for double
struct per_type_handler
{
    constexpr auto on_error(error_kind, const float v, const char*) const noexcept -> float { return v; }
    auto on_error(error_kind, const double, const char* msg) const -> double { throw std::runtime_error {msg}; }
};

// templated, noexcept only for 4-byte basis
struct tmpl_handler
{
    template <class U>
    auto on_error(error_kind, const U v, const char* msg) const noexcept(sizeof(U) == 4) -> U
    {
        if (sizeof(U) == 8)
        {
            throw std::runtime_error {msg};
        }
        return v;
    }
};

struct nothrow_handler
{
    template <class U>
    constexpr auto on_error(error_kind, const U, const char*) const noexcept -> U { return U {42}; }
};

template <class X>
constexpr bool nx_all {noexcept(X {} + X {}) && noexcept(X {} - X {}) && noexcept(X {} * X {}) && noexcept(X {} / X {})};
template <class X>
constexpr bool nx_none {!noexcept(X {} + X {}) && !noexcept(X {} - X {}) && !noexcept(X {} * X {}) && !noexcept(X {} / X {})};

static_assert(nx_none<f32> && nx_none<f64>);
static_assert(nx_all<sat_f32> && nx_all<sat_f64>);
static_assert(nx_all<basic_f32<sn::recording_handler>> && nx_all<basic_f64<sn::recording_handler>>);
static_assert(nx_none<basic_f32<sn::recording_throw_handler>> && nx_none<basic_f64<sn::recording_throw_handler>>);
static_assert(nx_all<basic_f32<per_type_handler>> && nx_none<basic_f64<per_type_handler>>);
static_assert(nx_all<basic_f32<tmpl_handler>> && nx_none<basic_f64<tmpl_handler>>);
static_assert(nx_all<basic_f32<nothrow_handler>> && nx_all<basic_f64<nothrow_handler>>);

template <class X>
constexpr bool nx_ovf {noexcept(overflowing_add(X {}, X {})) && noexcept(overflowing_sub(X {}, X {})) &&
                       noexcept(overflowing_mul(X {}, X {})) && noexcept(overflowing_div(X {}, X {}))};
static_assert(nx_ovf<f32> && nx_ovf<f64> && nx_ovf<sat_f32> && nx_ovf<sat_f64>);
static_assert(nx_ovf<basic_f32<sn::recording_throw_handler>> && nx_ovf<basic_f64<per_type_handler>>);

template <class X>
constexpr bool nx_cmp {noexcept(X {} == X {}) && noexcept(X {} != X {}) && noexcept(X {} < X {}) && noexcept(X {} <= X {}) &&
                       noexcept(X {} > X {}) && noexcept(X {} >= X {}) && noexcept(X {} <=> X {})};
static_assert(nx_cmp<f32> && nx_cmp<f64> && nx_cmp<sat_f32> && nx_cmp<sat_f64>);
static_assert(nx_cmp<basic_f32<sn::recording_throw_handler>> && nx_cmp<basic_f64<per_type_handler>>);

template <class X>
constexpr bool nx_pred {noexcept(isnan(X {})) && noexcept(isinf(X {})) && noexcept(isfinite(X {})) && noexcept(isnormal(X {})) &&
                        noexcept(signbit(X {})) && noexcept(fpclassify(X {})) && noexcept(isgreater(X {}, X {})) &&
                        noexcept(isgreaterequal(X {}, X {})) && noexcept(isless(X {}, X {})) &&
                        noexcept(islessequal(X {}, X {})) && noexcept(islessgreater(X {}, X {})) &&
                        noexcept(isunordered(X {}, X {}))};
static_assert(nx_pred<f32> && nx_pred<f64> && nx_pred<sat_f32> && nx_pred<sat_f64>);
static_assert(nx_pred<basic_f32<sn::recording_throw_handler>> && nx_pred<basic_f64<per_type_handler>>);

// value wrappers and integer-returning functions may throw: must not be noexcept
template <class X>
constexpr bool nx_cm_none {!noexcept(sqrt(X {})) && !noexcept(fmax(X {}, X {})) && !noexcept(fma(X {}, X {}, X {})) &&
                           !noexcept(ldexp(X {}, 1)) && !noexcept(lround(X {})) && !noexcept(ilogb(X {})) &&
                           !noexcept(fabs(X {})) && !noexcept(copysign(X {}, X {}))};
static_assert(nx_cm_none<f32> && nx_cm_none<f64> && nx_cm_none<sat_f32> && nx_cm_none<sat_f64>);
static_assert(nx_cm_none<basic_f32<nothrow_handler>>);

// construction and conversion
static_assert(noexcept(f32 {1.0f}) && noexcept(static_cast<float>(f32 {})) && noexcept(f64 {}) && noexcept(sat_f64 {1.0}));

static int g_bad {};

template <class L, class... A>
void expect_no_throw(const char* what, L&& f)
{
    try
    {
        f();
    }
    catch (const std::exception& e)
    {
        ++g_bad;
        std::printf("VIOLATION: %s threw %s\n", what, e.what());
    }
    catch (...)
    {
        ++g_bad;
        std::printf("VIOLATION: %s threw\n", what);
    }
}

template <class B>
void limits_case(const char* name)
{
    using L = std::numeric_limits<B>;
    using U = boost::safe_numbers::detail::underlying_type_t<B>;
    const auto raw {[](const B v) { return static_cast<U>(v); }};
    U mn {};
    U mx {};
    expect_no_throw(name, [&] { mn = raw(L::min()); });
    expect_no_throw(name, [&] { mx = raw(L::max()); });
    const auto same {[&](const char* what, auto&& g) {
        expect_no_throw(what, [&] {
            const U v {raw(g())};
            if (std::memcmp(&v, &mn, sizeof(U)) != 0)
            {
                ++g_bad;
                std::printf("VIOLATION: numeric_limits<%s>::%s is %a, min() is %a\n", name, what, static_cast<double>(v),
                            static_cast<double>(mn));
            }
        });
    }};
    same("lowest", [] { return L::lowest(); });
    same("epsilon", [] { return L::epsilon(); });
    same("round_error", [] { return L::round_error(); });
    same("infinity", [] { return L::infinity(); });
    same("quiet_NaN", [] { return L::quiet_NaN(); });
    same("signaling_NaN", [] { return L::signaling_NaN(); });
    same("denorm_min", [] { return L::denorm_min(); });
    if (!(mn < mx))
    {
        ++g_bad;
        std::printf("VIOLATION: numeric_limits<%s> min >= max\n", name);
    }
    // constant evaluation of each member
    [[maybe_unused]] constexpr B c1 {L::min()};
    [[maybe_unused]] constexpr B c2 {L::max()};
    [[maybe_unused]] constexpr B c3 {L::lowest()};
    [[maybe_unused]] constexpr B c4 {L::epsilon()};
    [[maybe_unused]] constexpr B c5 {L::round_error()};
    [[maybe_unused]] constexpr B c6 {L::infinity()};
    [[maybe_unused]] constexpr B c7 {L::quiet_NaN()};
    [[maybe_unused]] constexpr B c8 {L::signaling_NaN()};
    [[maybe_unused]] constexpr B c9 {L::denorm_min()};
    static_assert(!L::is_integer && !L::is_exact && !L::has_infinity && !L::has_quiet_NaN && !L::has_signaling_NaN &&
                  !L::is_iec559 && !L::is_modulo && L::is_bounded && L::is_specialized);
}

int main()
{
    limits_case<bounded_float<1.0f, 2.0f>>("bounded_float<1.0f, 2.0f>");
    limits_case<bounded_float<-2.0f, -1.0f>>("bounded_float<-2.0f, -1.0f>");
    limits_case<bounded_float<100.0, 1e300>>("bounded_float<100.0, 1e300>");
    limits_case<bounded_float<-1e300, -100.0>>("bounded_float<-1e300, -100.0>");
    limits_case<bounded_float<-0.0, 1.0>>("bounded_float<-0.0, 1.0>");
    limits_case<bounded_float<0.0f, std::numeric_limits<float>::infinity()>>("bounded_float<0.0f, inf>");
    limits_case<bounded_float<-std::numeric_limits<double>::infinity(), -1.0>>("bounded_float<-inf, -1.0>");
    limits_case<bounded_float<std::numeric_limits<float>::lowest(), std::numeric_limits<float>::max()>>("bounded_float<lowest, max>");
    limits_case<bounded_float<1e-45f, 1e-44f>>("bounded_float<1e-45f, 1e-44f>");

    // handlers with per-type noexcept: the double forms must throw the handler's exception, not terminate
    {
        using h64 = basic_f64<per_type_handler>;
        using t64 = basic_f64<tmpl_handler>;
        const auto mx {sn::opaque(std::numeric_limits<double>::max())};
        const auto z {sn::opaque(0.0)};
        int caught {};
        try { (void)(h64 {mx} + h64 {mx}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(h64 {mx} * h64 {mx}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(h64 {-mx} - h64 {mx}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(h64 {mx} / h64 {z}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(t64 {mx} + t64 {mx}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(t64 {mx} * t64 {mx}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(t64 {-mx} - t64 {mx}); } catch (const std::runtime_error&) { ++caught; }
        try { (void)(t64 {z} / t64 {z}); } catch (const std::runtime_error&) { ++caught; }
        if (caught != 8)
        {
            ++g_bad;
            std::printf("VIOLATION: per-type handler caught %d of 8\n", caught);
        }
        using h32 = basic_f32<per_type_handler>;
        const auto fm {sn::opaque(std::numeric_limits<float>::max())};
        const auto r {h32 {fm} + h32 {fm}};
        if (!(static_cast<float>(r) > fm))
        {
            ++g_bad;
            std::printf("VIOLATION: per-type handler f32 result\n");
        }
        using n64 = basic_f64<nothrow_handler>;
        if (static_cast<double>(n64 {mx} * n64 {mx}) != 42.0 || static_cast<double>(n64 {z} / n64 {z}) != 42.0 ||
            static_cast<double>(n64 {1.0} / n64 {z}) != 42.0 || static_cast<double>(n64 {2.0} * n64 {3.0}) != 6.0)
        {
            ++g_bad;
            std::printf("VIOLATION: value handler result\n");
        }
    }
    std::printf("nx: bad=%d\n", g_bad);
    return g_bad != 0 ? 1 : 0;
}
