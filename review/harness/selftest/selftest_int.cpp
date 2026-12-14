// Selftest for the integer oracle, observe, exit_probe, the constexpr probe and the recording
// handler. Prints one "CHECK <name>: ok|FAIL ..." line per check and exits 0 only if all pass.

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using so::exc;
using so::kind;
using so::op;
using so::outcome;
using so::policy;

static int failures {0};

static void report(const char* name, const bool ok, const std::string& detail = "")
{
    std::printf("CHECK %s: %s%s%s\n", name, ok ? "ok" : "FAIL", detail.empty() ? "" : " ", detail.c_str());
    if (!ok)
    {
        ++failures;
    }
}

constexpr so::int_type t_u8 {8, false};
constexpr so::int_type t_i8 {8, true};
constexpr so::int_type t_u32 {32, false};
constexpr so::int_type t_i32 {32, true};
constexpr so::int_type t_u128 {128, false};
constexpr so::int_type t_i128 {128, true};

// One hand-written expectation: form, value, flag, exception, kind.
struct known
{
    so::int_type t;
    policy p;
    op o;
    long long a;
    long long b;
    outcome form;
    long long value;
    bool flag;
    exc e;
    kind k;
};

// Known-correct answers written from CONTRACT.md tables, not from the oracle.
static const known table[] {
    {t_u8, policy::throw_exception, op::add, 200, 55, outcome::value, 255, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::add, 200, 56, outcome::throws, 0, false, exc::overflow_error, kind::overflow},
    {t_u8, policy::saturate, op::add, 200, 56, outcome::value, 255, false, exc::none, kind::overflow},
    {t_u8, policy::overflow_tuple, op::add, 200, 56, outcome::value_flag, 0, true, exc::none, kind::overflow},
    {t_u8, policy::overflow_tuple, op::add, 200, 55, outcome::value_flag, 255, false, exc::none, kind::none},
    {t_u8, policy::checked, op::add, 200, 56, outcome::nullopt, 0, false, exc::none, kind::overflow},
    {t_u8, policy::checked, op::add, 1, 2, outcome::engaged, 3, false, exc::none, kind::none},
    {t_u8, policy::strict, op::add, 200, 56, outcome::exits, 0, false, exc::none, kind::overflow},
    {t_u8, policy::handler, op::add, 200, 56, outcome::handler, 0, false, exc::none, kind::overflow},
    {t_u8, policy::throw_exception, op::sub, 3, 5, outcome::throws, 0, false, exc::underflow_error, kind::underflow},
    {t_u8, policy::saturate, op::sub, 3, 5, outcome::value, 0, false, exc::none, kind::underflow},
    {t_u8, policy::overflow_tuple, op::sub, 3, 5, outcome::value_flag, 254, true, exc::none, kind::underflow},
    {t_u8, policy::handler, op::sub, 3, 5, outcome::handler, 254, false, exc::none, kind::underflow},
    {t_u8, policy::throw_exception, op::mul, 15, 17, outcome::value, 255, false, exc::none, kind::none},
    {t_u8, policy::overflow_tuple, op::mul, 16, 16, outcome::value_flag, 0, true, exc::none, kind::overflow},
    {t_u8, policy::throw_exception, op::div, 7, 0, outcome::throws, 0, false, exc::domain_error, kind::divide_by_zero},
    {t_u8, policy::saturate, op::div, 7, 0, outcome::throws, 0, false, exc::domain_error, kind::divide_by_zero},
    {t_u8, policy::overflow_tuple, op::mod, 7, 0, outcome::throws, 0, false, exc::domain_error, kind::divide_by_zero},
    {t_u8, policy::checked, op::mod, 7, 0, outcome::nullopt, 0, false, exc::none, kind::divide_by_zero},
    {t_u8, policy::handler, op::div, 7, 0, outcome::handler, 7, false, exc::none, kind::divide_by_zero},
    {t_u8, policy::overflow_tuple, op::div, 7, 2, outcome::value_flag, 3, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::div, -128, -1, outcome::throws, 0, false, exc::overflow_error, kind::overflow},
    {t_i8, policy::saturate, op::div, -128, -1, outcome::value, 127, false, exc::none, kind::overflow},
    {t_i8, policy::overflow_tuple, op::div, -128, -1, outcome::value_flag, -128, true, exc::none, kind::overflow},
    {t_i8, policy::handler, op::div, -128, -1, outcome::handler, -128, false, exc::none, kind::overflow},
    {t_i8, policy::checked, op::div, -128, -1, outcome::nullopt, 0, false, exc::none, kind::overflow},
    {t_i8, policy::throw_exception, op::mod, -128, -1, outcome::throws, 0, false, exc::overflow_error, kind::overflow},
    {t_i8, policy::saturate, op::mod, -128, -1, outcome::value, 0, false, exc::none, kind::overflow},
    {t_i8, policy::overflow_tuple, op::mod, -128, -1, outcome::value_flag, 0, true, exc::none, kind::overflow},
    {t_i8, policy::handler, op::mod, -128, -1, outcome::handler, 0, false, exc::none, kind::overflow},
    {t_i8, policy::throw_exception, op::mod, -7, 2, outcome::value, -1, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::div, -7, 2, outcome::value, -3, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::neg, -128, 0, outcome::throws, 0, false, exc::domain_error, kind::overflow},
    {t_i8, policy::saturate, op::neg, -128, 0, outcome::value, 127, false, exc::none, kind::overflow},
    {t_i8, policy::handler, op::neg, -128, 0, outcome::handler, -128, false, exc::none, kind::overflow},
    {t_u8, policy::throw_exception, op::neg, 1, 0, outcome::ill_formed, 0, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::shl, 1, 6, outcome::value, 64, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::shl, 1, 7, outcome::throws, 0, false, exc::overflow_error, kind::overflow},
    {t_u8, policy::saturate, op::shl, 1, 7, outcome::value, 255, false, exc::none, kind::overflow},
    {t_u8, policy::overflow_tuple, op::shl, 1, 7, outcome::value_flag, 128, true, exc::none, kind::overflow},
    {t_u8, policy::handler, op::shl, 1, 7, outcome::handler, 128, false, exc::none, kind::overflow},
    {t_u8, policy::checked, op::shl, 0x80, 0, outcome::nullopt, 0, false, exc::none, kind::overflow},
    {t_u8, policy::throw_exception, op::shl, 0, 7, outcome::value, 0, false, exc::none, kind::none},
    {t_u8, policy::overflow_tuple, op::shl, 0, 8, outcome::value_flag, 0, true, exc::none, kind::overflow},
    {t_u8, policy::overflow_tuple, op::shl, 3, 9, outcome::value_flag, 0, true, exc::none, kind::overflow},
    {t_u8, policy::handler, op::shl, 3, 9, outcome::handler, 6, false, exc::none, kind::overflow},
    {t_u8, policy::throw_exception, op::shr, 200, 7, outcome::value, 1, false, exc::none, kind::none},
    {t_u8, policy::saturate, op::shr, 200, 8, outcome::value, 0, false, exc::none, kind::overflow},
    {t_u8, policy::overflow_tuple, op::shr, 200, 8, outcome::value_flag, 0, true, exc::none, kind::overflow},
    {t_u8, policy::handler, op::shr, 200, 8, outcome::handler, 200, false, exc::none, kind::overflow},
    {t_u8, policy::handler, op::shr, 200, 9, outcome::handler, 100, false, exc::none, kind::overflow},
    {t_i8, policy::throw_exception, op::add, -100, -100, outcome::throws, 0, false, exc::underflow_error,
     kind::underflow},
    {t_i8, policy::saturate, op::add, -100, -100, outcome::value, -128, false, exc::none, kind::underflow},
    {t_i8, policy::overflow_tuple, op::add, -100, -100, outcome::value_flag, 56, true, exc::none, kind::underflow},
    {t_i8, policy::handler, op::add, -100, -100, outcome::handler, 56, false, exc::none, kind::underflow},
    {t_i8, policy::saturate, op::mul, -128, -1, outcome::value, 127, false, exc::none, kind::overflow},
    {t_i8, policy::throw_exception, op::mul, -128, 1, outcome::value, -128, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::inc, 255, 0, outcome::throws, 0, false, exc::overflow_error, kind::overflow},
    {t_u8, policy::saturate, op::inc, 255, 0, outcome::value, 255, false, exc::none, kind::overflow},
    {t_u8, policy::handler, op::inc, 255, 0, outcome::handler, 0, false, exc::none, kind::overflow},
    {t_u8, policy::handler, op::dec, 0, 0, outcome::handler, 255, false, exc::none, kind::underflow},
    {t_u8, policy::throw_exception, op::dec, 0, 0, outcome::throws, 0, false, exc::underflow_error, kind::underflow},
    {t_i8, policy::handler, op::inc, 127, 0, outcome::handler, -128, false, exc::none, kind::overflow},
    {t_i8, policy::saturate, op::dec, -128, 0, outcome::value, -128, false, exc::none, kind::underflow},
    {t_u8, policy::checked, op::inc, 1, 0, outcome::ill_formed, 0, false, exc::none, kind::none},
    {t_u8, policy::widen, op::add, 255, 255, outcome::value, 510, false, exc::none, kind::none},
    {t_i8, policy::widen, op::mul, -128, -128, outcome::value, 16384, false, exc::none, kind::none},
    {t_u8, policy::widen, op::sub, 1, 2, outcome::ill_formed, 0, false, exc::none, kind::none},
    {t_u128, policy::widen, op::add, 1, 2, outcome::ill_formed, 0, false, exc::none, kind::none},
    {t_u8, policy::widen, op::shr, 1, 2, outcome::ill_formed, 0, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::abs_diff, 127, -128, outcome::throws, 0, false, exc::overflow_error,
     kind::overflow},
    {t_u8, policy::throw_exception, op::abs_diff, 3, 250, outcome::value, 247, false, exc::none, kind::none},
    {t_u32, policy::throw_exception, op::div_ceil, 10, 0, outcome::throws, 0, false, exc::domain_error,
     kind::divide_by_zero},
    {t_i32, policy::throw_exception, op::div_ceil, -7, 2, outcome::value, -3, false, exc::none, kind::none},
    {t_i32, policy::throw_exception, op::div_ceil, 7, 2, outcome::value, 4, false, exc::none, kind::none},
    {t_i32, policy::throw_exception, op::div_ceil, -7, -2, outcome::value, 4, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::next_multiple_of, 255, 2, outcome::throws, 0, false, exc::overflow_error,
     kind::overflow},
    {t_u8, policy::throw_exception, op::next_multiple_of, 9, 4, outcome::value, 12, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::gcd, -128, 0, outcome::throws, 0, false, exc::any, kind::overflow},
    {t_u32, policy::throw_exception, op::lcm, 65536, 65537, outcome::throws, 0, false, exc::any, kind::overflow},
    {t_i8, policy::throw_exception, op::lcm, -4, 6, outcome::value, 12, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::midpoint, 1, 4, outcome::value, 2, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::midpoint, 4, 1, outcome::value, 3, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::midpoint, -128, 127, outcome::value, -1, false, exc::none, kind::none},
    {t_i8, policy::throw_exception, op::midpoint, 127, -128, outcome::value, 0, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::isqrt, 255, 0, outcome::value, 15, false, exc::none, kind::none},
    {t_u8, policy::throw_exception, op::ipow, 2, 8, outcome::throws, 0, false, exc::overflow_error, kind::overflow},
    {t_u8, policy::throw_exception, op::ipow, 3, 5, outcome::value, 243, false, exc::none, kind::none},
};

