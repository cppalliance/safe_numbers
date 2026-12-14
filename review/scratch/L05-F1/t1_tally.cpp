// L05-F1 H1..H4: policy matrix on handler, strict and sat operands, all ten integer types.
// Independent expectation from cpp_int (no harness expect()).

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include "oracle/exit_probe.hpp"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <map>
static std::map<std::string, long long> g_tally {};

namespace bsn = boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

struct hstate
{
    int calls {0};
    bsn::error_kind kind {};
    big fallback {};
    const char* msg {nullptr};
};

static hstate g {};

static void reset_g()
{
    g.calls = 0;
    g.fallback = 0;
    g.msg = nullptr;
}

template <class T>
static void note(const bsn::error_kind k, const T v, const char* m)
{
    ++g.calls;
    g.kind = k;
    g.fallback = so::to_z(v);
    g.msg = m;
}

struct rec_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind k, const T v, const char* m) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            note(k, v, m);
        }
        return v;
    }
};

struct const_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind k, const T v, const char* m) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            note(k, v, m);
        }
        return T {42};
    }
};

struct h_exc
{
};

struct throw_h
{
    template <class T>
    auto on_error(const bsn::error_kind k, const T v, const char* m) const -> T
    {
        note(k, v, m);
        throw h_exc {};
    }
};

template <class B>
struct fam;

#define FAM(B, A, N)                                  \
    template <>                                       \
    struct fam<B>                                     \
    {                                                 \
        template <class H>                            \
        using basic = bsn::A<H>;                      \
        static constexpr const char* name {N};        \
    };

FAM(std::int8_t, basic_i8, "i8")
FAM(std::int16_t, basic_i16, "i16")
FAM(std::int32_t, basic_i32, "i32")
FAM(std::int64_t, basic_i64, "i64")
FAM(boost::int128::int128, basic_i128, "i128")
FAM(std::uint8_t, basic_u8, "u8")
FAM(std::uint16_t, basic_u16, "u16")
FAM(std::uint32_t, basic_u32, "u32")
FAM(std::uint64_t, basic_u64, "u64")
FAM(boost::int128::uint128, basic_u128, "u128")

enum class opk
{
    add,
    sub,
    mul,
    div,
    mod
};

static const char* opname(const opk o)
{
    switch (o)
    {
        case opk::add: return "add";
        case opk::sub: return "sub";
        case opk::mul: return "mul";
        case opk::div: return "div";
        default: return "mod";
    }
}

enum class ek
{
    none,
    overflow,
    underflow,
    div0
};

struct expd
{
    ek e {ek::none};
    big value {};    // exact result when e == none
    big fallback {}; // handler fallback when e != none
    big wrapped {};  // overflow_tuple value on overflow or underflow
    big sat {};      // saturate value on overflow or underflow
};

static big wrap_to(const big& r, const int bits, const bool sgn)
{
    const big m {big {1} << bits};
    big v {r % m};
    if (v < 0)
    {
        v += m;
    }
    if (sgn && v >= (big {1} << (bits - 1)))
    {
        v -= m;
    }
    return v;
}

static expd expect(const opk o, const int bits, const bool sgn, const big& a, const big& b)
{
    const big mx {sgn ? (big {1} << (bits - 1)) - 1 : (big {1} << bits) - 1};
    const big mn {sgn ? -(big {1} << (bits - 1)) : big {0}};
    expd x {};
    if (o == opk::div || o == opk::mod)
    {
        if (b == 0)
        {
            x.e = ek::div0;
            x.fallback = a;
            return x;
        }
        if (sgn && a == mn && b == -1)
        {
            x.e = ek::overflow;
            x.fallback = (o == opk::div) ? mn : big {0};
            x.wrapped = x.fallback;
            x.sat = (o == opk::div) ? mx : big {0};
            return x;
        }
        x.value = (o == opk::div) ? big {a / b} : big {a % b};
        return x;
    }
    const big r {o == opk::add ? big {a + b} : (o == opk::sub ? big {a - b} : big {a * b})};
    if (r > mx)
    {
        x.e = ek::overflow;
        x.sat = mx;
    }
    else if (r < mn)
    {
        x.e = ek::underflow;
        x.sat = mn;
    }
    else
    {
        x.value = r;
        return x;
    }
    x.fallback = wrap_to(r, bits, sgn);
    x.wrapped = x.fallback;
    return x;
}

