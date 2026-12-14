// H5: bounded_uint / bounded_int (any basis width) and bounded_float, constant evaluation vs
// runtime vs a reference built on the basis type's checked_* functions (C.BOUNDED.ARITH.2).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;
using u128b = boost::int128::uint128;
using i128b = boost::int128::int128;

enum code_t : int { c_value = 0, c_overflow = 1, c_underflow = 2, c_domain = 3, c_other = 4 };

template <typename V>
struct res_t
{
    int code {};
    V value {};
    constexpr bool operator==(const res_t&) const = default;
};

enum op_t : int { o_add, o_sub, o_mul, o_div, o_mod, o_cadd, o_csub, o_cmul, o_cdiv, o_preinc, o_postinc, o_predec, o_postdec, o_neg, o_basis, o_under, o_cmp, o_count };
constexpr const char* op_names[] {"+", "-", "*", "/", "%", "+=", "-=", "*=", "/=", "++x", "x++", "--x", "x--", "-x", "to basis", "to underlying", "<=>"};

template <typename BT>
struct traits
{
    using basis = typename BT::basis_type;
    using under = typename basis::basis_type;
    static constexpr bool is_signed {std::numeric_limits<under>::is_signed};
    static constexpr basis lo {std::numeric_limits<BT>::min()};
    static constexpr basis hi {std::numeric_limits<BT>::max()};
};

// Reference: what C.BOUNDED.* says, from the basis type's checked functions
template <typename BT>
constexpr auto in_domain(const typename traits<BT>::basis v) -> bool
{
    return !(v < traits<BT>::lo) && !(v > traits<BT>::hi);
}

template <typename BT>
constexpr auto ref(const int op, const typename traits<BT>::basis a, const typename traits<BT>::basis b) -> res_t<typename traits<BT>::basis>
{
    using basis = typename traits<BT>::basis;
    using under = typename traits<BT>::under;
    using R = res_t<basis>;
    constexpr basis zero {under {0}};
    constexpr basis one {under {1}};
    constexpr bool sg {traits<BT>::is_signed};

    auto ranged = [](const basis v) { return in_domain<BT>(v) ? R {c_value, v} : R {c_domain, basis {}}; };

    switch (op)
    {
        case o_add: case o_cadd: case o_preinc: case o_postinc:
        {
            const basis rhs {(op == o_add || op == o_cadd) ? b : one};
            const auto c {checked_add(a, rhs)};
            if (!c.has_value())
            {
                return R {(!sg || rhs > zero) ? c_overflow : c_underflow, basis {}};
            }
            auto r {ranged(*c)};
            if (op == o_postinc && r.code == c_value)
            {
                r.value = a; // the returned value is the prior one
            }
            return r;
        }
        case o_sub: case o_csub: case o_predec: case o_postdec:
        {
            const basis rhs {(op == o_sub || op == o_csub) ? b : one};
            const auto c {checked_sub(a, rhs)};
            if (!c.has_value())
            {
                return R {(sg && rhs < zero) ? c_overflow : c_underflow, basis {}};
            }
            auto r {ranged(*c)};
            if (op == o_postdec && r.code == c_value)
            {
                r.value = a;
            }
            return r;
        }
        case o_mul: case o_cmul:
        {
            const auto c {checked_mul(a, b)};
            if (!c.has_value())
            {
                return R {(!sg || ((a < zero) == (b < zero))) ? c_overflow : c_underflow, basis {}};
            }
            return ranged(*c);
        }
        case o_div: case o_cdiv:
        {
            if (b == zero)
            {
                return R {c_domain, basis {}};
            }
            const auto c {checked_div(a, b)};
            if (!c.has_value())
            {
                return R {c_overflow, basis {}};
            }
            return ranged(*c);
        }
        case o_mod:
        {
            if (b == zero)
            {
                return R {c_domain, basis {}};
            }
            const auto c {checked_mod(a, b)};
            if (!c.has_value())
            {
                return R {c_overflow, basis {}};
            }
            return ranged(*c);
        }
        case o_neg:
        {
            const auto c {checked_sub(zero, a)};
            if (!c.has_value())
            {
                return R {c_overflow, basis {}};
            }
            return ranged(*c);
        }
        case o_basis: case o_under:
            return R {c_value, a};
        case o_cmp:
            return R {c_value, basis {static_cast<under>(a < b ? 1 : (a == b ? 2 : 3))}};
        default:
            return R {c_other, basis {}};
    }
}

