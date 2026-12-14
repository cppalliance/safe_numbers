// Exhaustive sweeps for u8, i8, u16, i16 against the int oracle (PLAN 6.2 item 7).
//
//   sweep full     every (a, b) through checked_*, overflowing_*, saturating_*, sat_ operators and
//                  compound assignment, recording-handler operators and compound assignment,
//                  widening_*; shifts with amounts 0..2N (plus a few large ones); unary ops
//   sweep throw    throwing types: 8-bit full space; 16-bit bands of +-256 around every error
//                  frontier plus 10^7 random pairs; operator, compound assignment (strong
//                  guarantee), message channel, and the generic op<P> functions
//   sweep strict   strict types in fork()ed children (single-threaded): error inputs must exit
//                  with EXIT_FAILURE, success inputs must return the exact value
//
// Prints one line per (type, family, op) and "SWEEP <mode>: ..."; exits 1 on any mismatch.
// The oracle runs with Z = std::int64_t, which the selftest cross-checks against cpp_int.

#include <boost/safe_numbers.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/recording_handler.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <sys/mman.h>
#include <thread>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::op;
using so::outcome;
using so::policy;
using Z = std::int64_t;

// ---------------------------------------------------------------- types and families

template <class B>
struct fam;
template <>
struct fam<std::uint8_t>
{
    using thr = u8;
    using sat = sat_u8;
    using str = strict_u8;
    using rec = basic_u8<sn::recording_handler>;
    static constexpr const char* name {"u8"};
};
template <>
struct fam<std::int8_t>
{
    using thr = i8;
    using sat = sat_i8;
    using str = strict_i8;
    using rec = basic_i8<sn::recording_handler>;
    static constexpr const char* name {"i8"};
};
template <>
struct fam<std::uint16_t>
{
    using thr = u16;
    using sat = sat_u16;
    using str = strict_u16;
    using rec = basic_u16<sn::recording_handler>;
    static constexpr const char* name {"u16"};
};
template <>
struct fam<std::int16_t>
{
    using thr = i16;
    using sat = sat_i16;
    using str = strict_i16;
    using rec = basic_i16<sn::recording_handler>;
    static constexpr const char* name {"i16"};
};

template <class B>
constexpr so::int_type tdesc {static_cast<int>(sizeof(B) * 8), std::is_signed_v<B>};

template <class B>
constexpr Z lo_of {std::is_signed_v<B> ? Z {std::numeric_limits<B>::min()} : Z {0}};
template <class B>
constexpr Z hi_of {Z {std::numeric_limits<B>::max()}};

template <class T>
Z val(const T x)
{
    return static_cast<Z>(static_cast<typename T::basis_type>(x));
}

template <class T>
T mk(const Z v)
{
    return T {static_cast<typename T::basis_type>(v)};
}

// ---------------------------------------------------------------- tallies

struct tally
{
    std::uint64_t cases {0};
    std::uint64_t bad {0};
    std::vector<std::string> ex {};
};

// Families of library entry points; one tally per (family, op) per thread.
enum fam_id
{
    checked_fn,
    overflowing_fn,
    saturating_fn,
    sat_op,
    sat_compound,
    sat_postfix,
    rec_op,
    rec_compound,
    rec_postfix,
    rec_msg,
    widening_fn,
    thr_op,
    thr_compound,
    thr_postfix,
    thr_msg,
    generic_checked,
    generic_saturate,
    generic_tuple,
    generic_throw_on_sat,
    generic_widen,
    strict_err,
    strict_ok,
    strict_fn_err,
    fam_count
};

static const char* fam_names[] {"checked_fn",
                                "overflowing_fn",
                                "saturating_fn",
                                "sat_op",
                                "sat_compound",
                                "sat_postfix",
                                "rec_op",
                                "rec_compound",
                                "rec_postfix",
                                "rec_msg",
                                "widening_fn",
                                "thr_op",
                                "thr_compound",
                                "thr_postfix",
                                "thr_msg",
                                "generic_checked",
                                "generic_saturate",
                                "generic_tuple",
                                "generic_throw_on_sat",
                                "generic_widen",
                                "strict_err",
                                "strict_ok",
                                "strict_fn_err"};

constexpr int op_count {18};

struct ctx
{
    const char* type {""};
    tally t[fam_count][op_count] {};

    tally& at(const fam_id f, const op o)
    {
        return t[f][static_cast<int>(o)];
    }
};

// Global results keyed by "type family op", filled by merge() after each worker ends.
static std::map<std::string, tally> g_tallies;
static std::mutex g_mutex;

static void merge(const ctx& c)
{
    std::lock_guard<std::mutex> lock {g_mutex};
    for (int f {0}; f < fam_count; ++f)
    {
        for (int o {0}; o < op_count; ++o)
        {
            const auto& t {c.t[f][o]};
            if (t.cases == 0)
            {
                continue;
            }
            auto& g {g_tallies[std::string {c.type} + " " + fam_names[f] + " " + so::to_string(static_cast<op>(o))]};
            g.cases += t.cases;
            g.bad += t.bad;
            for (const auto& e : t.ex)
            {
                if (g.ex.size() < 4)
                {
                    g.ex.push_back(e);
                }
            }
        }
    }
}