static long long n_cases {0};
static long long n_bad {0};

static std::string zs(const big& z)
{
    return z.str();
}

static void bad(const char* tname, const char* form, const opk o, const big& a, const big& b, const std::string& what)
{
    ++n_bad;
    ++g_tally[std::string {tname} + " " + form + " " + opname(o)];
    if (n_bad <= 60)
    {
        std::printf("VIOLATION: %s %s %s a=%s b=%s : %s\n", tname, form, opname(o), zs(a).c_str(), zs(b).c_str(), what.c_str());
    }
}

template <class T>
static T do_op(const opk o, const T a, const T b)
{
    switch (o)
    {
        case opk::add: return a + b;
        case opk::sub: return a - b;
        case opk::mul: return a * b;
        case opk::div: return a / b;
        default: return a % b;
    }
}

template <class T>
static void do_cop(const opk o, T& a, const T b)
{
    switch (o)
    {
        case opk::add: a += b; break;
        case opk::sub: a -= b; break;
        case opk::mul: a *= b; break;
        case opk::div: a /= b; break;
        default: a %= b; break;
    }
}

template <bsn::overflow_policy P, class T>
static auto do_gen(const opk o, const T a, const T b)
{
    switch (o)
    {
        case opk::add: return bsn::add<P>(a, b);
        case opk::sub: return bsn::sub<P>(a, b);
        case opk::mul: return bsn::mul<P>(a, b);
        case opk::div: return bsn::div<P>(a, b);
        default: return bsn::mod<P>(a, b);
    }
}

template <class T>
static T do_sat(const opk o, const T a, const T b)
{
    switch (o)
    {
        case opk::add: return bsn::saturating_add(a, b);
        case opk::sub: return bsn::saturating_sub(a, b);
        case opk::mul: return bsn::saturating_mul(a, b);
        case opk::div: return bsn::saturating_div(a, b);
        default: return bsn::saturating_mod(a, b);
    }
}

template <class T>
static std::pair<T, bool> do_ovf(const opk o, const T a, const T b)
{
    switch (o)
    {
        case opk::add: return bsn::overflowing_add(a, b);
        case opk::sub: return bsn::overflowing_sub(a, b);
        case opk::mul: return bsn::overflowing_mul(a, b);
        case opk::div: return bsn::overflowing_div(a, b);
        default: return bsn::overflowing_mod(a, b);
    }
}

template <class T>
static std::optional<T> do_chk(const opk o, const T a, const T b)
{
    switch (o)
    {
        case opk::add: return bsn::checked_add(a, b);
        case opk::sub: return bsn::checked_sub(a, b);
        case opk::mul: return bsn::checked_mul(a, b);
        case opk::div: return bsn::checked_div(a, b);
        default: return bsn::checked_mod(a, b);
    }
}

template <class T>
static T do_strict(const opk o, const T a, const T b)
{
    switch (o)
    {
        case opk::add: return bsn::strict_add(a, b);
        case opk::sub: return bsn::strict_sub(a, b);
        case opk::mul: return bsn::strict_mul(a, b);
        case opk::div: return bsn::strict_div(a, b);
        default: return bsn::strict_mod(a, b);
    }
}

// Outcome of a callable returning a safe value: value or exception class.
struct outc
{
    int exc {0}; // 0 none, 1 overflow_error, 2 underflow_error, 3 domain_error, 4 h_exc, 5 other
    big v {};
};

