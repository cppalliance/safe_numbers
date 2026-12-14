// L08-F1: integer simd::vec against the scalar loop. Build with -DBASIS=std::uint8_t (etc).
// Optional: -DNS_SET=1 (small N set), -DPOOL_CAP=n

#include "drv.hpp"

#ifndef BASIS
#  define BASIS std::uint8_t
#endif

using B = BASIS;
constexpr bool is_signed_basis {std::is_signed_v<B>};

template <auto P>
using elem_t = std::conditional_t<std::is_signed_v<B>,
                                  bsn::detail::signed_integer_basis<std::conditional_t<std::is_signed_v<B>, B, std::int8_t>, P>,
                                  bsn::detail::unsigned_integer_basis<std::conditional_t<std::is_signed_v<B>, std::uint8_t, B>, P>>;

using T_throw = elem_t<bsn::overflow_policy::throw_exception>;
using T_sat = elem_t<bsn::overflow_policy::saturate>;
using T_strict = elem_t<bsn::overflow_policy::strict>;
using T_hand = elem_t<drv::sent_h{}>;

#define L2(expr) [](const auto& a, const auto& b) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; return expr; }
#define L2M(stmts) [](auto a, const auto& b) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; stmts; }

using pair_t = std::pair<B, B>;

static auto make_pool() -> std::vector<pair_t>
{
    std::vector<pair_t> pool {};
    drv::rng r {0x1234ABCDULL + sizeof(B) * 7U + (is_signed_basis ? 1U : 0U)};
    using U = std::make_unsigned_t<B>;

    if constexpr (sizeof(B) == 1)
    {
        for (unsigned x {}; x < 256U; ++x)
        {
            for (unsigned y {}; y < 256U; ++y)
            {
                pool.emplace_back(static_cast<B>(static_cast<U>(x)), static_cast<B>(static_cast<U>(y)));
            }
        }
    }
    else
    {
        static constexpr auto e {sn::edges::int_edges<B>()};
        for (std::size_t i {}; i < e.n; ++i)
        {
            for (std::size_t j {}; j < e.n; ++j)
            {
                pool.emplace_back(e.v[i], e.v[j]);
            }
        }

        const auto rnd {[&r]() -> B
        {
            const auto raw {r.next()};
            const auto width {static_cast<unsigned>(r.next() % (sizeof(B) * 8U + 1U))};
            auto v {static_cast<U>(width == 0U ? 0U : (raw >> (64U - width)))};
            if (is_signed_basis && (r.next() & 1U) != 0U)
            {
                v = static_cast<U>(U{0} - v);
            }
            return static_cast<B>(v);
        }};

        for (int i {}; i < 60000; ++i)
        {
            pool.emplace_back(rnd(), rnd());
        }

        // Shift pairs: every bit width against small counts
        if constexpr (!is_signed_basis)
        {
            constexpr auto digits {static_cast<unsigned>(sizeof(B) * 8U)};
            for (unsigned w {}; w <= digits; ++w)
            {
                for (unsigned c {}; c <= digits + 2U; ++c)
                {
                    const auto top {w == 0U ? U{0} : static_cast<U>(U{1} << (w - 1U))};
                    const auto all {w == 0U ? U{0} : static_cast<U>(top | static_cast<U>(top - 1U))};
                    pool.emplace_back(static_cast<B>(top), static_cast<B>(c));
                    pool.emplace_back(static_cast<B>(all), static_cast<B>(c));
                    pool.emplace_back(static_cast<B>(top | static_cast<U>(r.next() & (top - 1U))), static_cast<B>(c));
                }
                pool.emplace_back(static_cast<B>(w == 0U ? 0U : (U{1} << (w - 1U))), std::numeric_limits<B>::max());
            }
        }
    }

    // Deterministic shuffle
    for (std::size_t i {pool.size()}; i > 1U; --i)
    {
        std::swap(pool[i - 1U], pool[r.next() % i]);
    }

#ifdef POOL_CAP
    if (pool.size() > POOL_CAP && sizeof(B) != 1)
    {
        pool.resize(POOL_CAP);
    }
#endif

    return pool;
}