static void check_known_table()
{
    auto bad {0};
    std::string first {};
    for (const auto& k : table)
    {
        const auto x {so::expect<big>(k.t, k.p, k.o, big {k.a}, big {k.b})};
        auto ok {x.form == k.form};
        if (ok && (k.form == outcome::value || k.form == outcome::value_flag || k.form == outcome::engaged ||
                   k.form == outcome::handler))
        {
            ok = x.value == big {k.value} && x.flag == k.flag;
        }
        if (ok && k.form == outcome::throws)
        {
            ok = x.exception == k.e;
        }
        if (ok && k.form != outcome::value && k.form != outcome::value_flag && k.form != outcome::engaged &&
            k.form != outcome::ill_formed)
        {
            ok = x.error == k.k;
        }
        if (ok && k.form == outcome::value_flag && k.flag)
        {
            ok = x.error == k.k;
        }
        if (!ok)
        {
            ++bad;
            if (first.empty())
            {
                first = std::string {so::to_string(k.o)} + " " + so::to_string(k.p) + " " + std::to_string(k.a) + "," +
                        std::to_string(k.b) + ": oracle says " + so::describe(x);
            }
        }
    }
    report("oracle-known-table", bad == 0,
           bad == 0 ? std::to_string(sizeof(table) / sizeof(table[0])) + " cases" : first);
}