template <class F>
static outc run(F&& f)
{
    outc r {};
    try
    {
        r.v = so::to_z(f());
    }
    catch (const std::overflow_error&)
    {
        r.exc = 1;
    }
    catch (const std::underflow_error&)
    {
        r.exc = 2;
    }
    catch (const std::domain_error&)
    {
        r.exc = 3;
    }
    catch (const h_exc&)
    {
        r.exc = 4;
    }
    catch (...)
    {
        r.exc = 5;
    }
    return r;
}

static int throw_exc_of(const expd& x)
{
    switch (x.e)
    {
        case ek::overflow: return 1;
        case ek::underflow: return 2;
        case ek::div0: return 3;
        default: return 0;
    }
}

static bsn::error_kind kind_of(const ek e)
{
    switch (e)
    {
        case ek::overflow: return bsn::error_kind::overflow;
        case ek::underflow: return bsn::error_kind::underflow;
        default: return bsn::error_kind::divide_by_zero;
    }
}

// Checks every named and generic function on operands of type T (any policy form):
// the result must follow the function name, and no handler call may happen.
template <class T>
static void check_named(const char* tname, const char* form, const opk o, const big& a, const big& b, const expd& x)
{
    const T ta {sn::opaque(so::from_z<T>(a))};
    const T tb {sn::opaque(so::from_z<T>(b))};
    const std::string f {form};

    // saturating_*
    {
        reset_g();
        const auto r {run([&] { return do_sat(o, ta, tb); })};
        ++n_cases;
        if (x.e == ek::none && !(r.exc == 0 && r.v == x.value))
        {
            bad(tname, (f + "/saturating").c_str(), o, a, b, "wrong value " + zs(r.v) + " exc " + std::to_string(r.exc));
        }
        else if (x.e == ek::div0 && r.exc != 3)
        {
            bad(tname, (f + "/saturating").c_str(), o, a, b, "no domain_error, exc " + std::to_string(r.exc) + " v " + zs(r.v));
        }
        else if ((x.e == ek::overflow || x.e == ek::underflow) && !(r.exc == 0 && r.v == x.sat))
        {
            bad(tname, (f + "/saturating").c_str(), o, a, b, "wrong clamp " + zs(r.v) + " exc " + std::to_string(r.exc));
        }
        if (g.calls != 0)
        {
            bad(tname, (f + "/saturating").c_str(), o, a, b, "handler called");
        }
    }
    // add<saturate>
    {
        reset_g();
        const auto r {run([&] { return do_gen<bsn::overflow_policy::saturate>(o, ta, tb); })};
        ++n_cases;
        const bool ok {x.e == ek::none ? (r.exc == 0 && r.v == x.value) : (x.e == ek::div0 ? r.exc == 3 : (r.exc == 0 && r.v == x.sat))};
        if (!ok || g.calls != 0)
        {
            bad(tname, (f + "/op<saturate>").c_str(), o, a, b, "got " + zs(r.v) + " exc " + std::to_string(r.exc));
        }
    }
    // overflowing_*
    {
        reset_g();
        auto flag {false};
        const auto r {run([&] { const auto p {do_ovf(o, ta, tb)}; flag = p.second; return p.first; })};
        ++n_cases;
        bool ok {};
        if (x.e == ek::none)
        {
            ok = r.exc == 0 && r.v == x.value && !flag;
        }
        else if (x.e == ek::div0)
        {
            ok = r.exc == 3;
        }
        else
        {
            ok = r.exc == 0 && r.v == x.wrapped && flag;
        }
        if (!ok || g.calls != 0)
        {
            bad(tname, (f + "/overflowing").c_str(), o, a, b, "got " + zs(r.v) + " flag " + std::to_string(flag) + " exc " + std::to_string(r.exc));
        }
    }
    // op<overflow_tuple>
    {
        reset_g();
        auto flag {false};
        const auto r {run([&] { const auto p {do_gen<bsn::overflow_policy::overflow_tuple>(o, ta, tb)}; flag = p.second; return p.first; })};
        ++n_cases;
        bool ok {};
        if (x.e == ek::none)
        {
            ok = r.exc == 0 && r.v == x.value && !flag;
        }
        else if (x.e == ek::div0)
        {
            ok = r.exc == 3;
        }
        else
        {
            ok = r.exc == 0 && r.v == x.wrapped && flag;
        }
        if (!ok || g.calls != 0)
        {
            bad(tname, (f + "/op<overflow_tuple>").c_str(), o, a, b, "got " + zs(r.v) + " flag " + std::to_string(flag) + " exc " + std::to_string(r.exc));
        }
    }
    // checked_*
    {
        reset_g();
        auto engaged {false};
        const auto r {run([&] { const auto p {do_chk(o, ta, tb)}; engaged = p.has_value(); return engaged ? *p : T {}; })};
        ++n_cases;
        const bool ok {x.e == ek::none ? (r.exc == 0 && engaged && r.v == x.value) : (r.exc == 0 && !engaged)};
        if (!ok || g.calls != 0)
        {
            bad(tname, (f + "/checked").c_str(), o, a, b, "got " + zs(r.v) + " engaged " + std::to_string(engaged) + " exc " + std::to_string(r.exc));
        }
    }
    // op<checked>
    {
        reset_g();
        auto engaged {false};
        const auto r {run([&] { const auto p {do_gen<bsn::overflow_policy::checked>(o, ta, tb)}; engaged = p.has_value(); return engaged ? *p : T {}; })};
        ++n_cases;
        const bool ok {x.e == ek::none ? (r.exc == 0 && engaged && r.v == x.value) : (r.exc == 0 && !engaged)};
        if (!ok || g.calls != 0)
        {
            bad(tname, (f + "/op<checked>").c_str(), o, a, b, "got " + zs(r.v) + " engaged " + std::to_string(engaged) + " exc " + std::to_string(r.exc));
        }
    }
    // op<throw_exception>
    {
        reset_g();
        const auto r {run([&] { return do_gen<bsn::overflow_policy::throw_exception>(o, ta, tb); })};
        ++n_cases;
        const bool ok {x.e == ek::none ? (r.exc == 0 && r.v == x.value) : (r.exc == throw_exc_of(x))};
        if (!ok || g.calls != 0)
        {
            bad(tname, (f + "/op<throw_exception>").c_str(), o, a, b, "got " + zs(r.v) + " exc " + std::to_string(r.exc) + " calls " + std::to_string(g.calls));
        }
    }
    // strict_* and op<strict> on success inputs only (error inputs: see strict_children)
    if (x.e == ek::none)
    {
        reset_g();
        const auto r {run([&] { return do_strict(o, ta, tb); })};
        const auto r2 {run([&] { return do_gen<bsn::overflow_policy::strict>(o, ta, tb); })};
        n_cases += 2;
        if (!(r.exc == 0 && r.v == x.value) || !(r2.exc == 0 && r2.v == x.value) || g.calls != 0)
        {
            bad(tname, (f + "/strict_fn").c_str(), o, a, b, "got " + zs(r.v) + " / " + zs(r2.v));
        }
    }
}