template <int N>
using input_t = std::pair<std::array<B, static_cast<std::size_t>(N)>, std::array<B, static_cast<std::size_t>(N)>>;

template <int N>
auto make_inputs(const std::vector<pair_t>& pool) -> std::vector<input_t<N>>
{
    std::vector<input_t<N>> in {};
    drv::rng r {0xFEEDULL + static_cast<std::uint64_t>(N)};
    constexpr auto n {static_cast<std::size_t>(N)};

    // Packed: consecutive pool entries
#ifndef PACK_CAP
#  define PACK_CAP 40000U
#endif
#ifndef SOLO_CAP
#  define SOLO_CAP 6000U
#endif
#ifndef DUO_CAP
#  define DUO_CAP 3000U
#endif
    const auto packed_cap {sizeof(B) == 1 ? pool.size() : std::min<std::size_t>(pool.size(), PACK_CAP)};
    for (std::size_t k {}; k + n <= packed_cap; k += n)
    {
        input_t<N> x {};
        for (std::size_t i {}; i < n; ++i)
        {
            x.first[i] = pool[k + i].first;
            x.second[i] = pool[k + i].second;
        }
        in.push_back(x);
    }

    // Solo: one pool pair among benign lanes
    for (std::size_t k {}; k < SOLO_CAP; ++k)
    {
        input_t<N> x {};
        x.first.fill(static_cast<B>(1));
        x.second.fill(static_cast<B>(1));
        const auto& p {pool[r.next() % pool.size()]};
        const auto lane {r.next() % n};
        x.first[lane] = p.first;
        x.second[lane] = p.second;
        in.push_back(x);
    }

    // Duo: two pool pairs among small lanes
    for (std::size_t k {}; k < DUO_CAP; ++k)
    {
        input_t<N> x {};
        for (std::size_t i {}; i < n; ++i)
        {
            x.first[i] = static_cast<B>(1U + r.next() % 3U);
            x.second[i] = static_cast<B>(1U + r.next() % 3U);
        }
        for (int t {}; t < 2; ++t)
        {
            const auto& p {pool[r.next() % pool.size()]};
            const auto lane {r.next() % n};
            x.first[lane] = p.first;
            x.second[lane] = p.second;
        }
        in.push_back(x);
    }

    return in;
}

// True when the scalar loop of f over the throwing type finishes without an exception
template <int N, class F>
auto lanes_ok(const input_t<N>& x, F f) -> bool
{
    try
    {
        for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
        {
            static_cast<void>(f(T_throw{x.first[i]}, T_throw{x.second[i]}));
        }
    }
    catch (...)
    {
        return false;
    }

    return true;
}

template <int N, class F>
auto only_ok(const std::vector<input_t<N>>& in, F f) -> std::vector<input_t<N>>
{
    std::vector<input_t<N>> out {};
    for (const auto& x : in)
    {
        if (lanes_ok<N>(x, f))
        {
            out.push_back(x);
        }
    }
    return out;
}