// Wide-type frontiers, hand-derived (C.UINT.MUL.1, C.SINT.MUL.1).
static void check_wide_frontiers()
{
    const big m128 {(big {1} << 128) - 1};
    const big a {m128 / 3};
    const auto ok1 {so::expect<big>(t_u128, policy::throw_exception, op::mul, a, big {3}).form == outcome::value};
    const auto ok2 {so::expect<big>(t_u128, policy::throw_exception, op::mul, big {a + 1}, big {3}).form ==
                    outcome::throws};
    const big p63 {big {1} << 63};
    const big p64 {big {1} << 64};
    const auto x3 {so::expect<big>(t_i128, policy::throw_exception, op::mul, big {-p63}, p64)};
    const auto ok3 {x3.form == outcome::value && x3.value == -(big {1} << 127)};
    const auto x4 {so::expect<big>(t_i128, policy::throw_exception, op::mul, p63, p64)};
    const auto ok4 {x4.form == outcome::throws && x4.exception == exc::overflow_error};
    report("oracle-128-frontiers", ok1 && ok2 && ok3 && ok4);
}

// The int64 instantiation must agree with cpp_int over the full 8-bit space and a 16-bit grid.
static void check_z_instantiations()
{
    auto bad {0};
    const op ops[] {op::add, op::sub, op::mul, op::div, op::mod, op::shl, op::shr, op::neg, op::inc, op::dec};
    const policy pols[] {policy::throw_exception, policy::saturate, policy::overflow_tuple, policy::checked,
                         policy::strict,          policy::widen,    policy::handler};
    for (const auto t :
         {so::int_type {8, false}, so::int_type {8, true}, so::int_type {16, false}, so::int_type {16, true}})
    {
        const long long lo {t.is_signed ? -(1LL << (t.bits - 1)) : 0};
        const long long hi {t.is_signed ? (1LL << (t.bits - 1)) - 1 : (1LL << t.bits) - 1};
        const long long step {t.bits == 8 ? 1 : 257};
        for (const auto o : ops)
        {
            for (const auto p : pols)
            {
                for (auto a {lo}; a <= hi; a += step)
                {
                    for (auto b {lo}; b <= hi; b += (o == op::shl || o == op::shr) ? 1 : step)
                    {
                        const auto x {so::expect<std::int64_t>(t, p, o, a, b)};
                        const auto y {so::expect<big>(t, p, o, big {a}, big {b})};
                        if (x.form != y.form || big {x.value} != y.value || x.flag != y.flag ||
                            x.exception != y.exception || x.error != y.error || x.cls != y.cls)
                        {
                            ++bad;
                        }
                    }
                }
            }
        }
    }
    report("oracle-int64-vs-cpp_int", bad == 0, bad == 0 ? "" : std::to_string(bad) + " disagreements");
}