static std::string input(const Z a, const Z b, const bool unary)
{
    char buf[96];
    if (unary)
    {
        std::snprintf(buf, sizeof(buf), "a=%lld (0x%llx)", static_cast<long long>(a),
                      static_cast<unsigned long long>(a));
    }
    else
    {
        std::snprintf(buf, sizeof(buf), "a=%lld b=%lld (0x%llx, 0x%llx)", static_cast<long long>(a),
                      static_cast<long long>(b), static_cast<unsigned long long>(a),
                      static_cast<unsigned long long>(b));
    }
    return buf;
}

// Counts one case; what() builds the description only for a mismatch.
template <class What>
void record(tally& t, const bool ok, What&& what)
{
    ++t.cases;
    if (!ok)
    {
        ++t.bad;
        if (t.ex.size() < 4)
        {
            t.ex.push_back(what());
        }
    }
}

// Counts one case from a check result ("" means agreement).
static void note(tally& t, const std::string& err, const Z a, const Z b, const bool unary)
{
    record(t, err.empty(), [&] { return input(a, b, unary) + ": " + err; });
}

// ---------------------------------------------------------------- calling the library

template <op O, class T>
auto apply_op(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return a + b;
    }
    else if constexpr (O == op::sub)
    {
        return a - b;
    }
    else if constexpr (O == op::mul)
    {
        return a * b;
    }
    else if constexpr (O == op::div)
    {
        return a / b;
    }
    else if constexpr (O == op::mod)
    {
        return a % b;
    }
    else if constexpr (O == op::shl)
    {
        return a << b;
    }
    else if constexpr (O == op::shr)
    {
        return a >> b;
    }
    else if constexpr (O == op::neg)
    {
        return -a;
    }
    else if constexpr (O == op::inc)
    {
        auto y {a};
        return ++y;
    }
    else
    {
        auto y {a};
        return --y;
    }
}

template <op O, class T>
void apply_compound(T& y, const T b)
{
    if constexpr (O == op::add)
    {
        y += b;
    }
    else if constexpr (O == op::sub)
    {
        y -= b;
    }
    else if constexpr (O == op::mul)
    {
        y *= b;
    }
    else if constexpr (O == op::div)
    {
        y /= b;
    }
    else if constexpr (O == op::mod)
    {
        y %= b;
    }
    else if constexpr (O == op::shl)
    {
        y <<= b;
    }
    else if constexpr (O == op::shr)
    {
        y >>= b;
    }
    else if constexpr (O == op::inc)
    {
        y++;
    }
    else if constexpr (O == op::dec)
    {
        y--;
    }
}

template <op O, class T>
auto named_checked(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return checked_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return checked_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return checked_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return checked_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return checked_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return checked_shl(a, b);
    }
    else
    {
        return checked_shr(a, b);
    }
}

template <op O, class T>
auto named_overflowing(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return overflowing_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return overflowing_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return overflowing_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return overflowing_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return overflowing_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return overflowing_shl(a, b);
    }
    else
    {
        return overflowing_shr(a, b);
    }
}

template <op O, class T>
auto named_saturating(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return saturating_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return saturating_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return saturating_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return saturating_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return saturating_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return saturating_shl(a, b);
    }
    else
    {
        return saturating_shr(a, b);
    }
}

template <op O, class T>
auto named_strict(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return strict_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return strict_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return strict_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return strict_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return strict_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return strict_shl(a, b);
    }
    else
    {
        return strict_shr(a, b);
    }
}