// Operators and members of the element type's own policy. For strict, 'in' holds only inputs that do not fail.
template <class T, int N>
void type_ops(const char* tn, const std::vector<input_t<N>>& in, const bool strict)
{
    using drv::check2;

#define OPS_GUARD(name, guard, expr_lambda) \
    do { if (strict) { const auto ok {only_ok<N>(in, guard)}; check2<T, N>(name, tn, ok, expr_lambda); } else { check2<T, N>(name, tn, in, expr_lambda); } } while (false)

    OPS_GUARD("a + b", L2(a + b), L2(a + b));
    OPS_GUARD("a - b", L2(a - b), L2(a - b));
    OPS_GUARD("a * b", L2(a * b), L2(a * b));
    OPS_GUARD("a / b", L2(a / b), L2(a / b));
    OPS_GUARD("a % b", L2(a % b), L2(a % b));
    OPS_GUARD("a += b", L2(a + b), L2M(a += b; return a));
    OPS_GUARD("a -= b", L2(a - b), L2M(a -= b; return a));
    OPS_GUARD("a *= b", L2(a * b), L2M(a *= b; return a));
    OPS_GUARD("a /= b", L2(a / b), L2M(a /= b; return a));
    OPS_GUARD("a %= b", L2(a % b), L2M(a %= b; return a));
    OPS_GUARD("++a", L2M(static_cast<void>(b); ++a; return a), L2M(static_cast<void>(b); ++a; return a));
    OPS_GUARD("a++ old", L2M(static_cast<void>(b); ++a; return a), L2M(static_cast<void>(b); const auto old {a++}; return old));
    OPS_GUARD("a++ new", L2M(static_cast<void>(b); ++a; return a), L2M(static_cast<void>(b); a++; return a));
    OPS_GUARD("--a", L2M(static_cast<void>(b); --a; return a), L2M(static_cast<void>(b); --a; return a));
    OPS_GUARD("a-- old", L2M(static_cast<void>(b); --a; return a), L2M(static_cast<void>(b); const auto old {a--}; return old));
    OPS_GUARD("a-- new", L2M(static_cast<void>(b); --a; return a), L2M(static_cast<void>(b); a--; return a));
    check2<T, N>("+a", tn, in, L2(+a));

    if constexpr (is_signed_basis)
    {
        OPS_GUARD("-a", L2(-a), L2(-a));
    }
    else
    {
        OPS_GUARD("a << b", L2(a << b), L2(a << b));
        OPS_GUARD("a >> b", L2(a >> b), L2(a >> b));
        OPS_GUARD("a <<= b", L2(a << b), L2M(a <<= b; return a));
        OPS_GUARD("a >>= b", L2(a >> b), L2M(a >>= b; return a));
        check2<T, N>("a & b", tn, in, L2(a & b));
        check2<T, N>("a | b", tn, in, L2(a | b));
        check2<T, N>("a ^ b", tn, in, L2(a ^ b));
        check2<T, N>("~a", tn, in, L2(~a));
        check2<T, N>("a &= b", tn, in, L2M(a &= b; return a));
        check2<T, N>("a |= b", tn, in, L2M(a |= b; return a));
        check2<T, N>("a ^= b", tn, in, L2M(a ^= b; return a));
    }

    check2<T, N>("a == b", tn, in, L2(a == b));
    check2<T, N>("a != b", tn, in, L2(a != b));
    check2<T, N>("a < b", tn, in, L2(a < b));
    check2<T, N>("a <= b", tn, in, L2(a <= b));
    check2<T, N>("a > b", tn, in, L2(a > b));
    check2<T, N>("a >= b", tn, in, L2(a >= b));

    check2<T, N>("min", tn, in, L2(simd::min(a, b)), L2(std::min(a, b)));
    check2<T, N>("max", tn, in, L2(simd::max(a, b)), L2(std::max(a, b)));
    check2<T, N>("select(a<b,a,b)", tn, in, L2(simd::select(a < b, a, b)), L2(a < b ? a : b));
    check2<T, N>("select(a>=b,b,a)", tn, in, L2(simd::select(a >= b, b, a)), L2(a >= b ? b : a));
    check2<T, N>("clamp(a,min(b,7),max(b,7))", tn, in,
                 [](const auto& a, const auto& b)
                 {
                     using V = std::remove_cvref_t<decltype(a)>;
                     const V k {typename V::value_type{static_cast<typename V::basis_type>(7)}};
                     return simd::clamp(a, simd::min(b, k), simd::max(b, k));
                 },
                 [](const auto& a, const auto& b)
                 {
                     using S = std::remove_cvref_t<decltype(a)>;
                     const S k {static_cast<typename S::basis_type>(7)};
                     return std::clamp(a, std::min(b, k), std::max(b, k));
                 });

#undef OPS_GUARD
}