template <class B>
static void check_pair(const opk o, const big& a, const big& b, const bool do_children)
{
    constexpr int bits {static_cast<int>(sizeof(B) * 8)};
    constexpr bool sgn {std::numeric_limits<B>::is_signed};
    const char* tname {fam<B>::name};
    using thr = typename fam<B>::template basic<bsn::throwing>;
    using sat = typename fam<B>::template basic<bsn::saturating>;
    using str = typename fam<B>::template basic<bsn::strict>;
    using rec = typename fam<B>::template basic<rec_h>;
    using cst = typename fam<B>::template basic<const_h>;
    using thh = typename fam<B>::template basic<throw_h>;

    const auto x {expect(o, bits, sgn, a, b)};

    // 1. rec handler operator and compound assignment
    {
        const rec ta {sn::opaque(so::from_z<rec>(a))};
        const rec tb {sn::opaque(so::from_z<rec>(b))};
        reset_g();
        const auto r {run([&] { return do_op(o, ta, tb); })};
        ++n_cases;
        if (x.e == ek::none)
        {
            if (!(r.exc == 0 && r.v == x.value && g.calls == 0))
            {
                bad(tname, "rec/op", o, a, b, "got " + zs(r.v) + " calls " + std::to_string(g.calls));
            }
        }
        else
        {
            if (!(r.exc == 0 && r.v == x.fallback && g.calls == 1 && g.kind == kind_of(x.e) && g.fallback == x.fallback))
            {
                bad(tname, "rec/op", o, a, b, "got " + zs(r.v) + " calls " + std::to_string(g.calls) + " fallback " + zs(g.fallback) + " expected fallback " + zs(x.fallback));
            }
        }
        reset_g();
        auto tc {ta};
        const auto r2 {run([&] { do_cop(o, tc, tb); return tc; })};
        ++n_cases;
        const big want {x.e == ek::none ? x.value : x.fallback};
        if (!(r2.exc == 0 && r2.v == want && g.calls == (x.e == ek::none ? 0 : 1)))
        {
            bad(tname, "rec/op=", o, a, b, "got " + zs(r2.v) + " calls " + std::to_string(g.calls));
        }
    }
    // 2. const handler: the returned value is the result
    {
        const cst ta {sn::opaque(so::from_z<cst>(a))};
        const cst tb {sn::opaque(so::from_z<cst>(b))};
        reset_g();
        const auto r {run([&] { return do_op(o, ta, tb); })};
        auto tc {ta};
        const auto calls1 {g.calls};
        reset_g();
        const auto r2 {run([&] { do_cop(o, tc, tb); return tc; })};
        n_cases += 2;
        const big want {x.e == ek::none ? x.value : big {42}};
        const int wc {x.e == ek::none ? 0 : 1};
        if (!(r.exc == 0 && r.v == want && calls1 == wc) || !(r2.exc == 0 && r2.v == want && g.calls == wc))
        {
            bad(tname, "const/op", o, a, b, "got " + zs(r.v) + " and " + zs(r2.v) + " calls " + std::to_string(calls1) + "," + std::to_string(g.calls));
        }
        if (x.e != ek::none && g.fallback != x.fallback)
        {
            bad(tname, "const/op=", o, a, b, "fallback " + zs(g.fallback) + " expected " + zs(x.fallback));
        }
    }
    // 3. throwing handler: exception escapes, compound leaves the operand unchanged
    {
        const thh ta {sn::opaque(so::from_z<thh>(a))};
        const thh tb {sn::opaque(so::from_z<thh>(b))};
        reset_g();
        const auto r {run([&] { return do_op(o, ta, tb); })};
        auto tc {ta};
        const auto calls1 {g.calls};
        reset_g();
        const auto r2 {run([&] { do_cop(o, tc, tb); return tc; })};
        n_cases += 2;
        if (x.e == ek::none)
        {
            if (!(r.exc == 0 && r.v == x.value && r2.exc == 0 && r2.v == x.value && calls1 == 0 && g.calls == 0))
            {
                bad(tname, "throwh/op", o, a, b, "got " + zs(r.v));
            }
        }
        else
        {
            if (!(r.exc == 4 && r2.exc == 4 && calls1 == 1 && g.calls == 1 && so::to_z(tc) == a))
            {
                bad(tname, "throwh/op", o, a, b, "exc " + std::to_string(r.exc) + "," + std::to_string(r2.exc) + " operand now " + zs(so::to_z(tc)));
            }
        }
    }
    // 4. sat operator and compound
    {
        const sat ta {sn::opaque(so::from_z<sat>(a))};
        const sat tb {sn::opaque(so::from_z<sat>(b))};
        const auto r {run([&] { return do_op(o, ta, tb); })};
        auto tc {ta};
        const auto r2 {run([&] { do_cop(o, tc, tb); return tc; })};
        n_cases += 2;
        bool ok {};
        if (x.e == ek::none)
        {
            ok = r.exc == 0 && r.v == x.value && r2.exc == 0 && r2.v == x.value;
        }
        else if (x.e == ek::div0)
        {
            ok = r.exc == 3 && r2.exc == 3 && so::to_z(tc) == a;
        }
        else
        {
            ok = r.exc == 0 && r.v == x.sat && r2.exc == 0 && r2.v == x.sat;
        }
        if (!ok)
        {
            bad(tname, "sat/op", o, a, b, "got " + zs(r.v) + " exc " + std::to_string(r.exc) + " / " + zs(r2.v) + " exc " + std::to_string(r2.exc));
        }
    }
    // 5. throwing operator and compound (strong guarantee)
    {
        const thr ta {sn::opaque(so::from_z<thr>(a))};
        const thr tb {sn::opaque(so::from_z<thr>(b))};
        const auto r {run([&] { return do_op(o, ta, tb); })};
        auto tc {ta};
        const auto r2 {run([&] { do_cop(o, tc, tb); return tc; })};
        n_cases += 2;
        bool ok {};
        if (x.e == ek::none)
        {
            ok = r.exc == 0 && r.v == x.value && r2.exc == 0 && r2.v == x.value;
        }
        else
        {
            ok = r.exc == throw_exc_of(x) && r2.exc == throw_exc_of(x) && so::to_z(tc) == a;
        }
        if (!ok)
        {
            bad(tname, "thr/op", o, a, b, "got " + zs(r.v) + " exc " + std::to_string(r.exc) + " / " + zs(r2.v) + " exc " + std::to_string(r2.exc));
        }
    }
    // 6. named and generic functions on every policy form
    check_named<rec>(tname, "rec", o, a, b, x);
    check_named<cst>(tname, "const", o, a, b, x);
    check_named<thh>(tname, "throwh", o, a, b, x);
    check_named<sat>(tname, "sat", o, a, b, x);
    check_named<str>(tname, "strict", o, a, b, x);
    check_named<thr>(tname, "thr", o, a, b, x);

    // 7. strict operators: success in process, errors in children
    {
        const str ta {sn::opaque(so::from_z<str>(a))};
        const str tb {sn::opaque(so::from_z<str>(b))};
        if (x.e == ek::none)
        {
            const auto r {run([&] { return do_op(o, ta, tb); })};
            auto tc {ta};
            const auto r2 {run([&] { do_cop(o, tc, tb); return tc; })};
            n_cases += 2;
            if (!(r.exc == 0 && r.v == x.value && r2.exc == 0 && r2.v == x.value))
            {
                bad(tname, "strict/op", o, a, b, "got " + zs(r.v) + " / " + zs(r2.v));
            }
        }
        else if (do_children)
        {
            const auto chk = [&](const char* form, const sn::child_result& c)
            {
                ++n_cases;
                if (!(c.how == sn::child_end::exited && c.code == EXIT_FAILURE && c.out.empty()))
                {
                    bad(tname, form, o, a, b, "child: how " + std::to_string(static_cast<int>(c.how)) + " code " + std::to_string(c.code) + " out '" + c.out + "'");
                }
            };
            chk("strict/op child", sn::run_in_child([&] { const auto r {do_op(o, ta, tb)}; std::printf("returned %s\n", zs(so::to_z(r)).c_str()); }));
            chk("strict/op= child", sn::run_in_child([&] { auto tc {ta}; do_cop(o, tc, tb); std::printf("returned %s\n", zs(so::to_z(tc)).c_str()); }));
            // strict_* functions and op<strict> on other policy forms
            const rec ra {sn::opaque(so::from_z<rec>(a))};
            const rec rb {sn::opaque(so::from_z<rec>(b))};
            chk("rec/strict_fn child", sn::run_in_child([&] { const auto r {do_strict(o, ra, rb)}; std::printf("returned %s calls %d\n", zs(so::to_z(r)).c_str(), g.calls); }));
            const sat sa {sn::opaque(so::from_z<sat>(a))};
            const sat sb {sn::opaque(so::from_z<sat>(b))};
            chk("sat/strict_fn child", sn::run_in_child([&] { const auto r {do_strict(o, sa, sb)}; std::printf("returned %s\n", zs(so::to_z(r)).c_str()); }));
            chk("sat/op<strict> child", sn::run_in_child([&] { const auto r {do_gen<bsn::overflow_policy::strict>(o, sa, sb)}; std::printf("returned %s\n", zs(so::to_z(r)).c_str()); }));
            const thr ha {sn::opaque(so::from_z<thr>(a))};
            const thr hb {sn::opaque(so::from_z<thr>(b))};
            chk("thr/strict_fn child", sn::run_in_child([&] { try { const auto r {do_strict(o, ha, hb)}; std::printf("returned %s\n", zs(so::to_z(r)).c_str()); } catch (...) { std::printf("threw\n"); } }));
        }
    }
}