// The generic op<P>(a, b) of C.POLICY.EQUIV.2.
template <op O, overflow_policy P, class T>
auto generic(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return add<P>(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return sub<P>(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return mul<P>(a, b);
    }
    else if constexpr (O == op::div)
    {
        return div<P>(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return mod<P>(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return shl<P>(a, b);
    }
    else
    {
        return shr<P>(a, b);
    }
}

// ---------------------------------------------------------------- comparing

enum class thrown
{
    none,
    overflow,
    underflow,
    domain,
    other
};

static so::exc exc_of(const thrown t)
{
    switch (t)
    {
        case thrown::overflow:
            return so::exc::overflow_error;
        case thrown::underflow:
            return so::exc::underflow_error;
        case thrown::domain:
            return so::exc::domain_error;
        default:
            return so::exc::none;
    }
}

static const char* name_of(const thrown t)
{
    switch (t)
    {
        case thrown::overflow:
            return "std::overflow_error";
        case thrown::underflow:
            return "std::underflow_error";
        case thrown::domain:
            return "std::domain_error";
        case thrown::other:
            return "another exception";
        default:
            return "nothing";
    }
}

// Calls f; returns the exception class it threw (and its what() through msg).
template <class F>
thrown guarded(F&& f, std::string* msg = nullptr)
{
    try
    {
        f();
        return thrown::none;
    }
    catch (const std::overflow_error& e)
    {
        if (msg)
        {
            *msg = e.what();
        }
        return thrown::overflow;
    }
    catch (const std::underflow_error& e)
    {
        if (msg)
        {
            *msg = e.what();
        }
        return thrown::underflow;
    }
    catch (const std::domain_error& e)
    {
        if (msg)
        {
            *msg = e.what();
        }
        return thrown::domain;
    }
    catch (const std::exception& e)
    {
        if (msg)
        {
            *msg = e.what();
        }
        return thrown::other;
    }
    catch (...)
    {
        return thrown::other;
    }
}

static bool throw_ok(const so::expectation<Z>& x, const thrown t)
{
    return x.form == outcome::throws ? exc_of(t) == x.exception : t == thrown::none;
}

static std::string bad_throw(const so::expectation<Z>& x, const thrown t)
{
    return "expected " + so::describe(x) + "; observed " +
           (t == thrown::none ? "a value" : std::string {"throw of "} + name_of(t));
}

// Result checks. Each returns "" on agreement.
template <class T>
std::string got(const so::expectation<Z>& x, const T& r)
{
    if (x.form == outcome::value && val(r) == x.value)
    {
        return "";
    }
    return "expected " + so::describe(x) + "; observed value " + std::to_string(val(r));
}

template <class T>
std::string got(const so::expectation<Z>& x, const std::pair<T, bool>& r)
{
    if (x.form == outcome::value_flag && val(r.first) == x.value && r.second == x.flag)
    {
        return "";
    }
    return "expected " + so::describe(x) + "; observed (" + std::to_string(val(r.first)) + ", " +
           (r.second ? "true" : "false") + ")";
}

template <class T>
std::string got(const so::expectation<Z>& x, const std::optional<T>& r)
{
    if ((x.form == outcome::nullopt && !r) || (x.form == outcome::engaged && r && val(*r) == x.value))
    {
        return "";
    }
    return "expected " + so::describe(x) + "; observed " +
           (r ? "engaged " + std::to_string(val(*r)) : std::string {"nullopt"});
}

static so::kind kind_from(const error_kind k)
{
    return k == error_kind::overflow         ? so::kind::overflow
           : k == error_kind::underflow      ? so::kind::underflow
           : k == error_kind::divide_by_zero ? so::kind::divide_by_zero
                                             : so::kind::none;
}

// Result of a recording-handler operation: result value, call count, kind, fallback.
template <class T>
std::string got_handler(const so::expectation<Z>& x, const T& r)
{
    using B = typename T::basis_type;
    const auto& rec {sn::record()};
    if (x.form == outcome::value && rec.calls == 0 && val(r) == x.value)
    {
        return "";
    }
    if (x.form == outcome::handler && rec.calls == 1 && kind_from(rec.last.kind) == x.error &&
        static_cast<Z>(sn::last_fallback<B>()) == x.value && val(r) == x.value)
    {
        return "";
    }
    return "expected " + so::describe(x) + "; observed value " + std::to_string(val(r)) + " after " +
           std::to_string(rec.calls) + " handler call(s)" +
           (rec.calls > 0 ? " (" + std::string {so::to_string(kind_from(rec.last.kind))} + ", " +
                                std::to_string(static_cast<Z>(sn::last_fallback<B>())) + ")"
                          : std::string {});
}

// ---------------------------------------------------------------- planted faults (selftest only)

// Built with -DSN_SWEEP_PLANT, every family's result is perturbed at one input that has no
// error (a = 3, b = 2), and every message at one error input of add (a = MAX, b = 1). The
// selftest requires the sweep to report exactly those mismatches.
#ifdef SN_SWEEP_PLANT
constexpr bool planted {true};
#else
constexpr bool planted {false};
#endif

inline bool plant_here(const Z a, const Z b)
{
    return planted && a == 3 && b == 2;
}

template <class T>
void perturb(T& r)
{
    r = mk<T>(val(r) ^ 1);
}

template <class T>
void perturb(std::pair<T, bool>& r)
{
    r.second = !r.second;
}

template <class T>
void perturb(std::optional<T>& r)
{
    if (r)
    {
        r.reset();
    }
    else
    {
        r = T {};
    }
}

inline void perturb_handler()
{
    ++sn::g_handler_record.calls;
}

// ---------------------------------------------------------------- per-input checks

// "" when the call agreed; otherwise a description. th is what the call threw, if anything.
template <class R>
std::string outcome_of(const so::expectation<Z>& x, const thrown th, const R& res)
{
    if (th == thrown::none && x.form != outcome::throws)
    {
        return got(x, res);
    }
    return throw_ok(x, th) ? std::string {} : bad_throw(x, th);
}

// Compound assignment: the stored value on success, the unchanged lhs after a throw (Q-08).
template <class T>
std::string compound_of(const so::expectation<Z>& x, const thrown th, const T& y, const Z a)
{
    if (th == thrown::none && x.form != outcome::throws)
    {
        return got(x, y);
    }
    if (throw_ok(x, th) && val(y) == a)
    {
        return {};
    }
    return bad_throw(x, th) + " (lhs now " + std::to_string(val(y)) + ")";
}

// Handler message channel (C.HANDLER.KIND.1; messages are DERIVED).
template <class B, op O>
void check_handler_msg(ctx& c, const so::expectation<Z>& x, const Z a, const Z b, const bool unary)
{
    if (x.form != outcome::handler || sn::record().calls != 1)
    {
        return;
    }
    auto m {so::expected_message(tdesc<B>, O, x.cls)};
    const char* got_msg {sn::record().last.msg != nullptr ? sn::record().last.msg : ""};
    if (planted && O == op::add && a == hi_of<B> && b == 1)
    {
        m += "!";
    }
    record(c.at(rec_msg, O), m == got_msg,
           [&] { return input(a, b, unary) + ": msg \"" + got_msg + "\", expected \"" + m + "\""; });
}

// Every family that does not throw on overflow, for one binary input.
template <class B, op O>
void check_full_binary(ctx& c, const Z a, const Z b)
{
    using T = typename fam<B>::thr;
    using S = typename fam<B>::sat;
    using H = typename fam<B>::rec;
    constexpr auto t {tdesc<B>};
    const auto r {so::exact(O, t, a, b)};
    {
        const auto x {so::respond(t, policy::checked, O, a, b, r)};
        auto res {named_checked<O>(mk<T>(a), mk<T>(b))};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(checked_fn, O), got(x, res), a, b, false);
    }
    {
        const auto x {so::respond(t, policy::overflow_tuple, O, a, b, r)};
        std::pair<T, bool> res {};
        const auto th {guarded([&] { res = named_overflowing<O>(mk<T>(a), mk<T>(b)); })};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(overflowing_fn, O), outcome_of(x, th, res), a, b, false);
    }
    {
        const auto x {so::respond(t, policy::saturate, O, a, b, r)};
        T res {};
        auto th {guarded([&] { res = named_saturating<O>(mk<T>(a), mk<T>(b)); })};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(saturating_fn, O), outcome_of(x, th, res), a, b, false);
        S sres {};
        th = guarded([&] { sres = apply_op<O>(mk<S>(a), mk<S>(b)); });
        if (plant_here(a, b))
        {
            perturb(sres);
        }
        note(c.at(sat_op, O), outcome_of(x, th, sres), a, b, false);
        auto y {mk<S>(a)};
        th = guarded([&] { apply_compound<O>(y, mk<S>(b)); });
        if (plant_here(a, b))
        {
            perturb(y);
        }
        note(c.at(sat_compound, O), compound_of(x, th, y, a), a, b, false);
    }
    {
        const auto x {so::respond(t, policy::handler, O, a, b, r)};
        sn::g_handler_record.calls = 0;
        const auto res {apply_op<O>(mk<H>(a), mk<H>(b))};
        if (plant_here(a, b))
        {
            perturb_handler();
        }
        note(c.at(rec_op, O), got_handler(x, res), a, b, false);
        check_handler_msg<B, O>(c, x, a, b, false);
        sn::g_handler_record.calls = 0;
        auto y {mk<H>(a)};
        apply_compound<O>(y, mk<H>(b));
        if (plant_here(a, b))
        {
            perturb(y);
        }
        note(c.at(rec_compound, O), got_handler(x, y), a, b, false);
    }
    if constexpr (O == op::add || O == op::mul)
    {
        const auto x {so::respond(t, policy::widen, O, a, b, r)};
        auto res {O == op::add ? widening_add(mk<T>(a), mk<T>(b)) : widening_mul(mk<T>(a), mk<T>(b))};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(widening_fn, O), got(x, res), a, b, false);
    }
}

