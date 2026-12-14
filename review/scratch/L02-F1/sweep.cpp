// L02-F1 dense 128-bit sweep: every operator and policy form of u128 / i128 against cpp_int.
// Usage: sweep <u|i> <class> [n_random] [seed] [throw_every]
//   class: core mul div add shift rand all
// Env: SN_PLANT=1 plants a fault (checked_add observed as checked_sub) to prove the driver reports.

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using so::op;
using so::policy;

namespace
{

std::uint64_t g_cases {0};
std::uint64_t g_violations {0};
std::uint64_t g_throw_every {1};
std::uint64_t g_throw_counter {0};
bool g_plant {false};

std::string hex_of(const big& v, const int bits)
{
    const big u {v < 0 ? big {v + (big {1} << bits)} : v};
    char buf[64];
    const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
    const auto hi {static_cast<std::uint64_t>((u >> 64) & big {UINT64_MAX})};
    std::snprintf(buf, sizeof(buf), "0x%016llx_%016llx", static_cast<unsigned long long>(hi),
                  static_cast<unsigned long long>(lo));
    return buf;
}

void report(const char* tn, const char* form, const op o, const big& a, const big& b, const std::string& err)
{
    ++g_violations;
    if (g_violations <= 40)
    {
        std::printf("VIOLATION: %s %s %s a=%s (%s) b=%s (%s): %s\n", tn, form, so::to_string(o), a.str().c_str(),
                    hex_of(a, 128).c_str(), b.str().c_str(), hex_of(b, 128).c_str(), err.c_str());
        std::fflush(stdout);
    }
}

template <op O, class T>
auto apply_op(const T a, const T b)
{
    if constexpr (O == op::add) { return a + b; }
    else if constexpr (O == op::sub) { return a - b; }
    else if constexpr (O == op::mul) { return a * b; }
    else if constexpr (O == op::div) { return a / b; }
    else if constexpr (O == op::mod) { return a % b; }
    else if constexpr (O == op::shl) { return a << b; }
    else if constexpr (O == op::shr) { return a >> b; }
    else if constexpr (O == op::neg) { return -a; }
    else if constexpr (O == op::inc) { auto y {a}; return ++y; }
    else { auto y {a}; return --y; }
}

template <op O, class T>
void apply_compound(T& y, const T b)
{
    if constexpr (O == op::add) { y += b; }
    else if constexpr (O == op::sub) { y -= b; }
    else if constexpr (O == op::mul) { y *= b; }
    else if constexpr (O == op::div) { y /= b; }
    else if constexpr (O == op::mod) { y %= b; }
    else if constexpr (O == op::shl) { y <<= b; }
    else if constexpr (O == op::shr) { y >>= b; }
    else if constexpr (O == op::inc) { y++; }
    else if constexpr (O == op::dec) { y--; }
}

template <op O, class T>
auto f_checked(const T a, const T b)
{
    if constexpr (O == op::add) { return checked_add(a, b); }
    else if constexpr (O == op::sub) { return checked_sub(a, b); }
    else if constexpr (O == op::mul) { return checked_mul(a, b); }
    else if constexpr (O == op::div) { return checked_div(a, b); }
    else if constexpr (O == op::mod) { return checked_mod(a, b); }
    else if constexpr (O == op::shl) { return checked_shl(a, b); }
    else { return checked_shr(a, b); }
}

template <op O, class T>
auto f_overflowing(const T a, const T b)
{
    if constexpr (O == op::add) { return overflowing_add(a, b); }
    else if constexpr (O == op::sub) { return overflowing_sub(a, b); }
    else if constexpr (O == op::mul) { return overflowing_mul(a, b); }
    else if constexpr (O == op::div) { return overflowing_div(a, b); }
    else if constexpr (O == op::mod) { return overflowing_mod(a, b); }
    else if constexpr (O == op::shl) { return overflowing_shl(a, b); }
    else { return overflowing_shr(a, b); }
}

template <op O, class T>
auto f_saturating(const T a, const T b)
{
    if constexpr (O == op::add) { return saturating_add(a, b); }
    else if constexpr (O == op::sub) { return saturating_sub(a, b); }
    else if constexpr (O == op::mul) { return saturating_mul(a, b); }
    else if constexpr (O == op::div) { return saturating_div(a, b); }
    else if constexpr (O == op::mod) { return saturating_mod(a, b); }
    else if constexpr (O == op::shl) { return saturating_shl(a, b); }
    else { return saturating_shr(a, b); }
}

template <op O, class T>
auto f_strict(const T a, const T b)
{
    if constexpr (O == op::add) { return strict_add(a, b); }
    else if constexpr (O == op::sub) { return strict_sub(a, b); }
    else if constexpr (O == op::mul) { return strict_mul(a, b); }
    else if constexpr (O == op::div) { return strict_div(a, b); }
    else if constexpr (O == op::mod) { return strict_mod(a, b); }
    else if constexpr (O == op::shl) { return strict_shl(a, b); }
    else { return strict_shr(a, b); }
}

template <op O, overflow_policy P, class T>
auto f_generic(const T a, const T b)
{
    if constexpr (O == op::add) { return add<P>(a, b); }
    else if constexpr (O == op::sub) { return sub<P>(a, b); }
    else if constexpr (O == op::mul) { return mul<P>(a, b); }
    else if constexpr (O == op::div) { return div<P>(a, b); }
    else if constexpr (O == op::mod) { return mod<P>(a, b); }
    else if constexpr (O == op::shl) { return shl<P>(a, b); }
    else { return shr<P>(a, b); }
}

template <class T>
struct forms;

template <>
struct forms<u128>
{
    using sat = sat_u128;
    using rec = basic_u128<sn::recording_handler>;
    using strict = strict_u128;
    static constexpr const char* name {"u128"};
};

template <>
struct forms<i128>
{
    using sat = sat_i128;
    using rec = basic_i128<sn::recording_handler>;
    using strict = strict_i128;
    static constexpr const char* name {"i128"};
};

// True when a throwing form should be executed for an input whose oracle outcome is a throw.
bool take_throw()
{
    return (g_throw_counter++ % g_throw_every) == 0;
}

template <class T, op O>
void run(const big& a, const big& b)
{
    using S = typename forms<T>::sat;
    using H = typename forms<T>::rec;
    using X = typename forms<T>::strict;
    using B = typename T::basis_type;
    constexpr auto t {so::int_type_of<T>()};
    constexpr bool unary {O == op::neg || O == op::inc || O == op::dec};
    constexpr const char* tn {forms<T>::name};

    const auto r {so::exact(O, t, a, b)};
    const auto is_err {r.e != so::err::none};
    const auto ta {sn::opaque(so::from_z<T>(a))};
    const auto tb {sn::opaque(so::from_z<T>(b))};

    const auto check = [&](const char* form, const policy p, const so::observation& ob)
    {
        ++g_cases;
        const auto x {so::respond(t, p, O, a, b, r)};
        const auto err {so::check(x, ob)};
        if (!err.empty())
        {
            report(tn, form, O, a, b, err);
        }
    };

    // Throwing forms: always when the oracle expects a value, sampled when it expects a throw.
    const auto run_throwing {!is_err || take_throw()};
    if (run_throwing)
    {
        check("operator", policy::throw_exception, so::observe([&] { return apply_op<O>(ta, tb); }));
        if constexpr (O != op::neg)
        {
            auto y {ta};
            const auto ob {so::observe([&] { apply_compound<O>(y, tb); return y; })};
            check("compound", policy::throw_exception, ob);
            if (ob.form == so::seen::threw && so::to_z(y) != a)
            {
                report(tn, "compound-strong-guarantee", O, a, b, "lhs changed by a throwing operation");
            }
        }
        if constexpr (!unary)
        {
            check("generic<throw>", policy::throw_exception,
                  so::observe([&] { return f_generic<O, overflow_policy::throw_exception>(ta, tb); }));
        }
    }

    // Saturating forms throw only for a zero divisor.
    const auto sat_throws {r.e == so::err::div_zero};
    if (!sat_throws || take_throw())
    {
        const auto sa {sn::opaque(so::from_z<S>(a))};
        const auto sb {sn::opaque(so::from_z<S>(b))};
        check("sat_operator", policy::saturate, so::observe([&] { return apply_op<O>(sa, sb); }));
        if constexpr (O != op::neg)
        {
            auto y {sa};
            check("sat_compound", policy::saturate, so::observe([&] { apply_compound<O>(y, sb); return y; }));
        }
        if constexpr (!unary)
        {
            check("saturating_fn", policy::saturate, so::observe([&] { return f_saturating<O>(ta, tb); }));
            check("generic<saturate>", policy::saturate,
                  so::observe([&] { return f_generic<O, overflow_policy::saturate>(ta, tb); }));
            check("overflowing_fn", policy::overflow_tuple, so::observe([&] { return f_overflowing<O>(ta, tb); }));
        }
    }

    {
        const auto ha {sn::opaque(so::from_z<H>(a))};
        const auto hb {sn::opaque(so::from_z<H>(b))};
        check("handler_operator", policy::handler, so::observe_handler<B>([&] { return apply_op<O>(ha, hb); }));
        if constexpr (O != op::neg)
        {
            auto y {ha};
            check("handler_compound", policy::handler,
                  so::observe_handler<B>([&] { apply_compound<O>(y, hb); return y; }));
        }
    }

    if constexpr (!unary)
    {
        if (g_plant && O == op::add)
        {
            check("checked_fn(planted)", policy::checked, so::observe([&] { return f_checked<op::sub>(ta, tb); }));
        }
        else
        {
            check("checked_fn", policy::checked, so::observe([&] { return f_checked<O>(ta, tb); }));
        }
        check("generic<checked>", policy::checked,
              so::observe([&] { return f_generic<O, overflow_policy::checked>(ta, tb); }));
        if (!sat_throws)
        {
            check("generic<overflow_tuple>", policy::overflow_tuple,
                  so::observe([&] { return f_generic<O, overflow_policy::overflow_tuple>(ta, tb); }));
        }
    }

#ifdef SN_CROSS
    // C.POLICY.EQUIV.3: a named function behaves by its own name on operands of any policy form
    // (and never calls the operand type's handler); the call-site policy of op<P> wins.
    if constexpr (!unary)
    {
        const auto sa {sn::opaque(so::from_z<S>(a))};
        const auto sb {sn::opaque(so::from_z<S>(b))};
        const auto ha {sn::opaque(so::from_z<H>(a))};
        const auto hb {sn::opaque(so::from_z<H>(b))};
        const auto xa {sn::opaque(so::from_z<X>(a))};
        const auto xb {sn::opaque(so::from_z<X>(b))};
        check("checked_fn(sat)", policy::checked, so::observe([&] { return f_checked<O>(sa, sb); }));
        check("checked_fn(handler)", policy::checked, so::observe_handler<B>([&] { return f_checked<O>(ha, hb); }));
        check("checked_fn(strict)", policy::checked, so::observe([&] { return f_checked<O>(xa, xb); }));
        if (!sat_throws)
        {
            check("overflowing_fn(sat)", policy::overflow_tuple, so::observe([&] { return f_overflowing<O>(sa, sb); }));
            check("overflowing_fn(handler)", policy::overflow_tuple,
                  so::observe_handler<B>([&] { return f_overflowing<O>(ha, hb); }));
            check("overflowing_fn(strict)", policy::overflow_tuple, so::observe([&] { return f_overflowing<O>(xa, xb); }));
            check("saturating_fn(strict)", policy::saturate, so::observe([&] { return f_saturating<O>(xa, xb); }));
            {
                sn::reset_record();
                const auto ob {so::observe([&] { return f_saturating<O>(ha, hb); })};
                check("saturating_fn(handler)", policy::saturate, ob);
                if (sn::record().calls != 0)
                {
                    report(tn, "saturating_fn(handler)", O, a, b, "the operand type's handler was called by a named function");
                }
            }
        }
        if (!is_err || take_throw())
        {
            check("generic<throw>(sat)", policy::throw_exception,
                  so::observe([&] { return f_generic<O, overflow_policy::throw_exception>(sa, sb); }));
            sn::reset_record();
            const auto ob {so::observe([&] { return f_generic<O, overflow_policy::throw_exception>(ha, hb); })};
            check("generic<throw>(handler)", policy::throw_exception, ob);
            if (sn::record().calls != 0)
            {
                report(tn, "generic<throw>(handler)", O, a, b, "the operand type's handler was called by op<throw_exception>");
            }
        }
        if (!is_err)
        {
            check("strict_fn(sat)", policy::throw_exception, so::observe([&] { return f_strict<O>(sa, sb); }));
        }
    }
#endif

    // Strict forms exit on error, so only success inputs run here (value channel).
    if (!is_err)
    {
        const auto xa {sn::opaque(so::from_z<X>(a))};
        const auto xb {sn::opaque(so::from_z<X>(b))};
        check("strict_operator", policy::throw_exception, so::observe([&] { return apply_op<O>(xa, xb); }));
        if constexpr (!unary)
        {
            check("strict_fn", policy::throw_exception, so::observe([&] { return f_strict<O>(ta, tb); }));
        }
    }
}

template <class T>
void run_cmp(const big& a, const big& b)
{
    constexpr auto t {so::int_type_of<T>()};
    constexpr const char* tn {forms<T>::name};
    const auto ta {sn::opaque(so::from_z<T>(a))};
    const auto tb {sn::opaque(so::from_z<T>(b))};
    ++g_cases;
    const auto c {ta <=> tb};
    const auto want {a < b ? -1 : (a > b ? 1 : 0)};
    const auto got {c < 0 ? -1 : (c > 0 ? 1 : 0)};
    const auto rel_ok {(ta == tb) == (a == b) && (ta != tb) == (a != b) && (ta < tb) == (a < b) &&
                       (ta <= tb) == (a <= b) && (ta > tb) == (a > b) && (ta >= tb) == (a >= b)};
    if (want != got || !rel_ok)
    {
        report(tn, "comparison", op::sub, a, b, "comparison disagrees with cpp_int");
    }
    if constexpr (!t.is_signed)
    {
        ++g_cases;
        const big mask {(big {1} << 128) - 1};
        if (so::to_z(ta & tb) != (a & b) || so::to_z(ta | tb) != (a | b) || so::to_z(ta ^ tb) != (a ^ b) ||
            so::to_z(~ta) != (mask - a))
        {
            report(tn, "bitwise", op::add, a, b, "bitwise result disagrees with cpp_int");
        }
    }
}

template <class T>
void run_all(const big& a, const big& b, const bool with_shift)
{
    constexpr auto t {so::int_type_of<T>()};
    run<T, op::add>(a, b);
    run<T, op::sub>(a, b);
    run<T, op::mul>(a, b);
    run<T, op::div>(a, b);
    run<T, op::mod>(a, b);
    run<T, op::inc>(a, big {0});
    run<T, op::dec>(a, big {0});
    if constexpr (t.is_signed)
    {
        run<T, op::neg>(a, big {0});
    }
    else
    {
        if (with_shift)
        {
            run<T, op::shl>(a, b);
            run<T, op::shr>(a, b);
        }
    }
    run_cmp<T>(a, b);
}

struct gen
{
    int bits {128};
    bool is_signed {false};
    big lo {};
    big hi {};
    std::mt19937_64 rng {};