template <class B>
static std::vector<big> edges()
{
    constexpr int bits {static_cast<int>(sizeof(B) * 8)};
    constexpr bool sgn {std::numeric_limits<B>::is_signed};
    const big mx {sgn ? (big {1} << (bits - 1)) - 1 : (big {1} << bits) - 1};
    const big mn {sgn ? -(big {1} << (bits - 1)) : big {0}};
    std::vector<big> c {};
    const big h {big {1} << (bits / 2)};
    const big hs {big {1} << ((bits - 1) / 2)};
    const std::vector<big> bases {mn, mx, big {0}, h, big {-h}, hs, big {-hs}, big {mx / 2}, big {mn / 2}, big {mx / 3}, big {mn / 3}, big {h * 3}, big {-h * 3}};
    for (const big& base : bases)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            c.push_back(base + d);
        }
    }
    std::mt19937_64 rng {12345U + static_cast<unsigned>(bits) + (sgn ? 1000U : 0U)};
    for (int i {0}; i < 24; ++i)
    {
        big v {rng()};
        v = (v << 64) + big {rng()};
        const int keep {1 + static_cast<int>(rng() % static_cast<unsigned>(bits))};
        v &= (big {1} << keep) - 1;
        if (sgn && (rng() & 1U) != 0U)
        {
            v = -v;
        }
        c.push_back(v);
    }
    std::vector<big> out {};
    for (const auto& v : c)
    {
        if (v >= mn && v <= mx)
        {
            auto dup {false};
            for (const auto& w : out)
            {
                if (w == v)
                {
                    dup = true;
                    break;
                }
            }
            if (!dup)
            {
                out.push_back(v);
            }
        }
    }
    return out;
}