// Unary ops on the sat_ and recording-handler types (C.UINT.INCDEC.1, C.SINT.NEG.1, C.SINT.INCDEC.1).
template <class B, op O>
void check_full_unary(ctx& c, const Z a)
{
    using S = typename fam<B>::sat;
    using H = typename fam<B>::rec;
    constexpr auto t {tdesc<B>};
    const auto r {so::exact(O, t, a, Z {0})};
    {
        const auto x {so::respond(t, policy::saturate, O, a, Z {0}, r)};
        auto res {apply_op<O>(mk<S>(a), S {})};
        if (plant_here(a, 2))
        {
            perturb(res);
        }
        note(c.at(sat_op, O), got(x, res), a, 0, true);
        if constexpr (O != op::neg)
        {
            auto y {mk<S>(a)};
            apply_compound<O>(y, S {});
            if (plant_here(a, 2))
            {
                perturb(y);
            }
            note(c.at(sat_postfix, O), got(x, y), a, 0, true);
        }
    }
    {
        const auto x {so::respond(t, policy::handler, O, a, Z {0}, r)};
        sn::g_handler_record.calls = 0;
        const auto res {apply_op<O>(mk<H>(a), H {})};
        if (plant_here(a, 2))
        {
            perturb_handler();
        }
        note(c.at(rec_op, O), got_handler(x, res), a, 0, true);
        check_handler_msg<B, O>(c, x, a, 0, true);
        if constexpr (O != op::neg)
        {
            sn::g_handler_record.calls = 0;
            auto y {mk<H>(a)};
            apply_compound<O>(y, H {});
            if (plant_here(a, 2))
            {
                perturb(y);
            }
            note(c.at(rec_postfix, O), got_handler(x, y), a, 0, true);
        }
    }
}

