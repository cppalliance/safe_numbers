// H5b: bounded_float in constant evaluation vs runtime vs the bare IEEE operation plus range check.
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

enum code_t : int { c_value = 0, c_overflow = 1, c_underflow = 2, c_domain = 3, c_other = 4 };
enum op_t : int { o_add, o_sub, o_mul, o_div, o_cadd, o_csub, o_cmul, o_cdiv, o_under, o_basis, o_cmp, o_eq, o_count };
constexpr const char* op_names[] {"+", "-", "*", "/", "+=", "-=", "*=", "/=", "to underlying", "to_basis", "<=>", "=="};

template <typename U>
using bits_t = std::conditional_t<sizeof(U) == 4, std::uint32_t, std::uint64_t>;

template <typename U>
struct res_t
{
    int code {};
    bits_t<U> bits {};
    constexpr bool operator==(const res_t&) const = default;
};

template <typename BT>
struct traits
{
    using basis = typename BT::basis_type;
    using under = typename basis::basis_type;
    static constexpr under lo {static_cast<under>(std::numeric_limits<BT>::min())};
    static constexpr under hi {static_cast<under>(std::numeric_limits<BT>::max())};
};

template <typename U>
constexpr auto mag(const U x) -> U { return x < U {0} ? -x : x; }

// Reference without evaluating an operation whose IEEE result is not finite
template <typename BT>
constexpr auto ref(const int op, const typename traits<BT>::under a, const typename traits<BT>::under b) -> res_t<typename traits<BT>::under>
{
    using U = typename traits<BT>::under;
    using R = res_t<U>;
    constexpr U mx {std::numeric_limits<U>::max()};
    auto ranged = [](const U v)
    {
        return (v >= traits<BT>::lo && v <= traits<BT>::hi) ? R {c_value, std::bit_cast<bits_t<U>>(v)} : R {c_domain, 0};
    };
    auto inf_code = [](const bool negative) { return R {negative ? c_underflow : c_overflow, 0}; };

    switch (op)
    {
        case o_add: case o_cadd:
            if ((a > U {0}) == (b > U {0}) && mag(a) > mx - mag(b))
            {
                return inf_code(a < U {0});
            }
            return ranged(a + b);
        case o_sub: case o_csub:
            if ((a > U {0}) != (b > U {0}) && b != U {0} && a != U {0} && mag(a) > mx - mag(b))
            {
                return inf_code(a < U {0});
            }
            return ranged(a - b);
        case o_mul: case o_cmul:
            if (mag(b) > U {1} && mag(a) > mx / mag(b))
            {
                return inf_code((a < U {0}) != (b < U {0}));
            }
            return ranged(a * b);
        case o_div: case o_cdiv:
            if (b == U {0})
            {
                return R {c_domain, 0}; // finite / 0 and 0 / 0 are both std::domain_error
            }
            if (mag(b) < U {1} && mag(a) > mx * mag(b))
            {
                return inf_code((a < U {0}) != (b < U {0}));
            }
            return ranged(a / b);
        case o_under: case o_basis:
            return R {c_value, std::bit_cast<bits_t<U>>(a)};
        case o_cmp:
            return R {c_value, static_cast<bits_t<U>>(a < b ? 1 : (a > b ? 3 : 2))};
        case o_eq:
            return R {c_value, static_cast<bits_t<U>>(a == b ? 1 : 0)};
        default:
            return R {c_other, 0};
    }
}

template <typename BT>
constexpr auto lib(const int op, BT a, const BT b) -> res_t<typename traits<BT>::under>
{
    using U = typename traits<BT>::under;
    using R = res_t<U>;
    auto val = [](const BT x) { return R {c_value, std::bit_cast<bits_t<U>>(static_cast<U>(x))}; };
    switch (op)
    {
        case o_add: return val(a + b);
        case o_sub: return val(a - b);
        case o_mul: return val(a * b);
        case o_div: return val(a / b);
        case o_cadd: a += b; return val(a);
        case o_csub: a -= b; return val(a);
        case o_cmul: a *= b; return val(a);
        case o_cdiv: a /= b; return val(a);
        case o_under: return val(a);
        case o_basis: return R {c_value, std::bit_cast<bits_t<U>>(static_cast<U>(a.to_basis()))};
        case o_cmp: return R {c_value, static_cast<bits_t<U>>((a <=> b) < 0 ? 1 : ((a <=> b) > 0 ? 3 : 2))};
        case o_eq: return R {c_value, static_cast<bits_t<U>>(a == b ? 1 : 0)};
        default: return R {c_other, 0};
    }
}

template <typename BT>
auto lib_rt(const int op, const BT a, const BT b) -> res_t<typename traits<BT>::under>
{
    using R = res_t<typename traits<BT>::under>;
    try
    {
        return lib<BT>(op, a, b);
    }
    catch (const std::overflow_error&) { return R {c_overflow, 0}; }
    catch (const std::underflow_error&) { return R {c_underflow, 0}; }
    catch (const std::domain_error&) { return R {c_domain, 0}; }
    catch (...) { return R {c_other, 0}; }
}

constexpr int NVAL {16};

template <typename BT>
constexpr auto values() -> std::array<typename traits<BT>::under, NVAL>
{
    using U = typename traits<BT>::under;
    constexpr U lo {traits<BT>::lo};
    constexpr U hi {traits<BT>::hi};
    std::array<U, NVAL> r {};
    r.fill(lo);
    int n {1};
    auto push = [&r, &n](const U v)
    {
        if (v >= lo && v <= hi && n < NVAL)
        {
            r[static_cast<std::size_t>(n++)] = v;
        }
    };
    push(hi);
    push(lo / U {2} + hi / U {2});
    push(U {0});
    push(-U {0});
    push(U {1});
    push(-U {1});
    push(U {0.5});
    push(U {3});
    push(std::numeric_limits<U>::denorm_min());
    push(-std::numeric_limits<U>::denorm_min());
    push(std::numeric_limits<U>::min());
    push(std::numeric_limits<U>::epsilon());
    push(lo / U {3} * U {2} + hi / U {3});
    push(hi - (hi / U {1024} - lo / U {1024}));
    push(U {1.5});
    return r;
}