template <class B>
static void run_type(const bool children)
{
    const auto e {edges<B>()};
    const auto before {n_cases};
    int child_budget {0};
    for (const opk o : {opk::add, opk::sub, opk::mul, opk::div, opk::mod})
    {
        child_budget = 0;
        for (const auto& a : e)
        {
            for (const auto& b : e)
            {
                // children only for a sample of error inputs (fork cost)
                const bool ch {children && child_budget < 40};
                const auto x {expect(o, static_cast<int>(sizeof(B) * 8), std::numeric_limits<B>::is_signed, a, b)};
                if (ch && x.e != ek::none)
                {
                    ++child_budget;
                }
                check_pair<B>(o, a, b, ch);
            }
        }
    }
    std::printf("%s: %zu edge values, %lld cases\n", fam<B>::name, e.size(), n_cases - before);
    std::fflush(stdout);
}

int main(int argc, char** argv)
{
    const bool children {argc > 1 && std::string {argv[1]} == "children"};
    run_type<std::int8_t>(children);
    run_type<std::int16_t>(children);
    run_type<std::int32_t>(children);
    run_type<std::int64_t>(children);
    run_type<boost::int128::int128>(children);
    run_type<std::uint8_t>(children);
    run_type<std::uint16_t>(children);
    run_type<std::uint32_t>(children);
    run_type<std::uint64_t>(children);
    run_type<boost::int128::uint128>(children);
    for (const auto& [k, v] : g_tally)
    {
        std::printf("TALLY %s : %lld\n", k.c_str(), v);
    }
    std::printf("total cases %lld, bad %lld\n", n_cases, n_bad);
    return n_bad == 0 ? 0 : 1;
}