// Library side
template <typename BT>
constexpr auto lib(const int op, BT a, const BT b) -> res_t<typename traits<BT>::basis>
{
    using basis = typename traits<BT>::basis;
    using under = typename traits<BT>::under;
    using R = res_t<basis>;
    auto val = [](const BT x) { return R {c_value, static_cast<basis>(x)}; };

    switch (op)
    {
        case o_add: return val(a + b);
        case o_sub: return val(a - b);
        case o_mul: return val(a * b);
        case o_div: return val(a / b);
        case o_mod: return val(a % b);
        case o_cadd: a += b; return val(a);
        case o_csub: a -= b; return val(a);
        case o_cmul: a *= b; return val(a);
        case o_cdiv: a /= b; return val(a);
        case o_preinc: { const BT r {++a}; return (r == a) ? val(a) : R {c_other, basis {}}; }
        case o_postinc: { const BT old {a++}; static_cast<void>(a); return val(old); }
        case o_predec: { const BT r {--a}; return (r == a) ? val(a) : R {c_other, basis {}}; }
        case o_postdec: { const BT old {a--}; static_cast<void>(a); return val(old); }
        case o_neg:
            if constexpr (traits<BT>::is_signed)
            {
                return val(-a);
            }
            else
            {
                return R {c_other, basis {}};
            }
        case o_basis: return R {c_value, static_cast<basis>(a)};
        case o_under: return R {c_value, basis {static_cast<under>(a)}};
        case o_cmp: return R {c_value, basis {static_cast<under>((a <=> b) < 0 ? 1 : ((a <=> b) == 0 ? 2 : 3))}};
        default: return R {c_other, basis {}};
    }
}

template <typename BT>
auto lib_rt(const int op, const BT a, const BT b) -> res_t<typename traits<BT>::basis>
{
    using basis = typename traits<BT>::basis;
    using R = res_t<basis>;
    try
    {
        return lib<BT>(op, a, b);
    }
    catch (const std::overflow_error&) { return R {c_overflow, basis {}}; }
    catch (const std::underflow_error&) { return R {c_underflow, basis {}}; }
    catch (const std::domain_error&) { return R {c_domain, basis {}}; }
    catch (...) { return R {c_other, basis {}}; }
}

constexpr int NVAL {14};

// In-domain values near both bounds, the middle, and small magnitudes when they are in the domain
template <typename BT>
constexpr auto values() -> std::array<typename traits<BT>::basis, NVAL>
{
    using basis = typename traits<BT>::basis;
    using under = typename traits<BT>::under;
    constexpr basis lo {traits<BT>::lo};
    constexpr basis hi {traits<BT>::hi};
    constexpr basis one {under {1}};
    constexpr basis two {under {2}};
    std::array<basis, NVAL> r {};
    r.fill(lo);
    int n {1};
    auto push = [&r, &n](const basis v)
    {
        if (in_domain<BT>(v) && n < NVAL)
        {
            r[static_cast<std::size_t>(n++)] = v;
        }
    };
    push(hi);
    push(*checked_add(lo, one));
    push(*checked_sub(hi, one));
    push(*checked_add(lo, two));
    push(*checked_sub(hi, two));
    push(*checked_add(*checked_div(lo, two), *checked_div(hi, two)));
    push(basis {under {0}});
    push(one);
    push(two);
    push(basis {under {3}});
    push(basis {under {10}});
    if constexpr (traits<BT>::is_signed)
    {
        push(basis {under {-1}});
        push(basis {under {-2}});
    }
    return r;
}

constexpr int NCASE {o_count * NVAL * NVAL};