constexpr int NCASE {o_count * NVAL * NVAL};

template <typename BT>
constexpr auto ce_table() -> std::array<res_t<typename traits<BT>::under>, NCASE>
{
    const auto vals {values<BT>()};
    std::array<res_t<typename traits<BT>::under>, NCASE> t {};
    for (int idx {}; idx < NCASE; ++idx)
    {
        const int op {idx / (NVAL * NVAL)};
        const auto a {vals[static_cast<std::size_t>((idx / NVAL) % NVAL)]};
        const auto b {vals[static_cast<std::size_t>(idx % NVAL)]};
        const auto expect {ref<BT>(op, a, b)};
        t[static_cast<std::size_t>(idx)] = expect.code == c_value ? lib<BT>(op, BT {a}, BT {b}) : expect;
    }
    return t;
}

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
        if (ref<BT>(idx / (NVAL * NVAL), vals[static_cast<std::size_t>((idx / NVAL) % NVAL)], vals[static_cast<std::size_t>(idx % NVAL)]).code != c_value)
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
        if (ref<BT>(idx / (NVAL * NVAL), vals[static_cast<std::size_t>((idx / NVAL) % NVAL)], vals[static_cast<std::size_t>(idx % NVAL)]).code != c_value)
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
    using U = typename traits<BT>::under;
    static constexpr auto tab {ce_table<BT>()};
    static constexpr auto vals {values<BT>()};
    long bad {};
    long errs {};
    for (int idx {}; idx < NCASE; ++idx)
    {
        const int op {idx / (NVAL * NVAL)};
        const U a {sn::opaque(vals[static_cast<std::size_t>((idx / NVAL) % NVAL)])};
        const U b {sn::opaque(vals[static_cast<std::size_t>(idx % NVAL)])};
        const auto expect {ref<BT>(op, a, b)};
        const auto rt {lib_rt<BT>(op, BT {a}, BT {b})};
        const auto& ce {tab[static_cast<std::size_t>(idx)]};
        ++g_cases;
        errs += expect.code != c_value ? 1 : 0;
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
            std::printf("MISMATCH %s op %s a=%a b=%a: %s (reference %d/%llx, runtime %d/%llx, constant %d/%llx)\n",
                        name, op_names[op], static_cast<double>(a), static_cast<double>(b), why,
                        expect.code, static_cast<unsigned long long>(expect.bits), rt.code, static_cast<unsigned long long>(rt.bits),
                        ce.code, static_cast<unsigned long long>(ce.bits));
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
    std::printf("%-30s cases %d, erroring %ld, mismatches %ld, error probes %ld, constant error probes %ld\n", name, NCASE, errs, bad, pn, pbad);
}

// Conversions that need their own probes
using bf10 = bounded_float<0.0, 10.0>;
using bfbig = bounded_float<-1e300, 1e300>;
using bff = bounded_float<-1.0f, 1.0f>;
static_assert(static_cast<float>(bf10 {2.5}) == 2.5f);
static_assert(static_cast<double>(bff {0.5f}) == 0.5);
static_assert(static_cast<float>(bfbig {1e30}) == 1e30f);
static_assert(static_cast<bounded_float<0.0, 100.0>>(bf10 {7.0}).to_basis() == f64 {7.0});
static_assert(static_cast<bounded_float<0.0f, 100.0f>>(bf10 {7.0}).to_basis() == f32 {7.0f});
static_assert(static_cast<bounded_float<0.0, 100.0>>(bounded_float<0.0f, 10.0f> {7.0f}).to_basis() == f64 {7.0});

template <auto F>
concept ce_probe = requires { typename std::integral_constant<int, ((void)F(), 0)>; };
static_assert(!ce_probe<[] { return static_cast<bounded_float<0.0, 5.0>>(bf10 {7.0}); }>);
static_assert(!ce_probe<[] { return bf10 {11.0}; }>);
static_assert(!ce_probe<[] { return bf10 {std::numeric_limits<double>::quiet_NaN()}; }>);
static_assert(!ce_probe<[] { return bf10 {f64 {std::numeric_limits<double>::quiet_NaN()}}; }>);
static_assert(!ce_probe<[] { return static_cast<float>(bfbig {1e300}); }>);

int main()
{
    run<bounded_float<0.0, 10.0>>("bounded_float<0.0,10.0>");
    run<bounded_float<-1.0f, 1.0f>>("bounded_float<-1.0f,1.0f>");
    run<bounded_float<-1e300, 1e300>>("bounded_float<-1e300,1e300>");
    run<bounded_float<1.0, 2.0>>("bounded_float<1.0,2.0>");
    run<bounded_float<-3.0e38f, 3.0e38f>>("bounded_float<-3e38f,3e38f>");
    run<bounded_float<-5.0, -1.0>>("bounded_float<-5.0,-1.0>");
    run<bounded_float<0.0f, 1.0e-40f>>("bounded_float<0.0f,1e-40f>");
    std::printf("total: cases %ld, mismatches %ld, error probes %ld, constant error probes %ld\n", g_cases, g_bad, g_probes, g_probe_bad);
    return (g_bad != 0 || g_probe_bad != 0) ? 1 : 0;
}