// The throwing type: operator, compound assignment or postfix form (strong guarantee), message.
template <class B, op O>
void check_throwing(ctx& c, const Z a, const Z b)
{
    using T = typename fam<B>::thr;
    constexpr auto t {tdesc<B>};
    constexpr auto unary {O == op::neg || O == op::inc || O == op::dec};
    const auto x {so::expect<Z>(t, policy::throw_exception, O, a, b)};
    T res {};
    std::string what {};
    const auto th {guarded([&] { res = apply_op<O>(mk<T>(a), mk<T>(b)); }, &what)};
    if (plant_here(a, b))
    {
        perturb(res);
    }
    note(c.at(thr_op, O), outcome_of(x, th, res), a, b, unary);
    if (th != thrown::none && x.form == outcome::throws)
    {
        auto m {so::expected_message(t, O, x.cls)};
        if (planted && O == op::add && a == hi_of<B> && b == 1)
        {
            m += "!";
        }
        record(c.at(thr_msg, O), m == what,
               [&] { return input(a, b, unary) + ": what() \"" + what + "\", expected \"" + m + "\""; });
    }
    if constexpr (O != op::neg)
    {
        auto y {mk<T>(a)};
        const auto th2 {guarded([&] { apply_compound<O>(y, mk<T>(b)); })};
        if (plant_here(a, b))
        {
            perturb(y);
        }
        note(c.at(unary ? thr_postfix : thr_compound, O), compound_of(x, th2, y, a), a, b, unary);
    }
}

// The generic op<P> functions, and the call-site policy on sat_ operands (C.POLICY.EQUIV.2).
template <class B, op O>
void check_generic(ctx& c, const Z a, const Z b)
{
    using T = typename fam<B>::thr;
    using S = typename fam<B>::sat;
    constexpr auto t {tdesc<B>};
    const auto r {so::exact(O, t, a, b)};
    {
        const auto x {so::respond(t, policy::checked, O, a, b, r)};
        auto res {generic<O, overflow_policy::checked>(mk<T>(a), mk<T>(b))};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(generic_checked, O), got(x, res), a, b, false);
    }
    {
        const auto x {so::respond(t, policy::saturate, O, a, b, r)};
        T res {};
        const auto th {guarded([&] { res = generic<O, overflow_policy::saturate>(mk<T>(a), mk<T>(b)); })};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(generic_saturate, O), outcome_of(x, th, res), a, b, false);
    }
    {
        const auto x {so::respond(t, policy::overflow_tuple, O, a, b, r)};
        std::pair<T, bool> res {};
        const auto th {guarded([&] { res = generic<O, overflow_policy::overflow_tuple>(mk<T>(a), mk<T>(b)); })};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(generic_tuple, O), outcome_of(x, th, res), a, b, false);
    }
    {
        const auto x {so::respond(t, policy::throw_exception, O, a, b, r)};
        S res {};
        const auto th {guarded([&] { res = generic<O, overflow_policy::throw_exception>(mk<S>(a), mk<S>(b)); })};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(generic_throw_on_sat, O), outcome_of(x, th, res), a, b, false);
    }
    if constexpr (O == op::add || O == op::mul)
    {
        const auto x {so::respond(t, policy::widen, O, a, b, r)};
        auto res {generic<O, overflow_policy::widen>(mk<T>(a), mk<T>(b))};
        if (plant_here(a, b))
        {
            perturb(res);
        }
        note(c.at(generic_widen, O), got(x, res), a, b, false);
    }
}

// ---------------------------------------------------------------- input sets

template <class B>
std::vector<Z> shift_amounts()
{
    constexpr auto n {static_cast<Z>(sizeof(B) * 8)};
    std::vector<Z> v {};
    for (Z s {0}; s <= 2 * n; ++s)
    {
        v.push_back(s);
    }
    for (const Z s : {Z {4 * n}, Z {127}, Z {128}, Z {255}, Z {256}, Z {4096}, Z {65535}})
    {
        if (s <= hi_of<B> && std::find(v.begin(), v.end(), s) == v.end())
        {
            v.push_back(s);
        }
    }
    return v;
}

// b ranges of width +-256 around every error frontier of O for a given a (clipped to the type).
template <class B, op O>
std::vector<std::pair<Z, Z>> bands(const Z a)
{
    const Z lo {lo_of<B>};
    const Z hi {hi_of<B>};
    std::vector<Z> centers {};
    if constexpr (O == op::add)
    {
        centers = {hi + 1 - a, lo - 1 - a};
    }
    else if constexpr (O == op::sub)
    {
        centers = {a - hi - 1, a - lo + 1};
    }
    else if constexpr (O == op::mul)
    {
        centers = {Z {0}};
        if (a != 0)
        {
            centers.push_back(hi / a);
            centers.push_back(lo / a);
        }
    }
    else
    {
        centers = {Z {0}}; // div, mod: b == 0 and b == -1
    }
    std::vector<std::pair<Z, Z>> out {};
    for (const auto c : centers)
    {
        const Z l {std::max(lo, c - 256)};
        const Z h {std::min(hi, c + 256)};
        if (l <= h)
        {
            out.emplace_back(l, h);
        }
    }
    return out;
}