// A stand-in "safe add" that wraps silently. The oracle must flag it; the real u8 add must pass.
static u8 wrapping_safe_add(const u8 a, const u8 b)
{
    return u8 {static_cast<std::uint8_t>(static_cast<std::uint8_t>(a) + static_cast<std::uint8_t>(b))};
}

static void check_planted_add()
{
    auto flagged {0};
    auto real_bad {0};
    std::string first {};
    for (auto a {0}; a < 256; ++a)
    {
        for (auto b {0}; b < 256; ++b)
        {
            const auto x {so::expect<big>(t_u8, policy::throw_exception, op::add, big {a}, big {b})};
            const u8 ua {sn::opaque(static_cast<std::uint8_t>(a))};
            const u8 ub {sn::opaque(static_cast<std::uint8_t>(b))};
            const auto fake {so::check(x, so::observe([&] { return wrapping_safe_add(ua, ub); }))};
            const auto real {so::check(x, so::observe([&] { return ua + ub; }))};
            if (!fake.empty())
            {
                ++flagged;
                if (first.empty())
                {
                    first = fake;
                }
            }
            if (!real.empty())
            {
                ++real_bad;
            }
        }
    }
    // 200 + 100 must be among the flagged inputs; exactly the 32640 overflowing pairs are flagged.
    const auto x {so::expect<big>(t_u8, policy::throw_exception, op::add, big {200}, big {100})};
    const auto one {so::check(x, so::observe([] { return wrapping_safe_add(u8 {200}, u8 {100}); }))};
    report("oracle-flags-wrapping-add", flagged == 32640 && !one.empty(),
           std::to_string(flagged) + " flagged; e.g. " + one);
    report("oracle-passes-library-add", real_bad == 0, std::to_string(real_bad) + " mismatches");
}