// Free function families: they carry their own policy, whatever the element's
template <class T, int N>
void family_ops(const char* tn, const std::vector<input_t<N>>& in)
{
    using drv::check2;
    using op = bsn::overflow_policy;

    check2<T, N>("saturating_add", tn, in, L2(saturating_add(a, b)));
    check2<T, N>("saturating_sub", tn, in, L2(saturating_sub(a, b)));
    check2<T, N>("saturating_mul", tn, in, L2(saturating_mul(a, b)));
    check2<T, N>("saturating_div", tn, in, L2(saturating_div(a, b)));
    check2<T, N>("saturating_mod", tn, in, L2(saturating_mod(a, b)));
    check2<T, N>("overflowing_add", tn, in, L2(overflowing_add(a, b)));
    check2<T, N>("overflowing_sub", tn, in, L2(overflowing_sub(a, b)));
    check2<T, N>("overflowing_mul", tn, in, L2(overflowing_mul(a, b)));
    check2<T, N>("overflowing_div", tn, in, L2(overflowing_div(a, b)));
    check2<T, N>("overflowing_mod", tn, in, L2(overflowing_mod(a, b)));
    check2<T, N>("checked_add", tn, in, L2(checked_add(a, b)));
    check2<T, N>("checked_sub", tn, in, L2(checked_sub(a, b)));
    check2<T, N>("checked_mul", tn, in, L2(checked_mul(a, b)));
    check2<T, N>("checked_div", tn, in, L2(checked_div(a, b)));
    check2<T, N>("checked_mod", tn, in, L2(checked_mod(a, b)));

    check2<T, N>("add<throw>", tn, in, L2(add<op::throw_exception>(a, b)));
    check2<T, N>("sub<throw>", tn, in, L2(sub<op::throw_exception>(a, b)));
    check2<T, N>("mul<throw>", tn, in, L2(mul<op::throw_exception>(a, b)));
    check2<T, N>("div<throw>", tn, in, L2(div<op::throw_exception>(a, b)));
    check2<T, N>("mod<throw>", tn, in, L2(mod<op::throw_exception>(a, b)));
    check2<T, N>("add<sat>", tn, in, L2(add<op::saturate>(a, b)));
    check2<T, N>("sub<sat>", tn, in, L2(sub<op::saturate>(a, b)));
    check2<T, N>("mul<sat>", tn, in, L2(mul<op::saturate>(a, b)));
    check2<T, N>("div<sat>", tn, in, L2(div<op::saturate>(a, b)));
    check2<T, N>("mod<sat>", tn, in, L2(mod<op::saturate>(a, b)));
    check2<T, N>("add<tuple>", tn, in, L2(add<op::overflow_tuple>(a, b)));
    check2<T, N>("sub<tuple>", tn, in, L2(sub<op::overflow_tuple>(a, b)));
    check2<T, N>("mul<tuple>", tn, in, L2(mul<op::overflow_tuple>(a, b)));
    check2<T, N>("div<tuple>", tn, in, L2(div<op::overflow_tuple>(a, b)));
    check2<T, N>("mod<tuple>", tn, in, L2(mod<op::overflow_tuple>(a, b)));
    check2<T, N>("add<checked>", tn, in, L2(add<op::checked>(a, b)));
    check2<T, N>("sub<checked>", tn, in, L2(sub<op::checked>(a, b)));
    check2<T, N>("mul<checked>", tn, in, L2(mul<op::checked>(a, b)));
    check2<T, N>("div<checked>", tn, in, L2(div<op::checked>(a, b)));
    check2<T, N>("mod<checked>", tn, in, L2(mod<op::checked>(a, b)));

    // strict_* exit on error, so they only see inputs that do not fail
    {
        const auto ok_add {only_ok<N>(in, L2(a + b))};
        const auto ok_sub {only_ok<N>(in, L2(a - b))};
        const auto ok_mul {only_ok<N>(in, L2(a * b))};
        const auto ok_div {only_ok<N>(in, L2(a / b))};
        check2<T, N>("strict_add", tn, ok_add, L2(strict_add(a, b)));
        check2<T, N>("strict_sub", tn, ok_sub, L2(strict_sub(a, b)));
        check2<T, N>("strict_mul", tn, ok_mul, L2(strict_mul(a, b)));
        check2<T, N>("strict_div", tn, ok_div, L2(strict_div(a, b)));
        check2<T, N>("strict_mod", tn, ok_div, L2(strict_mod(a, b)));
        check2<T, N>("add<strict>", tn, ok_add, L2(add<op::strict>(a, b)));
        check2<T, N>("mul<strict>", tn, ok_mul, L2(mul<op::strict>(a, b)));
        check2<T, N>("div<strict>", tn, ok_div, L2(div<op::strict>(a, b)));
    }

    if constexpr (sizeof(B) < 8)
    {
        check2<T, N>("widening_add", tn, in, L2(widening_add(a, b)));
        check2<T, N>("widening_mul", tn, in, L2(widening_mul(a, b)));
        check2<T, N>("add<widen>", tn, in, L2(add<op::widen>(a, b)));
        check2<T, N>("mul<widen>", tn, in, L2(mul<op::widen>(a, b)));
    }

    if constexpr (!is_signed_basis)
    {
        check2<T, N>("saturating_shl", tn, in, L2(saturating_shl(a, b)));
        check2<T, N>("saturating_shr", tn, in, L2(saturating_shr(a, b)));
        check2<T, N>("overflowing_shl", tn, in, L2(overflowing_shl(a, b)));
        check2<T, N>("overflowing_shr", tn, in, L2(overflowing_shr(a, b)));
        check2<T, N>("checked_shl", tn, in, L2(checked_shl(a, b)));
        check2<T, N>("checked_shr", tn, in, L2(checked_shr(a, b)));
        check2<T, N>("shl<throw>", tn, in, L2(shl<op::throw_exception>(a, b)));
        check2<T, N>("shr<throw>", tn, in, L2(shr<op::throw_exception>(a, b)));
        check2<T, N>("shl<sat>", tn, in, L2(shl<op::saturate>(a, b)));
        check2<T, N>("shr<sat>", tn, in, L2(shr<op::saturate>(a, b)));
        check2<T, N>("shl<tuple>", tn, in, L2(shl<op::overflow_tuple>(a, b)));
        check2<T, N>("shr<tuple>", tn, in, L2(shr<op::overflow_tuple>(a, b)));
        check2<T, N>("shl<checked>", tn, in, L2(shl<op::checked>(a, b)));
        check2<T, N>("shr<checked>", tn, in, L2(shr<op::checked>(a, b)));

        const auto ok_shl {only_ok<N>(in, L2(a << b))};
        const auto ok_shr {only_ok<N>(in, L2(a >> b))};
        check2<T, N>("strict_shl", tn, ok_shl, L2(strict_shl(a, b)));
        check2<T, N>("strict_shr", tn, ok_shr, L2(strict_shr(a, b)));
    }
}