// ---------------------------------------------------------------- threading

// SN_THREADS overrides the worker count (default: all cores).
static unsigned g_threads {std::getenv("SN_THREADS") != nullptr
                               ? static_cast<unsigned>(std::max(1, std::atoi(std::getenv("SN_THREADS"))))
                               : std::max(1U, std::thread::hardware_concurrency())};

// Runs body(ctx&, a) for every a in [lo, hi] on all cores, in chunks.
template <class Body>
void parallel_over(const char* type, const Z lo, const Z hi, Body body)
{
    std::atomic<Z> next {lo};
    constexpr Z chunk {64};
    std::vector<std::thread> pool {};
    for (unsigned i {0}; i < g_threads; ++i)
    {
        pool.emplace_back(
            [&]
            {
                ctx c {};
                c.type = type;
                for (;;)
                {
                    const Z start {next.fetch_add(chunk)};
                    if (start > hi)
                    {
                        break;
                    }
                    for (Z a {start}; a <= std::min(hi, start + chunk - 1); ++a)
                    {
                        body(c, a);
                    }
                }
                merge(c);
            });
    }
    for (auto& th : pool)
    {
        th.join();
    }
}

static double now()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---------------------------------------------------------------- modes

template <class B>
void full_type()
{
    const Z lo {lo_of<B>};
    const Z hi {hi_of<B>};
    const auto t0 {now()};
    parallel_over(fam<B>::name, lo, hi,
                  [&](ctx& c, const Z a)
                  {
                      for (Z b {lo}; b <= hi; ++b)
                      {
                          check_full_binary<B, op::add>(c, a, b);
                          check_full_binary<B, op::sub>(c, a, b);
                          check_full_binary<B, op::mul>(c, a, b);
                          check_full_binary<B, op::div>(c, a, b);
                          check_full_binary<B, op::mod>(c, a, b);
                      }
                      if constexpr (!std::is_signed_v<B>)
                      {
                          for (const auto s : shift_amounts<B>())
                          {
                              check_full_binary<B, op::shl>(c, a, s);
                              check_full_binary<B, op::shr>(c, a, s);
                          }
                      }
                      else
                      {
                          check_full_unary<B, op::neg>(c, a);
                      }
                      check_full_unary<B, op::inc>(c, a);
                      check_full_unary<B, op::dec>(c, a);
                  });
    std::printf("TIMING full %s: %.1f s on %u threads\n", fam<B>::name, now() - t0, g_threads);
}

template <class B>
void throw_type()
{
    const Z lo {lo_of<B>};
    const Z hi {hi_of<B>};
    const auto t0 {now()};
    constexpr bool small {sizeof(B) == 1};
    parallel_over(fam<B>::name, lo, hi,
                  [&](ctx& c, const Z a)
                  {
                      const auto each = [&](auto tag)
                      {
                          constexpr op O {decltype(tag)::value};
                          if constexpr (small)
                          {
                              for (Z b {lo}; b <= hi; ++b)
                              {
                                  check_throwing<B, O>(c, a, b);
                                  check_generic<B, O>(c, a, b);
                              }
                          }
                          else
                          {
                              for (const auto& [l, h] : bands<B, O>(a))
                              {
                                  for (Z b {l}; b <= h; ++b)
                                  {
                                      check_throwing<B, O>(c, a, b);
                                  }
                              }
                          }
                      };
                      each(std::integral_constant<op, op::add> {});
                      each(std::integral_constant<op, op::sub> {});
                      each(std::integral_constant<op, op::mul> {});
                      each(std::integral_constant<op, op::div> {});
                      each(std::integral_constant<op, op::mod> {});
                      if constexpr (!std::is_signed_v<B>)
                      {
                          for (const auto s : shift_amounts<B>())
                          {
                              check_throwing<B, op::shl>(c, a, s);
                              check_throwing<B, op::shr>(c, a, s);
                              check_generic<B, op::shl>(c, a, s);
                              check_generic<B, op::shr>(c, a, s);
                          }
                      }
                      else
                      {
                          check_throwing<B, op::neg>(c, a, 0);
                      }
                      check_throwing<B, op::inc>(c, a, 0);
                      check_throwing<B, op::dec>(c, a, 0);
                  });
    if constexpr (!small)
    {
        // 10^7 random pairs over all binary ops, seeded per thread (seed printed).
        constexpr std::uint64_t total {10000000};
        constexpr std::uint64_t seed {20261211};
        std::vector<std::thread> pool {};
        for (unsigned i {0}; i < g_threads; ++i)
        {
            pool.emplace_back(
                [&, i]
                {
                    ctx c {};
                    c.type = fam<B>::name;
                    std::mt19937_64 rng {seed + i};
                    std::uniform_int_distribution<Z> d {lo, hi};
                    for (std::uint64_t k {i}; k < total; k += g_threads)
                    {
                        const Z a {d(rng)};
                        const Z b {d(rng)};
                        switch (k % 5)
                        {
                            case 0:
                                check_throwing<B, op::add>(c, a, b);
                                check_generic<B, op::add>(c, a, b);
                                break;
                            case 1:
                                check_throwing<B, op::sub>(c, a, b);
                                check_generic<B, op::sub>(c, a, b);
                                break;
                            case 2:
                                check_throwing<B, op::mul>(c, a, b);
                                check_generic<B, op::mul>(c, a, b);
                                break;
                            case 3:
                                check_throwing<B, op::div>(c, a, b);
                                check_generic<B, op::div>(c, a, b);
                                break;
                            default:
                                check_throwing<B, op::mod>(c, a, b);
                                check_generic<B, op::mod>(c, a, b);
                                break;
                        }
                    }
                    merge(c);
                });
        }
        for (auto& th : pool)
        {
            th.join();
        }
        std::printf("RANDOM %s: %llu pairs, seed %llu\n", fam<B>::name, static_cast<unsigned long long>(total),
                    static_cast<unsigned long long>(seed));
    }
    std::printf("TIMING throw %s: %.1f s on %u threads\n", fam<B>::name, now() - t0, g_threads);
}