static void check_observe()
{
    const u8 a {sn::opaque(std::uint8_t {255})};
    const auto ob {so::observe([&] { return a + u8 {1}; })};
    const auto ok {ob.form == so::seen::threw && ob.exc_type == "std::overflow_error" &&
                   ob.what == "Overflow detected in u8 addition"};
    report("observe-u8-255-plus-1", ok, so::describe(ob));
    const auto ob2 {so::observe([&] { return checked_add(a, u8 {1}); })};
    report("observe-checked-nullopt", ob2.form == so::seen::nullopt, so::describe(ob2));
    const auto ob3 {so::observe([&] { return overflowing_add(a, u8 {2}); })};
    report("observe-overflowing-pair", ob3.form == so::seen::value_flag && ob3.value == 1 && ob3.flag,
           so::describe(ob3));
}

// A broken probe that only checks well-formedness, so it misreads a throw as constant.
template <auto F>
concept bad_probe = requires { F(); };
#define SN_BAD_IS_CONSTANT(...) (bad_probe<[] { return (__VA_ARGS__); }>)

// Known answers for a probe: {constant, throwing} expressions.
#define SN_PROBE_KNOWN(P)                                                                                              \
    ((P(u8 {1} + u8 {1})) && !(P(u8 {255} + u8 {1})) && (P(sat_u8 {255} + sat_u8 {1})) &&                              \
     !(P(strict_u8 {255} + strict_u8 {1})) && !(P(u8 {1} / u8 {0})) && (P(checked_div(u8 {1}, u8 {0}))))

static void check_probe()
{
    static_assert(SN_IS_CONSTANT(u8 {1} + u8 {1}));
    static_assert(!SN_IS_CONSTANT(u8 {255} + u8 {1}));
    constexpr bool real {SN_PROBE_KNOWN(SN_IS_CONSTANT)};
    constexpr bool sfinae {SN_PROBE_KNOWN(SN_IS_CONSTANT_SFINAE)};
    constexpr bool planted {SN_PROBE_KNOWN(SN_BAD_IS_CONSTANT)};
    report("probe-u8-1-plus-1-is-constant", SN_IS_CONSTANT(u8 {1} + u8 {1}));
    report("probe-u8-255-plus-1-not-constant", !SN_IS_CONSTANT(u8 {255} + u8 {1}));
    report("probe-known-answers", real && sfinae);
    report("probe-rejects-planted-bad-probe", !planted && SN_BAD_IS_CONSTANT(u8 {255} + u8 {1}));
}

using rec_u8 = basic_u8<sn::recording_handler>;
using rec_i8 = basic_i8<sn::recording_handler>;

static void check_recording_handler()
{
    static_assert(!std::is_same_v<rec_u8, u8>);
    constexpr rec_u8 folded {rec_u8 {255} + rec_u8 {1}}; // the handler works in constant evaluation
    static_assert(static_cast<std::uint8_t>(folded) == 0);
    const rec_u8 a {sn::opaque(std::uint8_t {255})};
    const auto x {so::expect<big>(t_u8, policy::handler, op::add, big {255}, big {1})};
    const auto ob {so::observe_handler<std::uint8_t>([&] { return a + rec_u8 {1}; })};
    report("handler-records-overflow",
           ob.handler_calls == 1 && ob.handler_kind == kind::overflow && ob.handler_fallback == 0 &&
               so::check(x, ob).empty(),
           so::check(x, ob));
    report("handler-message", so::check_message(t_u8, op::add, x, ob).empty(), ob.handler_msg);
    const auto ob2 {so::observe_handler<std::uint8_t>([&] { return a - rec_u8 {1}; })};
    report("handler-not-called-on-success", ob2.handler_calls == 0 && ob2.value == 254);
    const rec_i8 m {sn::opaque(std::int8_t {-128})};
    const auto x3 {so::expect<big>(t_i8, policy::handler, op::neg, big {-128})};
    const auto ob3 {so::observe_handler<std::int8_t>([&] { return -m; })};
    report("handler-neg-min", so::check(x3, ob3).empty(), so::check(x3, ob3));
}