    explicit gen(const bool s, const std::uint64_t seed) : is_signed {s}, rng {seed}
    {
        lo = s ? big {-(big {1} << 127)} : big {0};
        hi = s ? big {(big {1} << 127) - 1} : big {(big {1} << 128) - 1};
    }

    bool in_range(const big& v) const { return v >= lo && v <= hi; }

    void add(std::vector<big>& out, const big& v) const
    {
        if (in_range(v))
        {
            out.push_back(v);
        }
        if (is_signed && in_range(-v))
        {
            out.push_back(-v);
        }
    }

    // Core edge set: powers of two and their neighbours, limb patterns, extremes.
    std::vector<big> core(const int radius, const int kstep) const
    {
        std::vector<big> v {};
        for (int k {0}; k <= 128; k += kstep)
        {
            for (int d {-radius}; d <= radius; ++d)
            {
                add(v, (big {1} << k) + d);
            }
        }
        for (const int k : {31, 32, 33, 63, 64, 65, 95, 96, 97, 126, 127, 128})
        {
            for (int d {-radius}; d <= radius; ++d)
            {
                add(v, (big {1} << k) + d);
            }
        }
        const big f64 {UINT64_MAX};
        const big f32 {UINT32_MAX};
        for (const big& p : {big {f64 << 64}, big {f32 << 96}, big {f32 << 64}, big {f32 << 32},
                             big {(f32 << 96) | f32}, big {(f64 << 64) | f64}, big {(big {1} << 127) | f64},
                             big {(big {0x80000000FFFFFFFFULL} << 64) | 0x80000000FFFFFFFFULL},
                             big {(big {0x5555555555555555ULL} << 64) | 0x5555555555555555ULL},
                             big {(big {0xAAAAAAAAAAAAAAAAULL} << 64) | 0xAAAAAAAAAAAAAAAAULL},
                             big {(big {0x7FFFFFFFFFFFFFFFULL} << 64) | f64},
                             big {(big {0x7FFFFFFFFFFFFFFFULL} << 64)}, big {0x80000000FFFFFFFFULL},
                             big {0xFFFFFFFF00000000ULL}, big {0x100000001ULL}, big {0xFFFFFFFF00000001ULL}})
        {
            for (int d {-1}; d <= 1; ++d)
            {
                add(v, p + d);
            }
        }
        for (int d {0}; d <= 3; ++d)
        {
            add(v, lo + d);
            add(v, hi - d);
        }
        std::set<big> s {v.begin(), v.end()};
        return {s.begin(), s.end()};
    }