// ---------------------------------------------------------------- strict (fork, single thread)

// Shared progress counter so a batch child that exits early tells which input it was on.
static volatile std::int64_t* g_progress {nullptr};

template <class B, op O>
Z strict_value(const Z a, const Z b)
{
    using S = typename fam<B>::str;
    if constexpr (O == op::neg || O == op::inc || O == op::dec)
    {
        return val(apply_op<O>(mk<S>(a), S {}));
    }
    else
    {
        return val(apply_op<O>(mk<S>(a), mk<S>(b)));
    }
}

template <class B, op O>
void strict_op(tally& t_err, tally& t_ok, tally& t_fn, std::mt19937_64& rng)
{
    constexpr auto t {tdesc<B>};
    constexpr bool unary {O == op::neg || O == op::inc || O == op::dec};
    const Z lo {lo_of<B>};
    const Z hi {hi_of<B>};
    std::vector<std::pair<Z, Z>> errs {};
    std::vector<std::pair<Z, Z>> oks {};
    std::uniform_int_distribution<Z> d {lo, hi};
    // Candidate inputs: 8-bit full space, else frontier bands and random pairs.
    const auto consider = [&](const Z a, const Z b)
    {
        const auto x {so::expect<Z>(t, policy::strict, O, a, b)};
        if (O == op::add && plant_here(a, b))
        {
            errs.insert(errs.begin(), {a, b}); // planted: a success input filed as an error, always run
            return;
        }
        (x.form == outcome::exits ? errs : oks).emplace_back(a, b);
    };
    if constexpr (sizeof(B) == 1)
    {
        for (Z a {lo}; a <= hi; ++a)
        {
            for (Z b {lo}; b <= (unary ? lo : hi); ++b)
            {
                consider(a, b);
            }
        }
    }
    else
    {
        for (int k {0}; k < 200000; ++k)
        {
            consider(d(rng), unary ? Z {0} : d(rng));
        }
        for (const Z a : {lo, Z {lo + 1}, Z {-1}, Z {0}, Z {1}, Z {hi - 1}, hi})
        {
            if (a < lo)
            {
                continue;
            }
            if constexpr (unary)
            {
                consider(a, 0);
            }
            else if constexpr (O == op::shl || O == op::shr)
            {
                for (const auto s : shift_amounts<B>())
                {
                    consider(a, s);
                }
            }
            else
            {
                for (const auto& [l, h] : bands<B, O>(a))
                {
                    for (Z b {l}; b <= h; ++b)
                    {
                        consider(a, b);
                    }
                }
            }
        }
    }
    // Error inputs: one child each, capped at 300 per op (evenly spaced over the list).
    const std::size_t cap {300};
    const std::size_t step {std::max<std::size_t>(1, errs.size() / cap)};
    for (std::size_t i {0}; i < errs.size(); i += step)
    {
        const auto [a, b] {errs[i]};
        const auto r {sn::run_in_child(
            [a = a, b = b]
            {
                const auto v {strict_value<B, O>(a, b)};
                std::printf("returned %lld\n", static_cast<long long>(v));
            })};
        const auto ok {r.how == sn::child_end::exited && r.code == EXIT_FAILURE && r.out.empty()};
        record(t_err, ok,
               [&]
               {
                   return input(a, b, unary) + ": expected exit(EXIT_FAILURE) with no output; observed " +
                          r.describe() + (r.out.empty() ? "" : " output \"" + r.out.substr(0, 60) + "\"");
               });
        if constexpr (!unary)
        {
            // The named strict_* function as well (C.UINT.STRICT.1, C.SINT.STRICT.1).
            const auto r2 {sn::run_in_child(
                [a = a, b = b]
                {
                    using S = typename fam<B>::thr;
                    (void)named_strict<O>(mk<S>(a), mk<S>(b));
                })};
            record(
                t_fn, r2.how == sn::child_end::exited && r2.code == EXIT_FAILURE, [&]
                { return input(a, b, false) + ": strict fn expected exit(EXIT_FAILURE); observed " + r2.describe(); });
        }
    }
    // Success inputs: batched in one child that checks values and reports progress.
    std::vector<Z> expect_vals {};
    for (const auto& [a, b] : oks)
    {
        // planted: a wrong expected value for one success input of sub
        expect_vals.push_back(so::expect<Z>(t, policy::strict, O, a, b).value +
                              (O == op::sub && plant_here(a, b) ? 1 : 0));
    }
    *g_progress = -1;
    const auto r {sn::run_in_child(
        [&]
        {
            for (std::size_t i {0}; i < oks.size(); ++i)
            {
                *g_progress = static_cast<std::int64_t>(i);
                const auto v {strict_value<B, O>(oks[i].first, oks[i].second)};
                if (v != expect_vals[i])
                {
                    std::printf("%s: expected %lld, returned %lld\n", input(oks[i].first, oks[i].second, unary).c_str(),
                                static_cast<long long>(expect_vals[i]), static_cast<long long>(v));
                }
            }
        })};
    t_ok.cases += oks.size();
    if (r.how != sn::child_end::returned || !r.out.empty())
    {
        ++t_ok.bad;
        const auto at {*g_progress};
        std::string where {
            at >= 0 && static_cast<std::size_t>(at) < oks.size() ? input(oks[at].first, oks[at].second, unary) : "?"};
        t_ok.ex.push_back("batch child " + r.describe() + (r.how == sn::child_end::returned ? "" : " at " + where) +
                          (r.out.empty() ? "" : "; " + r.out.substr(0, 200)));
    }
}