template <int N>
void run_n(const std::vector<pair_t>& pool)
{
    const auto in {make_inputs<N>(pool)};

    type_ops<T_throw, N>("throw", in, false);
    type_ops<T_sat, N>("sat", in, false);
    type_ops<T_hand, N>("handler", in, false);
    type_ops<T_strict, N>("strict", in, true);

    family_ops<T_throw, N>("throw", in);
#ifndef FAMILY_THROW_ONLY
    family_ops<T_sat, N>("sat", in);
    family_ops<T_hand, N>("handler", in);
    family_ops<T_strict, N>("strict", in);
#endif

    std::printf("done N=%d inputs=%zu cases=%ld mismatches=%ld\n", N, in.size(), drv::g_cases, drv::g_mismatches);
    std::fflush(stdout);
}

int main()
{
    const auto pool {make_pool()};
    std::printf("basis bytes=%zu signed=%d pool=%zu\n", sizeof(B), static_cast<int>(is_signed_basis), pool.size());

#ifndef NSEL
#  define NSEL 0
#endif

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd, native lanes=%d\n", static_cast<int>(simd::vec<T_throw>::size()));
#else
    std::printf("backend: array\n");
#endif

#ifdef NONE
    run_n<NONE>(pool);
#elif NSEL == 0
    run_n<static_cast<int>(16U / sizeof(B))>(pool);
#elif NSEL == 1
    run_n<1>(pool);
    run_n<3>(pool);
#elif NSEL == 2
    run_n<5>(pool);
    run_n<7>(pool);
#elif NSEL == 3
    run_n<static_cast<int>(2U * (16U / sizeof(B)) + 3U)>(pool);
#endif

    std::printf("TOTAL cases=%ld mismatches=%ld\n", drv::g_cases, drv::g_mismatches);
    return drv::g_mismatches == 0 ? 0 : 1;
}
