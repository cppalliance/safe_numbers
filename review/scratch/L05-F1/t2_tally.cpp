// L05-F1 H3/H4: unary minus, ++ and -- (prefix and postfix) on every policy form, all widths;
// strict in children; shifts on handler variants (fallback table row d).

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include "oracle/exit_probe.hpp"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <random>
#include <stdexcept>
#include <string>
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
};

static hstate g {};

static void reset_g()
{
    g.calls = 0;
    g.fallback = 0;
}

template <class T>
static void note(const bsn::error_kind k, const T v)
{
    ++g.calls;
    g.kind = k;
    g.fallback = so::to_z(v);
}

struct rec_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind k, const T v, const char*) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            note(k, v);
        }
        return v;
    }
};

struct const_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind k, const T v, const char*) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            note(k, v);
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
    auto on_error(const bsn::error_kind k, const T v, const char*) const -> T
    {
        note(k, v);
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

static long long n_cases {0};
static long long n_bad {0};

static void bad(const char* tname, const char* form, const big& a, const std::string& what)
{
    ++n_bad;
    {
        std::string f {form};
        const auto p {f.find(" s=")};
        if (p != std::string::npos)
        {
            f = f.substr(0, p);
        }
        ++g_tally[std::string {tname} + " " + f];
    }
    if (n_bad <= 80)
    {
        std::printf("VIOLATION: %s %s a=%s : %s\n", tname, form, a.str().c_str(), what.c_str());
    }
}

struct outc
{
    int exc {0};
    big v {};   // value returned by the expression
    big obj {}; // value of the object afterwards
};

enum class uop
{
    neg,
    preinc,
    postinc,
    predec,
    postdec
};

static const char* uname(const uop u)
{
    switch (u)
    {
        case uop::neg: return "neg";
        case uop::preinc: return "++x";
        case uop::postinc: return "x++";
        case uop::predec: return "--x";
        default: return "x--";
    }
}

template <class T>
static outc run_u(const uop u, const big& a)
{
    outc r {};
    T x {sn::opaque(so::from_z<T>(a))};
    try
    {
        switch (u)
        {
            case uop::neg:
                if constexpr (std::numeric_limits<typename T::basis_type>::is_signed)
                {
                    r.v = so::to_z(-x);
                }
                break;
            case uop::preinc:
            {
                T& ref {++x};
                r.v = so::to_z(ref);
                if (&ref != &x)
                {
                    r.exc = 9;
                }
                break;
            }
            case uop::postinc: r.v = so::to_z(x++); break;
            case uop::predec:
            {
                T& ref {--x};
                r.v = so::to_z(ref);
                if (&ref != &x)
                {
                    r.exc = 9;
                }
                break;
            }
            default: r.v = so::to_z(x--); break;
        }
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
    r.obj = so::to_z(x);
    return r;
}

template <class B>
static void check_unary(const big& a, const bool children)
{
    constexpr int bits {static_cast<int>(sizeof(B) * 8)};
    constexpr bool sgn {std::numeric_limits<B>::is_signed};
    const char* tname {fam<B>::name};
    const big mx {sgn ? (big {1} << (bits - 1)) - 1 : (big {1} << bits) - 1};
    const big mn {sgn ? -(big {1} << (bits - 1)) : big {0}};
    using thr = typename fam<B>::template basic<bsn::throwing>;
    using sat = typename fam<B>::template basic<bsn::saturating>;
    using str = typename fam<B>::template basic<bsn::strict>;
    using rec = typename fam<B>::template basic<rec_h>;
    using cst = typename fam<B>::template basic<const_h>;
    using thh = typename fam<B>::template basic<throw_h>;

    for (const uop u : {uop::neg, uop::preinc, uop::postinc, uop::predec, uop::postdec})
    {
        if (u == uop::neg && !sgn)
        {
            continue;
        }
        // exact
        bool err {};
        big newv {};   // object value after a successful op (for neg: unchanged)
        big retv {};   // returned value on success
        big fallback {};
        big satv {};
        int thr_exc {};
        bsn::error_kind kind {};
        switch (u)
        {
            case uop::neg:
                err = (a == mn);
                newv = a;
                retv = -a;
                fallback = mn;
                satv = mx;
                thr_exc = 3;
                kind = bsn::error_kind::overflow;
                break;
            case uop::preinc:
            case uop::postinc:
                err = (a == mx);
                newv = a + 1;
                retv = (u == uop::preinc) ? big {a + 1} : a;
                fallback = mn;
                satv = mx;
                thr_exc = 1;
                kind = bsn::error_kind::overflow;
                break;
            default:
                err = (a == mn);
                newv = a - 1;
                retv = (u == uop::predec) ? big {a - 1} : a;
                fallback = mx;
                satv = mn;
                thr_exc = 2;
                kind = bsn::error_kind::underflow;
                break;
        }
        const bool is_post {u == uop::postinc || u == uop::postdec};
        const bool is_neg {u == uop::neg};
        const std::string un {uname(u)};

        // throwing
        {
            const auto r {run_u<thr>(u, a)};
            ++n_cases;
            const bool ok {err ? (r.exc == thr_exc && r.obj == a) : (r.exc == 0 && r.v == retv && r.obj == newv)};
            if (!ok)
            {
                bad(tname, ("thr " + un).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " obj " + r.obj.str());
            }
        }
        // saturate
        {
            const auto r {run_u<sat>(u, a)};
            ++n_cases;
            bool ok {};
            if (!err)
            {
                ok = r.exc == 0 && r.v == retv && r.obj == newv;
            }
            else if (is_neg)
            {
                ok = r.exc == 0 && r.v == satv && r.obj == a;
            }
            else
            {
                // stays at the bound; postfix returns the prior value, which is the bound
                ok = r.exc == 0 && r.v == a && r.obj == a;
            }
            if (!ok)
            {
                bad(tname, ("sat " + un).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " obj " + r.obj.str());
            }
        }
        // recording handler
        {
            reset_g();
            const auto r {run_u<rec>(u, a)};
            ++n_cases;
            bool ok {};
            if (!err)
            {
                ok = r.exc == 0 && r.v == retv && r.obj == newv && g.calls == 0;
            }
            else if (is_neg)
            {
                ok = r.exc == 0 && r.v == fallback && r.obj == a && g.calls == 1 && g.kind == kind && g.fallback == fallback;
            }
            else
            {
                ok = r.exc == 0 && r.v == (is_post ? a : fallback) && r.obj == fallback && g.calls == 1 && g.kind == kind && g.fallback == fallback;
            }
            if (!ok)
            {
                bad(tname, ("rec " + un).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " obj " + r.obj.str() + " calls " + std::to_string(g.calls) + " fb " + g.fallback.str());
            }
        }
        // constant handler
        {
            reset_g();
            const auto r {run_u<cst>(u, a)};
            ++n_cases;
            bool ok {};
            if (!err)
            {
                ok = r.exc == 0 && r.v == retv && r.obj == newv && g.calls == 0;
            }
            else if (is_neg)
            {
                ok = r.exc == 0 && r.v == 42 && r.obj == a && g.calls == 1;
            }
            else
            {
                ok = r.exc == 0 && r.v == (is_post ? a : big {42}) && r.obj == 42 && g.calls == 1;
            }
            if (!ok)
            {
                bad(tname, ("const " + un).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " obj " + r.obj.str() + " calls " + std::to_string(g.calls));
            }
        }
        // throwing handler: object unchanged
        {
            reset_g();
            const auto r {run_u<thh>(u, a)};
            ++n_cases;
            const bool ok {err ? (r.exc == 4 && r.obj == a && g.calls == 1) : (r.exc == 0 && r.v == retv && r.obj == newv && g.calls == 0)};
            if (!ok)
            {
                bad(tname, ("throwh " + un).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " obj " + r.obj.str());
            }
        }
        // strict
        if (!err)
        {
            const auto r {run_u<str>(u, a)};
            ++n_cases;
            if (!(r.exc == 0 && r.v == retv && r.obj == newv))
            {
                bad(tname, ("strict " + un).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " obj " + r.obj.str());
            }
        }
        else if (children)
        {
            const auto c {sn::run_in_child([&] { const auto r {run_u<str>(u, a)}; std::printf("returned exc %d v %s\n", r.exc, r.v.str().c_str()); })};
            ++n_cases;
            if (!(c.how == sn::child_end::exited && c.code == EXIT_FAILURE && c.out.empty()))
            {
                bad(tname, ("strict child " + un).c_str(), a, "how " + std::to_string(static_cast<int>(c.how)) + " code " + std::to_string(c.code) + " out " + c.out);
            }
        }
    }
}

// Shifts on handler forms: fallback is lhs << (rhs mod N) truncated, error set per C.UINT.SHL.1
template <class B>
static void check_shift(const big& a, const big& s, const bool children)
{
    constexpr int bits {static_cast<int>(sizeof(B) * 8)};
    const char* tname {fam<B>::name};
    const big mx {(big {1} << bits) - 1};
    using thr = typename fam<B>::template basic<bsn::throwing>;
    using sat = typename fam<B>::template basic<bsn::saturating>;
    using str = typename fam<B>::template basic<bsn::strict>;
    using rec = typename fam<B>::template basic<rec_h>;
    using cst = typename fam<B>::template basic<const_h>;
    using thh = typename fam<B>::template basic<throw_h>;

    int bw {0};
    for (big t {a}; t != 0; t >>= 1)
    {
        ++bw;
    }
    for (const bool left : {true, false})
    {
        const bool err {left ? (big {bw} + s >= bits) : (s >= bits)};
        const unsigned sm {static_cast<unsigned>(big {s % bits})};
        const big fallback {left ? big {(a << sm) & mx} : big {a >> sm}};
        big value {};
        if (!err)
        {
            const unsigned sv {static_cast<unsigned>(s)};
            value = left ? big {a << sv} : big {a >> sv};
        }
        const big satv {left ? mx : big {0}};
        const big wrapped {left ? (s >= bits ? big {0} : big {(a << static_cast<unsigned>(s)) & mx}) : big {0}};
        const std::string ln {left ? "<<" : ">>"};

        const auto run = [&](auto f)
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
        };
        const auto chk = [&](const char* form, const bool ok, const outc& r)
        {
            ++n_cases;
            if (!ok)
            {
                bad(tname, (std::string {form} + " " + ln + " s=" + s.str()).c_str(), a, "exc " + std::to_string(r.exc) + " v " + r.v.str() + " calls " + std::to_string(g.calls) + " fb " + g.fallback.str() + " expected fb " + fallback.str());
            }
        };

        // per form: operator, compound, named functions
        {
            const thr x {sn::opaque(so::from_z<thr>(a))};
            const thr y {sn::opaque(so::from_z<thr>(s))};
            auto r {run([&] { return left ? x << y : x >> y; })};
            chk("thr op", err ? r.exc == 1 : (r.exc == 0 && r.v == value), r);
            auto z {x};
            r = run([&] { if (left) { z <<= y; } else { z >>= y; } return z; });
            chk("thr op=", err ? (r.exc == 1 && so::to_z(z) == a) : (r.exc == 0 && r.v == value), r);
        }
        {
            const sat x {sn::opaque(so::from_z<sat>(a))};
            const sat y {sn::opaque(so::from_z<sat>(s))};
            auto r {run([&] { return left ? x << y : x >> y; })};
            chk("sat op", r.exc == 0 && r.v == (err ? satv : value), r);
            auto z {x};
            r = run([&] { if (left) { z <<= y; } else { z >>= y; } return z; });
            chk("sat op=", r.exc == 0 && r.v == (err ? satv : value), r);
        }
        {
            const rec x {sn::opaque(so::from_z<rec>(a))};
            const rec y {sn::opaque(so::from_z<rec>(s))};
            reset_g();
            auto r {run([&] { return left ? x << y : x >> y; })};
            chk("rec op", err ? (r.exc == 0 && r.v == fallback && g.calls == 1 && g.fallback == fallback && g.kind == bsn::error_kind::overflow) : (r.exc == 0 && r.v == value && g.calls == 0), r);
            reset_g();
            auto z {x};
            r = run([&] { if (left) { z <<= y; } else { z >>= y; } return z; });
            chk("rec op=", err ? (r.exc == 0 && r.v == fallback && g.calls == 1 && g.fallback == fallback) : (r.exc == 0 && r.v == value && g.calls == 0), r);
            // named functions on handler operands: no handler call
            reset_g();
            r = run([&] { return left ? bsn::saturating_shl(x, y) : bsn::saturating_shr(x, y); });
            chk("rec saturating_sh", r.exc == 0 && r.v == (err ? satv : value) && g.calls == 0, r);
            auto flag {false};
            r = run([&] { const auto p {left ? bsn::overflowing_shl(x, y) : bsn::overflowing_shr(x, y)}; flag = p.second; return p.first; });
            chk("rec overflowing_sh", r.exc == 0 && r.v == (err ? wrapped : value) && flag == err && g.calls == 0, r);
            auto engaged {false};
            r = run([&] { const auto p {left ? bsn::checked_shl(x, y) : bsn::checked_shr(x, y)}; engaged = p.has_value(); return engaged ? *p : rec {}; });
            chk("rec checked_sh", r.exc == 0 && engaged == !err && (err || r.v == value) && g.calls == 0, r);
            r = run([&] { return left ? bsn::shl<bsn::overflow_policy::throw_exception>(x, y) : bsn::shr<bsn::overflow_policy::throw_exception>(x, y); });
            chk("rec sh<throw>", (err ? r.exc == 1 : (r.exc == 0 && r.v == value)) && g.calls == 0, r);
            r = run([&] { return left ? bsn::shl<bsn::overflow_policy::saturate>(x, y) : bsn::shr<bsn::overflow_policy::saturate>(x, y); });
            chk("rec sh<saturate>", r.exc == 0 && r.v == (err ? satv : value) && g.calls == 0, r);
        }
        {
            const cst x {sn::opaque(so::from_z<cst>(a))};
            const cst y {sn::opaque(so::from_z<cst>(s))};
            reset_g();
            auto r {run([&] { return left ? x << y : x >> y; })};
            chk("const op", err ? (r.exc == 0 && r.v == 42 && g.calls == 1 && g.fallback == fallback) : (r.exc == 0 && r.v == value && g.calls == 0), r);
        }
        {
            const thh x {sn::opaque(so::from_z<thh>(a))};
            const thh y {sn::opaque(so::from_z<thh>(s))};
            reset_g();
            auto z {x};
            auto r {run([&] { if (left) { z <<= y; } else { z >>= y; } return z; })};
            chk("throwh op=", err ? (r.exc == 4 && so::to_z(z) == a && g.calls == 1) : (r.exc == 0 && r.v == value && g.calls == 0), r);
        }
        {
            const str x {sn::opaque(so::from_z<str>(a))};
            const str y {sn::opaque(so::from_z<str>(s))};
            if (!err)
            {
                auto r {run([&] { return left ? x << y : x >> y; })};
                chk("strict op", r.exc == 0 && r.v == value, r);
                // named functions on strict operands
                r = run([&] { return left ? bsn::saturating_shl(x, y) : bsn::saturating_shr(x, y); });
                chk("strict saturating_sh", r.exc == 0 && r.v == value, r);
            }
            else
            {
                // named non-strict functions must not exit on strict operands
                auto r {run([&] { return left ? bsn::saturating_shl(x, y) : bsn::saturating_shr(x, y); })};
                chk("strict saturating_sh", r.exc == 0 && r.v == satv, r);
                auto engaged {true};
                r = run([&] { const auto p {left ? bsn::checked_shl(x, y) : bsn::checked_shr(x, y)}; engaged = p.has_value(); return engaged ? *p : str {}; });
                chk("strict checked_sh", r.exc == 0 && !engaged, r);
                if (children)
                {
                    const auto c {sn::run_in_child([&] { const auto q {left ? x << y : x >> y}; std::printf("returned %s\n", so::to_z(q).str().c_str()); })};
                    ++n_cases;
                    if (!(c.how == sn::child_end::exited && c.code == EXIT_FAILURE && c.out.empty()))
                    {
                        bad(tname, ("strict child " + ln).c_str(), a, "how " + std::to_string(static_cast<int>(c.how)) + " out " + c.out);
                    }
                }
            }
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
    const std::vector<big> bases {mn, mx, big {0}, h, big {-h}, big {mx / 2}, big {mn / 2}, big {h * 3}};
    for (const big& base : bases)
    {
        for (int d {-2}; d <= 2; ++d)
        {
            c.push_back(base + d);
        }
    }
    for (int k {0}; k < bits; ++k)
    {
        c.push_back(big {1} << k);
        c.push_back((big {1} << k) - 1);
        c.push_back((big {1} << k) + 1);
    }
    std::mt19937_64 rng {777U + static_cast<unsigned>(bits)};
    for (int i {0}; i < 16; ++i)
    {
        big v {rng()};
        v = (v << 64) + big {rng()};
        v &= (big {1} << (1 + static_cast<int>(rng() % static_cast<unsigned>(bits)))) - 1;
        c.push_back(v);
    }
    std::vector<big> out {};
    for (const auto& v : c)
    {
        if (v >= mn && v <= mx)
        {
            out.push_back(v);
        }
    }
    return out;
}

template <class B>
static void run_type(const bool children)
{
    constexpr int bits {static_cast<int>(sizeof(B) * 8)};
    const auto e {edges<B>()};
    const auto before {n_cases};
    for (const auto& a : e)
    {
        check_unary<B>(a, children);
    }
    if constexpr (!std::numeric_limits<B>::is_signed)
    {
        const big mx {(big {1} << bits) - 1};
        std::vector<big> amounts {};
        for (int s {0}; s <= 2 * bits + 1; ++s)
        {
            amounts.push_back(big {s});
        }
        const std::vector<big> large {big {255}, big {256}, big {257}, big {65535}, big {65536}, big {1} << 31, big {1} << 32, (big {1} << 32) + 1, big {1} << 63, big {1} << 64, (big {1} << 64) + 3, (big {1} << 64) + 64, big {1} << 127, mx, big {mx - 1}, big {(big {1} << 32) + 5}, big {(big {1} << 16) + 5}, big {(big {1} << 8) + 5}};
        for (const big& s : large)
        {
            amounts.push_back(s);
        }
        int child_budget {0};
        for (const auto& a : e)
        {
            for (const auto& s : amounts)
            {
                if (s <= mx)
                {
                    const bool ch {children && child_budget < 60 && (static_cast<unsigned>(big {(a + s) % 7}) == 0U)};
                    if (ch)
                    {
                        ++child_budget;
                    }
                    check_shift<B>(a, s, ch);
                }
            }
        }
    }
    std::printf("%s: %zu values, %lld cases\n", fam<B>::name, e.size(), n_cases - before);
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