template <class B>
void strict_type(std::mt19937_64& rng)
{
    const auto t0 {now()};
    auto c {std::make_unique<ctx>()};
    c->type = fam<B>::name;
    const auto run = [&](auto tag)
    {
        constexpr op O {decltype(tag)::value};
        strict_op<B, O>(c->at(strict_err, O), c->at(strict_ok, O), c->at(strict_fn_err, O), rng);
    };
    run(std::integral_constant<op, op::add> {});
    run(std::integral_constant<op, op::sub> {});
    run(std::integral_constant<op, op::mul> {});
    run(std::integral_constant<op, op::div> {});
    run(std::integral_constant<op, op::mod> {});
    if constexpr (!std::is_signed_v<B>)
    {
        run(std::integral_constant<op, op::shl> {});
        run(std::integral_constant<op, op::shr> {});
    }
    else
    {
        run(std::integral_constant<op, op::neg> {});
    }
    run(std::integral_constant<op, op::inc> {});
    run(std::integral_constant<op, op::dec> {});
    merge(*c);
    std::printf("TIMING strict %s: %.1f s (fork per error input, single thread)\n", fam<B>::name, now() - t0);
}

// ---------------------------------------------------------------- main

int main(int argc, char** argv)
{
    const std::string mode {argc > 1 ? argv[1] : "full"};
    const std::string only {argc > 2 ? argv[2] : ""};
    const auto want = [&](const char* n) { return only.empty() || only == n; };
    const auto t0 {now()};
    if (mode == "full")
    {
        if (want("u8"))
        {
            full_type<std::uint8_t>();
        }
        if (want("i8"))
        {
            full_type<std::int8_t>();
        }
        if (want("u16"))
        {
            full_type<std::uint16_t>();
        }
        if (want("i16"))
        {
            full_type<std::int16_t>();
        }
    }
    else if (mode == "throw")
    {
        if (want("u8"))
        {
            throw_type<std::uint8_t>();
        }
        if (want("i8"))
        {
            throw_type<std::int8_t>();
        }
        if (want("u16"))
        {
            throw_type<std::uint16_t>();
        }
        if (want("i16"))
        {
            throw_type<std::int16_t>();
        }
    }
    else if (mode == "strict")
    {
        g_progress = static_cast<volatile std::int64_t*>(
            mmap(nullptr, sizeof(std::int64_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0));
        std::mt19937_64 rng {20261211};
        if (want("u8"))
        {
            strict_type<std::uint8_t>(rng);
        }
        if (want("i8"))
        {
            strict_type<std::int8_t>(rng);
        }
        if (want("u16"))
        {
            strict_type<std::uint16_t>(rng);
        }
        if (want("i16"))
        {
            strict_type<std::int16_t>(rng);
        }
    }
    else
    {
        std::printf("usage: sweep full|throw|strict [u8|i8|u16|i16]\n");
        return 2;
    }
    std::uint64_t cases {0};
    std::uint64_t bad {0};
    for (const auto& [k, t] : g_tallies)
    {
        cases += t.cases;
        bad += t.bad;
        std::printf("%-28s %12llu cases %10llu mismatches\n", k.c_str(), static_cast<unsigned long long>(t.cases),
                    static_cast<unsigned long long>(t.bad));
        for (const auto& e : t.ex)
        {
            std::printf("    MISMATCH %s: %s\n", k.c_str(), e.c_str());
        }
    }
    std::printf("SWEEP %s: %llu cases, %llu mismatches, %.1f s\n", mode.c_str(), static_cast<unsigned long long>(cases),
                static_cast<unsigned long long>(bad), now() - t0);
    return bad == 0 ? 0 : 1;
}