static void check_exit_probe()
{
    const auto r {sn::run_in_child(
        []
        {
            const strict_u8 a {sn::opaque(std::uint8_t {255})};
            const auto s {a + strict_u8 {1}};
            std::printf("after %d\n", static_cast<int>(static_cast<std::uint8_t>(s)));
        })};
    report("exit-probe-strict-exits", r.how == sn::child_end::exited && r.code == EXIT_FAILURE && r.out.empty(),
           r.describe());
    const auto r2 {sn::run_in_child(
        []
        {
            const strict_u8 a {sn::opaque(std::uint8_t {254})};
            const auto s {a + strict_u8 {1}};
            std::printf("%d\n", static_cast<int>(static_cast<std::uint8_t>(s)));
        })};
    report("exit-probe-strict-returns", r2.how == sn::child_end::returned && r2.out == "255\n", r2.describe());
    const auto r3 {sn::run_in_child(
        []
        {
            const u8 a {sn::opaque(std::uint8_t {255})};
            (void)(a + u8 {1});
        })};
    report("exit-probe-sees-throw", r3.how == sn::child_end::threw, r3.describe());
}

template <class B, std::size_t N>
constexpr bool has_all(const sn::edges::edge_set<B>& s, const long long (&want)[N])
{
    for (const auto w : want)
    {
        auto found {false};
        for (std::size_t i {0}; i < s.n; ++i)
        {
            found = found || static_cast<long long>(s.v[i]) == w;
        }
        if (!found)
        {
            return false;
        }
    }
    return true;
}

static void check_edges()
{
    constexpr auto e8 {sn::edges::int_edges<std::uint8_t>()};
    constexpr auto s8 {sn::edges::int_edges<std::int8_t>()};
    constexpr auto s64 {sn::edges::int_edges<std::int64_t>()};
    constexpr long long want_u8[] {0, 1, 2, 254, 255, 14, 15, 16, 127, 128, 129, 85, 86, 51, 52};
    constexpr long long want_i8[] {0, 1, -1, -2, 127, 126, -128, -127, 11, 12, -11, -12, 63, 64, -64, -65};
    constexpr long long want_i64[] {INT64_MIN,
                                    INT64_MIN + 1,
                                    INT64_MAX,
                                    INT64_MAX - 1,
                                    3037000499LL,
                                    -3037000499LL,
                                    3074457345618258602LL,
                                    3074457345618258603LL};
    static_assert(has_all(e8, want_u8) && has_all(s8, want_i8) && has_all(s64, want_i64));
    auto in_range {true};
    for (std::size_t i {0}; i < e8.n; ++i)
    {
        in_range = in_range && e8.v[i] <= 255;
    }
    const auto z {sn::edges::int_edges_z(128, true)};
    auto has_min {false};
    auto has_max {false};
    auto z_range {true};
    for (const auto& v : z)
    {
        has_min = has_min || v == -(big {1} << 127);
        has_max = has_max || v == (big {1} << 127) - 1;
        z_range = z_range && v >= -(big {1} << 127) && v < (big {1} << 127);
    }
    report("edge-values", in_range && has_min && has_max && z_range,
           std::to_string(e8.n) + " u8, " + std::to_string(s64.n) + " i64, " + std::to_string(z.size()) +
               " i128 values");
}

int main()
{
    check_edges();
    check_known_table();
    check_wide_frontiers();
    check_z_instantiations();
    check_planted_add();
    check_observe();
    check_probe();
    check_recording_handler();
    check_exit_probe();
    std::printf("SELFTEST-INT: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