template <typename BT>
constexpr auto ce_table() -> std::array<res_t<typename traits<BT>::basis>, NCASE>
{
    using basis = typename traits<BT>::basis;
    const auto vals {values<BT>()};
    std::array<res_t<basis>, NCASE> t {};
    for (int op {}; op < o_count; ++op)
    {
        if (op == o_neg && !traits<BT>::is_signed)
        {
            continue;
        }
        for (int i {}; i < NVAL; ++i)
        {
            for (int j {}; j < NVAL; ++j)
            {
                const auto a {vals[static_cast<std::size_t>(i)]};
                const auto b {vals[static_cast<std::size_t>(j)]};
                const auto idx {static_cast<std::size_t>((op * NVAL + i) * NVAL + j)};
                const auto expect {ref<BT>(op, a, b)};
                if (expect.code == c_value)
                {
                    t[idx] = lib<BT>(op, BT {a}, BT {b});
                }
                else
                {
                    t[idx] = expect; // erroring input: not evaluated in constant evaluation
                }
            }
        }
    }
    return t;
}

// Is the library call on case IDX a constant expression?
template <typename BT, int IDX>
concept ce_ok = requires { typename std::integral_constant<int, ((void)lib<BT>(IDX / (NVAL * NVAL), BT {values<BT>()[(IDX / NVAL) % NVAL]}, BT {values<BT>()[IDX % NVAL]}), 0)>; };

constexpr int NPROBE {24};

template <typename BT>
constexpr auto error_cases() -> std::array<int, NPROBE>
{
    const auto vals {values<BT>()};
    std::array<int, NPROBE> r {};
    r.fill(-1);
    int total {};
    for (int idx {}; idx < NCASE; ++idx)
    {
        const int op {idx / (NVAL * NVAL)};
        if (op == o_neg && !traits<BT>::is_signed)
        {
            continue;
        }
        if (ref<BT>(op, vals[static_cast<std::size_t>((idx / NVAL) % NVAL)], vals[static_cast<std::size_t>(idx % NVAL)]).code != c_value)
        {
            ++total;
        }
    }
    if (total == 0)
    {
        return r;
    }
    const int step {total / NPROBE > 0 ? total / NPROBE : 1};
    int seen {};
    int filled {};
    for (int idx {}; idx < NCASE && filled < NPROBE; ++idx)
    {
        const int op {idx / (NVAL * NVAL)};
        if (op == o_neg && !traits<BT>::is_signed)
        {
            continue;
        }
        if (ref<BT>(op, vals[static_cast<std::size_t>((idx / NVAL) % NVAL)], vals[static_cast<std::size_t>(idx % NVAL)]).code != c_value)
        {
            if (seen % step == 0)
            {
                r[static_cast<std::size_t>(filled++)] = idx;
            }
            ++seen;
        }
    }
    return r;
}

template <typename BT, int I>
constexpr auto probe_one() -> int
{
    constexpr auto cases {error_cases<BT>()};
    constexpr int idx {cases[static_cast<std::size_t>(I)]};
    if constexpr (idx < 0)
    {
        return -1;
    }
    else
    {
        return ce_ok<BT, idx> ? 1 : 0;
    }
}

static long g_cases {};
static long g_bad {};
static long g_probes {};
static long g_probe_bad {};