    // A value with a uniformly drawn bit length and random lower bits (optionally limb-structured).
    big random_value()
    {
        const auto len {static_cast<int>(rng() % 129)};
        big v {0};
        if (len > 0)
        {
            v = (big {rng()} << 64) | big {rng()};
            const auto style {rng() % 6};
            if (style == 0)
            {
                v |= big {UINT64_MAX}; // low limb all ones
            }
            else if (style == 1)
            {
                v &= ~big {UINT64_MAX}; // low limb zero
            }
            else if (style == 2)
            {
                v |= big {UINT32_MAX} << 32; // middle run of ones
            }
            v &= (big {1} << len) - 1;
            v |= big {1} << (len - 1);
        }
        if (is_signed)
        {
            if (v > hi)
            {
                v >>= 1;
            }
            if ((rng() & 1) != 0)
            {
                v = -v;
            }
        }
        return in_range(v) ? v : big {0};
    }

    // Multipliers for the frontier: dense small, powers of two and neighbours, limb patterns, random lengths.
    std::vector<big> multipliers(const int n_small, const int n_random)
    {
        std::vector<big> v {};
        for (int i {1}; i <= n_small; ++i)
        {
            v.push_back(big {i});
        }
        for (int k {1}; k <= 127; ++k)
        {
            for (int d {-2}; d <= 2; ++d)
            {
                v.push_back((big {1} << k) + d);
            }
        }
        for (int d {-40}; d <= 40; ++d)
        {
            v.push_back((big {1} << 64) + d);
            v.push_back((big {1} << 32) + d);
            v.push_back((big {1} << 63) + d);
            v.push_back((big {1} << 96) + d);
        }
        for (int i {0}; i < n_random; ++i)
        {
            auto x {random_value()};
            if (x < 0)
            {
                x = -x;
            }
            if (x > 0)
            {
                v.push_back(x);
            }
        }
        std::vector<big> out {};
        for (const auto& x : v)
        {
            if (x > 0 && x <= hi)
            {
                out.push_back(x);
            }
        }
        return out;
    }
};

template <class T>
void class_core(gen& g, const int radius, const int kstep)
{
    const auto v {g.core(radius, kstep)};
    std::printf("core: %zu values\n", v.size());
    for (const auto& a : v)
    {
        for (const auto& b : v)
        {
            run_all<T>(a, b, false);
        }
    }
}

// Products around every representability frontier: |a| = floor(M / |b|) + {-2..2}, all signs, both orders.
template <class T>
void class_mul(gen& g, const int n_small, const int n_random)
{
    constexpr auto t {so::int_type_of<T>()};
    const auto bs {g.multipliers(n_small, n_random)};
    std::printf("mul: %zu multipliers\n", bs.size());
    const big pos_m {g.hi};
    const big neg_m {t.is_signed ? big {big {1} << 127} : big {0}};
    for (const auto& b : bs)
    {
        for (int sign {0}; sign < (t.is_signed ? 4 : 1); ++sign)
        {
            const auto neg_a {(sign & 1) != 0};
            const auto neg_b {(sign & 2) != 0};
            const big m {neg_a != neg_b ? neg_m : pos_m};
            const big q {m / b};
            for (int d {-2}; d <= 2; ++d)
            {
                const big mag {q + d};
                if (mag < 0)
                {
                    continue;
                }
                const big a {neg_a ? big {-mag} : mag};
                const big bb {neg_b ? big {-b} : b};
                if (!g.in_range(a) || !g.in_range(bb))
                {
                    continue;
                }
                run<T, op::mul>(a, bb);
                run<T, op::mul>(bb, a);
                // The same pair is a division frontier: (a * b + r) / b and a / (M / b).
                run<T, op::div>(a, bb);
                run<T, op::mod>(a, bb);
                run<T, op::div>(bb, a);
                run<T, op::mod>(bb, a);
            }
        }
    }
    // Exact powers of two: (+-2^k) * (+-2^(127-k)) and (+-2^k) * (+-2^(128-k)).
    for (int k {0}; k <= 128; ++k)
    {
        for (const int total : {126, 127, 128})
        {
            if (total - k < 0)
            {
                continue;
            }
            for (int sign {0}; sign < (t.is_signed ? 4 : 1); ++sign)
            {
                const big a {(sign & 1) != 0 ? big {-(big {1} << k)} : big {big {1} << k}};
                const big b {(sign & 2) != 0 ? big {-(big {1} << (total - k))} : big {big {1} << (total - k)}};
                if (g.in_range(a) && g.in_range(b))
                {
                    run<T, op::mul>(a, b);
                }
            }
        }
    }
}

// Division classes keyed to the Int128 branches: lhs < rhs, both high words zero, one-word divisor with a
// two-word dividend (divlu), two-word divisor (builtin), and for i128 every sign with MIN and +-1.
template <class T>
void class_div(gen& g, const int n_random)
{
    constexpr auto t {so::int_type_of<T>()};
    std::vector<big> divisors {};
    const big one {1};
    for (const auto& d : {big {(one << 32) - 1}, big {one << 32}, big {(one << 32) + 1}, big {one << 63},
                          big {(one << 63) - 1}, big {(one << 63) + 1}, big {(one << 64) - 1}, big {(one << 64) - 2},
                          big {0x80000000FFFFFFFFULL}, big {0x8000000000000001ULL}, big {0xFFFFFFFF00000000ULL},
                          big {0xFFFFFFFF00000001ULL}, big {0x00000001FFFFFFFFULL}, big {0x7FFFFFFFFFFFFFFFULL},
                          big {0x8000000080000000ULL}, big {0x80000000FFFFFFFEULL}, big {0xFFFFFFFFFFFFFFFEULL},
                          big {3}, big {7}, big {10}, big {1000000007ULL}, big {0xFFFFFFFFULL}, big {0x100000000ULL},
                          big {one << 64}, big {(one << 64) + 1}, big {(one << 96) - 1}, big {(one << 127) - 1},
                          big {(one << 126) + 1}, big {(big {0x80000000FFFFFFFFULL} << 64) | 0xFFFFFFFFFFFFFFFFULL},
                          big {(big {0x8000000000000000ULL} << 64) | 1}, big {(one << 100) - 1},
                          big {(big {0xFFFFFFFFULL} << 64)}, big {(big {1} << 64) | 0xFFFFFFFFFFFFFFFFULL}})
    {
        divisors.push_back(d);
    }
    for (int s {1}; s < 32; ++s)
    {
        divisors.push_back(big {0x80000000FFFFFFFFULL} >> s);
        divisors.push_back((big {0x80000000FFFFFFFFULL} >> s) | 1);
        divisors.push_back(big {0xFFFFFFFFFFFFFFFFULL} >> s);
    }
    for (int i {0}; i < n_random; ++i)
    {
        auto d {g.random_value()};
        if (d < 0)
        {
            d = -d;
        }
        if (d > 0)
        {
            divisors.push_back(d);
        }
    }
    std::printf("div: %zu divisors\n", divisors.size());
    for (const auto& d0 : divisors)
    {
        if (d0 > g.hi)
        {
            continue;
        }
        std::vector<big> dividends {};
        // q * d + r for quotients at limb edges and remainders at 0, 1, d - 1.
        for (const auto& q : {big {0}, big {1}, big {2}, big {(one << 32) - 1}, big {one << 32},
                              big {(one << 63)}, big {(one << 64) - 1}, big {one << 64}, big {(one << 64) + 1},
                              big {g.hi / d0}, big {g.hi / d0 - 1}, big {(g.hi / d0) >> 1},
                              big {(g.hi / d0) | (one << 31)}})
        {
            for (const auto& r : {big {0}, big {1}, big {d0 - 1}, big {d0 >> 1}})
            {
                if (r < d0 && r >= 0)
                {
                    dividends.push_back(q * d0 + r);
                }
            }
        }
        // High word congruent to d - 1 (mod d) with an all-ones low word.
        if (d0 <= big {UINT64_MAX})
        {
            const big top {(big {UINT64_MAX} / d0) * d0 - 1};
            if (top >= 0)
            {
                dividends.push_back((top << 64) | big {UINT64_MAX});
                dividends.push_back((top << 64) | big {UINT32_MAX});
                dividends.push_back((top << 64) | (big {UINT32_MAX} << 32));
                dividends.push_back(((d0 - 1) << 64) | big {UINT64_MAX});
                dividends.push_back(((d0 - 1) << 64));
            }
        }
        dividends.push_back(g.hi);
        dividends.push_back(g.hi - 1);
        dividends.push_back(d0 - 1);
        dividends.push_back(d0);
        dividends.push_back(d0 + 1);
        for (int i {0}; i < 6; ++i)
        {
            auto x {g.random_value()};
            dividends.push_back(x < 0 ? big {-x} : x);
        }
        for (const auto& n0 : dividends)
        {
            if (n0 < 0 || n0 > (t.is_signed ? big {one << 127} : g.hi))
            {
                continue;
            }
            for (int sign {0}; sign < (t.is_signed ? 4 : 1); ++sign)
            {
                const big n {(sign & 1) != 0 ? big {-n0} : n0};
                const big d {(sign & 2) != 0 ? big {-d0} : d0};
                if (g.in_range(n) && g.in_range(d))
                {
                    run<T, op::div>(n, d);
                    run<T, op::mod>(n, d);
                }
            }
        }
    }
    if constexpr (t.is_signed)
    {
        // MIN as dividend and as divisor against a dense set.
        const auto v {g.core(2, 8)};
        for (const auto& x : v)
        {
            run<T, op::div>(g.lo, x);
            run<T, op::mod>(g.lo, x);
            run<T, op::div>(x, g.lo);
            run<T, op::mod>(x, g.lo);
            run<T, op::div>(g.lo + 1, x);
            run<T, op::mod>(g.lo + 1, x);
        }
    }
}

// Carries and borrows across the 64-bit limb, and the extremes.
template <class T>
void class_add(gen& g)
{
    constexpr auto t {so::int_type_of<T>()};
    std::vector<big> v {};
    const big one {1};
    for (const int k : {0, 1, 32, 63, 64, 65, 96, 126, 127, 128})
    {
        for (int d {-6}; d <= 6; ++d)
        {
            g.add(v, (one << k) + d);
        }
    }
    for (int d {0}; d <= 6; ++d)
    {
        g.add(v, g.hi - d);
        g.add(v, g.lo + d);
        g.add(v, (g.hi >> 1) + d);
        g.add(v, (g.hi >> 1) - d);
    }
    std::set<big> s {v.begin(), v.end()};
    std::printf("add: %zu values\n", s.size());
    for (const auto& a : s)
    {
        run<T, op::inc>(a, big {0});
        run<T, op::dec>(a, big {0});
        if constexpr (t.is_signed)
        {
            run<T, op::neg>(a, big {0});
        }
        for (const auto& b : s)
        {
            run<T, op::add>(a, b);
            run<T, op::sub>(a, b);
            run_cmp<T>(a, b);
        }
    }
    // Complement pairs: a + b lands exactly on MAX, MAX + 1, MIN, MIN - 1.
    for (int i {0}; i < 4000; ++i)
    {
        const auto a {g.random_value()};
        for (int d {-2}; d <= 2; ++d)
        {
            for (const big& target : {g.hi, g.lo})
            {
                const big b {target - a + d};
                if (g.in_range(b))
                {
                    run<T, op::add>(a, b);
                    run<T, op::add>(b, a);
                }
                const big c {a - target - d};
                if (g.in_range(c))
                {
                    run<T, op::sub>(a, c);
                }
                const big e {a + target + d};
                if (g.in_range(e))
                {
                    run<T, op::sub>(e, a);
                }
            }
        }
    }
}

// Shifts: every bit width of lhs against every count around the frontier, and counts with a high word.
void class_shift(gen& g)
{
    const big one {1};
    std::vector<big> counts {};
    for (int c {0}; c <= 300; ++c)
    {
        counts.push_back(big {c});
    }
    for (const auto& c : {big {one << 32}, big {(one << 32) + 1}, big {one << 64}, big {(one << 64) + 1},
                          big {(one << 64) + 127}, big {(one << 64) + 128}, big {(one << 127)}, big {g.hi},
                          big {g.hi - 127}, big {(one << 64) - 1}, big {(one << 63)}, big {(one << 100) + 5},
                          big {(one << 64) + 64}, big {(one << 65)}, big {(one << 32) + 64}, big {65536 + 64},
                          big {256}, big {256 + 5}, big {511}, big {512}})
    {
        counts.push_back(c);
    }
    std::size_t n {0};
    for (int w {0}; w <= 128; ++w)
    {
        std::vector<big> ls {};
        if (w == 0)
        {
            ls.push_back(big {0});
        }
        else
        {
            ls.push_back(one << (w - 1));
            ls.push_back((one << w) - 1);
            ls.push_back((one << (w - 1)) | 1);
            for (int i {0}; i < 3; ++i)
            {
                big x {(big {g.rng()} << 64) | big {g.rng()}};
                x &= (one << w) - 1;
                x |= one << (w - 1);
                ls.push_back(x);
            }
        }
        for (const auto& l : ls)
        {
            for (const auto& c : counts)
            {
                run<u128, op::shl>(l, c);
                run<u128, op::shr>(l, c);
                ++n;
            }
        }
    }
    std::printf("shift: %zu pairs\n", n);
}

template <class T>
void class_rand(gen& g, const std::uint64_t n)
{
    for (std::uint64_t i {0}; i < n; ++i)
    {
        const auto a {g.random_value()};
        const auto b {g.random_value()};
        run_all<T>(a, b, (i & 7) == 0);
    }
}

template <class T>
int drive(const std::string& cls, const std::uint64_t n_random, const std::uint64_t seed)
{
    constexpr auto t {so::int_type_of<T>()};
    gen g {t.is_signed, seed};
    if (cls == "core" || cls == "all")
    {
        class_core<T>(g, 2, 16);
    }
    if (cls == "mul" || cls == "all")
    {
        class_mul<T>(g, 3000, static_cast<int>(n_random));
    }
    if (cls == "div" || cls == "all")
    {
        class_div<T>(g, static_cast<int>(n_random));
    }
    if (cls == "add" || cls == "all")
    {
        class_add<T>(g);
    }
    if constexpr (!t.is_signed)
    {
        if (cls == "shift" || cls == "all")
        {
            class_shift(g);
        }
    }
    if (cls == "rand" || cls == "all")
    {
        class_rand<T>(g, n_random);
    }
    return 0;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::printf("usage: sweep <u|i> <core|mul|div|add|shift|rand|all> [n_random] [seed] [throw_every]\n");
        return 2;
    }
    const std::string ty {argv[1]};
    const std::string cls {argv[2]};
    const std::uint64_t n_random {argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 2000};
    const std::uint64_t seed {argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 1};
    g_throw_every = argc > 5 ? std::strtoull(argv[5], nullptr, 10) : 1;
    if (g_throw_every == 0)
    {
        g_throw_every = 1;
    }
    g_plant = std::getenv("SN_PLANT") != nullptr;
    if (ty == "u")
    {
        drive<u128>(cls, n_random, seed);
    }
    else
    {
        drive<i128>(cls, n_random, seed);
    }
    std::printf("%s %s: cases=%llu violations=%llu\n", ty.c_str(), cls.c_str(),
                static_cast<unsigned long long>(g_cases), static_cast<unsigned long long>(g_violations));
    return g_violations != 0 ? 1 : 0;
}