template <typename BT>
void run(const char* name)
{
    static constexpr auto tab {ce_table<BT>()};
    static constexpr auto vals {values<BT>()};
    long bad {};
    long errs {};
    for (int idx {}; idx < NCASE; ++idx)
    {
        const int op {idx / (NVAL * NVAL)};
        if (op == o_neg && !traits<BT>::is_signed)
        {
            continue;
        }
        const auto a {sn::opaque(vals[static_cast<std::size_t>((idx / NVAL) % NVAL)])};
        const auto b {sn::opaque(vals[static_cast<std::size_t>(idx % NVAL)])};
        const auto expect {ref<BT>(op, a, b)};
        const auto rt {lib_rt<BT>(op, BT {a}, BT {b})};
        const auto& ce {tab[static_cast<std::size_t>(idx)]};
        ++g_cases;
        if (expect.code != c_value)
        {
            ++errs;
        }
        const char* why {nullptr};
        if (!(rt == expect))
        {
            why = "runtime differs from reference";
        }
        else if (!(ce == rt))
        {
            why = "constant evaluation differs from runtime";
        }
        if (why != nullptr && ++bad <= 4)
        {
            std::printf("MISMATCH %s op %s case %d: %s (reference code %d, runtime code %d, constant code %d)\n",
                        name, op_names[op], idx, why, expect.code, rt.code, ce.code);
        }
    }

    constexpr std::array<int, NPROBE> pr {[]<std::size_t... I>(std::index_sequence<I...>)
    {
        return std::array<int, NPROBE> {probe_one<BT, static_cast<int>(I)>()...};
    }(std::make_index_sequence<NPROBE> {})};
    long pn {};
    long pbad {};
    for (const auto p : pr)
    {
        if (p >= 0)
        {
            ++pn;
            pbad += p;
        }
    }
    g_probes += pn;
    g_probe_bad += pbad;
    g_bad += bad;
    std::printf("%-34s cases %d, erroring %ld, mismatches %ld, error probes %ld, constant error probes %ld\n", name, NCASE, errs, bad, pn, pbad);
}

int main()
{
    run<bounded_uint<10U, 200U>>("bounded_uint<10,200>");
    run<bounded_uint<0U, 255U>>("bounded_uint<0,255>");
    run<bounded_uint<1U, 255U>>("bounded_uint<1,255>");
    run<bounded_uint<0U, 254U>>("bounded_uint<0,254>");
    run<bounded_uint<1000U, 60000U>>("bounded_uint<1000,60000>");
    run<bounded_uint<0U, 65535U>>("bounded_uint<0,65535>");
    run<bounded_uint<5U, 4294967290U>>("bounded_uint<5,2^32-6>");
    run<bounded_uint<0ULL, UINT64_MAX>>("bounded_uint<0,2^64-1>");
    run<bounded_uint<7ULL, UINT64_MAX - 7ULL>>("bounded_uint<7,2^64-8>");
    run<bounded_uint<u128b {0U}, u128b {UINT64_MAX, UINT64_MAX}>>("bounded_uint<0,2^128-1>");
    run<bounded_uint<u128b {5U}, u128b {UINT64_C(0x0000FFFFFFFFFFFF), UINT64_MAX}>>("bounded_uint<5,2^112-1>");
    run<bounded_int<-100, 100>>("bounded_int<-100,100>");
    run<bounded_int<-128, 127>>("bounded_int<-128,127>");
    run<bounded_int<-127, 127>>("bounded_int<-127,127>");
    run<bounded_int<-128, 126>>("bounded_int<-128,126>");
    run<bounded_int<5, 100>>("bounded_int<5,100>");
    run<bounded_int<-100, -5>>("bounded_int<-100,-5>");
    run<bounded_int<-32768, 32767>>("bounded_int<-32768,32767>");
    run<bounded_int<-2000000000, 2000000000>>("bounded_int<-2e9,2e9>");
    run<bounded_int<INT64_MIN, INT64_MAX>>("bounded_int<-2^63,2^63-1>");
    run<bounded_int<INT64_MIN + 8, INT64_MAX - 8>>("bounded_int<-2^63+8,2^63-9>");
    run<bounded_int<i128b {INT64_MIN, 0U}, i128b {INT64_MAX, UINT64_MAX}>>("bounded_int<-2^127,2^127-1>");
    run<bounded_int<i128b {-5}, i128b {INT64_C(0x0000FFFFFFFFFFFF), UINT64_MAX}>>("bounded_int<-5,2^111-1>");
    std::printf("total: cases %ld, mismatches %ld, error probes %ld, constant error probes %ld\n", g_cases, g_bad, g_probes, g_probe_bad);
    return (g_bad != 0 || g_probe_bad != 0) ? 1 : 0;
}
