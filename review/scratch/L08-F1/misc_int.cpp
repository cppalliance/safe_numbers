// L08-F1: conversions, reductions, broadcast, loads and stores, generator, masks, strong guarantee
// for integer simd::vec against the scalar loop. Build with -DBASIS=std::uint8_t (etc).

#include "drv.hpp"
#include <numeric>
#include <span>

#ifndef BASIS
#  define BASIS std::uint8_t
#endif

using B = BASIS;
constexpr bool is_signed_basis {std::is_signed_v<B>};

template <class BB, auto P>
using elem_of = std::conditional_t<std::is_signed_v<BB>,
                                   bsn::detail::signed_integer_basis<std::conditional_t<std::is_signed_v<BB>, BB, std::int8_t>, P>,
                                   bsn::detail::unsigned_integer_basis<std::conditional_t<std::is_signed_v<BB>, std::uint8_t, BB>, P>>;

template <auto P>
using elem_t = elem_of<B, P>;

using T_throw = elem_t<bsn::overflow_policy::throw_exception>;
using T_sat = elem_t<bsn::overflow_policy::saturate>;
using T_hand = elem_t<drv::sent_h{}>;

struct throw_h
{
    template <class X>
    auto on_error(const bsn::error_kind, const X, const char* msg) const -> X
    {
        throw std::runtime_error{msg};
    }
};

using T_throw_hand = elem_t<throw_h{}>;

template <int N>
using input_t = std::pair<std::array<B, static_cast<std::size_t>(N)>, std::array<B, static_cast<std::size_t>(N)>>;

static auto value_pool() -> std::vector<B>
{
    std::vector<B> vals {};
    static constexpr auto e {sn::edges::int_edges<B>()};
    for (std::size_t i {}; i < e.n; ++i)
    {
        vals.push_back(e.v[i]);
    }
    // The limits of every narrower type, and one beyond
    using U = std::make_unsigned_t<B>;
    for (unsigned bits {7}; bits < sizeof(B) * 8U; ++bits)
    {
        const auto p {static_cast<U>(U{1} << bits)};
        for (const auto d : {U{0}, U{1}, static_cast<U>(U{0} - U{1}), U{2}, static_cast<U>(U{0} - U{2})})
        {
            vals.push_back(static_cast<B>(static_cast<U>(p + d)));
            if (is_signed_basis)
            {
                vals.push_back(static_cast<B>(static_cast<U>(U{0} - static_cast<U>(p + d))));
            }
        }
    }
    return vals;
}

template <int N>
auto make_inputs(const std::size_t count) -> std::vector<input_t<N>>
{
    const auto vals {value_pool()};
    std::vector<input_t<N>> in {};
    drv::rng r {0xC0FFEEULL + static_cast<std::uint64_t>(N) + sizeof(B)};
    constexpr auto n {static_cast<std::size_t>(N)};
    using U = std::make_unsigned_t<B>;

    for (std::size_t k {}; k < count; ++k)
    {
        input_t<N> x {};
        const auto mode {k % 4U};
        for (std::size_t i {}; i < n; ++i)
        {
            if (mode == 0U)
            {
                x.first[i] = vals[r.next() % vals.size()];
                x.second[i] = vals[r.next() % vals.size()];
            }
            else if (mode == 1U)
            {
                x.first[i] = static_cast<B>(static_cast<U>(r.next() % 100U));
                x.second[i] = static_cast<B>(static_cast<U>(1U + r.next() % 5U));
            }
            else if (mode == 2U)
            {
                x.first[i] = static_cast<B>(static_cast<U>(r.next() % 7U));
                x.second[i] = static_cast<B>(static_cast<U>(r.next() % 7U));
                if (is_signed_basis && (r.next() & 1U) != 0U)
                {
                    x.first[i] = static_cast<B>(static_cast<U>(U{0} - static_cast<U>(x.first[i])));
                }
            }
            else
            {
                x.first[i] = static_cast<B>(static_cast<U>(r.next()));
                x.second[i] = static_cast<B>(static_cast<U>(r.next()));
            }
        }
        if (mode != 0U && (r.next() % 3U) == 0U)
        {
            const auto lane {r.next() % n};
            x.first[lane] = vals[r.next() % vals.size()];
            x.second[lane] = vals[r.next() % vals.size()];
        }
        in.push_back(x);
    }

    return in;
}

// ---- A. Conversions ----

template <class From, class To, int N>
void conversion(const char* tn, const std::vector<input_t<N>>& in)
{
    using arr_t = std::array<From, static_cast<std::size_t>(N)>;
    using to_basis = typename To::basis_type;

    drv::check_whole<From, N>("convert", tn, in,
                              [](const auto& a, const auto&) { return simd::vec<To, N>{a}; },
                              [](drv::outcome& o, const arr_t& a, const arr_t&)
                              {
                                  for (const auto x : a)
                                  {
                                      drv::absorb(o, To{static_cast<to_basis>(x)});
                                  }
                              });
}

template <class From, int N, class ToBasis>
void conversions_to(const std::vector<input_t<N>>& in)
{
    using P = bsn::overflow_policy;
    if constexpr (!std::is_same_v<From, elem_of<ToBasis, P::throw_exception>>)
    {
        conversion<From, elem_of<ToBasis, P::throw_exception>, N>("to throw", in);
    }
    if constexpr (!std::is_same_v<From, elem_of<ToBasis, P::saturate>>)
    {
        conversion<From, elem_of<ToBasis, P::saturate>, N>("to sat", in);
    }
    if constexpr (!std::is_same_v<From, elem_of<ToBasis, drv::sent_h{}>>)
    {
        conversion<From, elem_of<ToBasis, drv::sent_h{}>, N>("to handler", in);
    }
    if constexpr (!std::is_same_v<From, elem_of<ToBasis, P::strict>>)
    {
        conversion<From, elem_of<ToBasis, P::strict>, N>("to strict", in);
    }
}

template <class From, int N>
void conversions(const std::vector<input_t<N>>& in)
{
    if constexpr (is_signed_basis)
    {
        conversions_to<From, N, std::int8_t>(in);
        conversions_to<From, N, std::int16_t>(in);
        conversions_to<From, N, std::int32_t>(in);
        conversions_to<From, N, std::int64_t>(in);
    }
    else
    {
        conversions_to<From, N, std::uint8_t>(in);
        conversions_to<From, N, std::uint16_t>(in);
        conversions_to<From, N, std::uint32_t>(in);
        conversions_to<From, N, std::uint64_t>(in);
    }
}

// ---- B. Reductions ----

template <class T, int N>
void reductions(const char* tn, const std::vector<input_t<N>>& in)
{
    using arr_t = std::array<T, static_cast<std::size_t>(N)>;
    using drv::check_whole;

#define FOLD(name, vec_expr, step) \
    check_whole<T, N>(name, tn, in, [](const auto& a, const auto& b) { static_cast<void>(b); return vec_expr; }, \
                      [](drv::outcome& o, const arr_t& a, const arr_t&) \
                      { \
                          auto res {a[0]}; \
                          for (std::size_t i {1}; i < a.size(); ++i) { const auto x {a[i]}; res = step; } \
                          drv::absorb(o, res); \
                      })

    FOLD("reduce +", simd::reduce(a), res + x);
    FOLD("reduce plus<>", simd::reduce(a, std::plus<>{}), res + x);
    FOLD("reduce *", simd::reduce(a, std::multiplies<>{}), res * x);
    FOLD("reduce -", simd::reduce(a, std::minus<>{}), res - x);
    FOLD("reduce lambda x*y+y", simd::reduce(a, [](const T p, const T q) { return p * q + q; }), res * x + x);
    FOLD("reduce saturating_add", simd::reduce(a, [](const T p, const T q) { return bsn::saturating_add(p, q); }), bsn::saturating_add(res, x));
    FOLD("reduce_min", simd::reduce_min(a), std::min(res, x));
    FOLD("reduce_max", simd::reduce_max(a), std::max(res, x));

#undef FOLD
}

// ---- D. Broadcast ----

template <class T, int N>
void broadcast(const char* tn, const std::vector<input_t<N>>& in)
{
    using arr_t = std::array<T, static_cast<std::size_t>(N)>;
    using drv::check_whole;

#define BC(name, vec_expr, scalar_expr) \
    check_whole<T, N>(name, tn, in, [](auto a, const auto& b) { using namespace boost::safe_numbers; using namespace boost::safe_numbers::simd; const T t {b[0]}; return vec_expr; }, \
                      [](drv::outcome& o, const arr_t& a, const arr_t& b) \
                      { \
                          using namespace boost::safe_numbers; \
                          const T t {b[0]}; \
                          for (auto x : a) { drv::absorb(o, scalar_expr); } \
                      })

    BC("a + t", a + t, x + t);
    BC("t + a", t + a, t + x);
    BC("a - t", a - t, x - t);
    BC("t - a", t - a, t - x);
    BC("a * t", a * t, x * t);
    BC("t * a", t * a, t * x);
    BC("a / t", a / t, x / t);
    BC("t / a", t / a, t / x);
    BC("a % t", a % t, x % t);
    BC("t % a", t % a, t % x);
    BC("a == t", a == t, x == t);
    BC("t == a", t == a, t == x);
    BC("a != t", a != t, x != t);
    BC("t != a", t != a, t != x);
    BC("a < t", a < t, x < t);
    BC("t < a", t < a, t < x);
    BC("a <= t", a <= t, x <= t);
    BC("t <= a", t <= a, t <= x);
    BC("a > t", a > t, x > t);
    BC("t > a", t > a, t > x);
    BC("a >= t", a >= t, x >= t);
    BC("t >= a", t >= a, t >= x);
    BC("a += t", (a += t, a), (x += t, x));
    BC("a -= t", (a -= t, a), (x -= t, x));
    BC("a *= t", (a *= t, a), (x *= t, x));
    BC("a /= t", (a /= t, a), (x /= t, x));
    BC("a %= t", (a %= t, a), (x %= t, x));

    if constexpr (!is_signed_basis)
    {
        BC("a << t", a << t, x << t);
        BC("t << a", t << a, t << x);
        BC("a >> t", a >> t, x >> t);
        BC("t >> a", t >> a, t >> x);
        BC("a & t", a & t, x & t);
        BC("t & a", t & a, t & x);
        BC("a | t", a | t, x | t);
        BC("t | a", t | a, t | x);
        BC("a ^ t", a ^ t, x ^ t);
        BC("t ^ a", t ^ a, t ^ x);
        BC("a <<= t", (a <<= t, a), (x <<= t, x));
        BC("a >>= t", (a >>= t, a), (x >>= t, x));
        BC("a &= t", (a &= t, a), (x &= t, x));
        BC("a |= t", (a |= t, a), (x |= t, x));
        BC("a ^= t", (a ^= t, a), (x ^= t, x));
    }

#undef BC
}

// ---- C. Loads and stores, E. generator, F. masks, I. strong guarantee ----

static long g_fail {};

#define EXPECT(cond, what) \
    do { if (!(cond)) { ++g_fail; if (g_fail < 40) { std::printf("MISMATCH misc: %s (line %d)\n", what, __LINE__); } } } while (false)

template <class T, int N>
void loads_stores(const std::vector<input_t<N>>& in)
{
    using V = simd::vec<T, N>;
    constexpr auto n {static_cast<std::size_t>(N)};
    const auto zero {static_cast<B>(0)};

    std::size_t round {};
    for (const auto& [a, b] : in)
    {
        if (++round > 300U)
        {
            break;
        }

        for (std::size_t len {}; len <= n + 3U; ++len)
        {
            // Source with a nonzero guard behind the range
            std::vector<T> src(len + 4U, T{static_cast<B>(0x55)});
            for (std::size_t i {}; i < len; ++i)
            {
                src[i] = T{i < n ? a[i] : b[i % n]};
            }

            const std::span<const T> sp {src.data(), len};
            const auto v1 {simd::partial_load<V>(sp)};
            const auto v2 {simd::partial_load<V>(src.begin(), static_cast<std::ptrdiff_t>(len))};
            const auto v3 {simd::partial_load<V>(src.data(), static_cast<std::ptrdiff_t>(len))};
            std::vector<T> exact(src.begin(), src.begin() + static_cast<std::ptrdiff_t>(len));
            const auto v4 {simd::partial_load<V>(exact)};
            const auto v5 {simd::partial_load<V>(src.cbegin(), -static_cast<std::ptrdiff_t>(len) - 1)};

            for (std::size_t i {}; i < n; ++i)
            {
                const auto want {i < len ? static_cast<B>(src[i]) : zero};
                const auto lane {static_cast<int>(i)};
                EXPECT(static_cast<B>(v1[lane]) == want, "partial_load(span)");
                EXPECT(static_cast<B>(v2[lane]) == want, "partial_load(iterator, n)");
                EXPECT(static_cast<B>(v3[lane]) == want, "partial_load(pointer, n)");
                EXPECT(static_cast<B>(v4[lane]) == want, "partial_load(vector)");
                EXPECT(static_cast<B>(v5[lane]) == zero, "partial_load(iterator, negative)");
            }

            if (len >= n)
            {
                const auto u1 {simd::unchecked_load<V>(sp)};
                const auto u2 {simd::unchecked_load<V>(src.begin(), static_cast<std::ptrdiff_t>(len))};
                for (std::size_t i {}; i < n; ++i)
                {
                    EXPECT(static_cast<B>(u1[static_cast<int>(i)]) == static_cast<B>(src[i]), "unchecked_load(span)");
                    EXPECT(static_cast<B>(u2[static_cast<int>(i)]) == static_cast<B>(src[i]), "unchecked_load(iterator, n)");
                }
            }

            // Stores: nothing beyond min(len, N)
            const V v {a};
            const T guard {static_cast<B>(0x33)};
            std::vector<T> d1(len + 4U, guard);
            std::vector<T> d2(len + 4U, guard);
            std::vector<T> d3(len, guard);
            simd::partial_store(v, std::span<T>{d1.data(), len});
            simd::partial_store(v, d2.begin(), static_cast<std::ptrdiff_t>(len));
            simd::partial_store(v, d3);
            for (std::size_t i {}; i < len + 4U; ++i)
            {
                const auto want {i < std::min(len, n) ? a[i] : static_cast<B>(0x33)};
                EXPECT(static_cast<B>(d1[i]) == want, "partial_store(span)");
                EXPECT(static_cast<B>(d2[i]) == want, "partial_store(iterator, n)");
                if (i < len)
                {
                    EXPECT(static_cast<B>(d3[i]) == want, "partial_store(vector)");
                }
            }

            std::vector<T> d4(4U, guard);
            simd::partial_store(v, d4.begin(), -static_cast<std::ptrdiff_t>(len) - 1);
            EXPECT(static_cast<B>(d4[0]) == static_cast<B>(0x33), "partial_store(iterator, negative)");

            if (len >= n)
            {
                std::vector<T> e1(len + 4U, guard);
                std::vector<T> e2(len + 4U, guard);
                simd::unchecked_store(v, std::span<T>{e1.data(), len});
                simd::unchecked_store(v, e2.begin(), static_cast<std::ptrdiff_t>(len));
                for (std::size_t i {}; i < len + 4U; ++i)
                {
                    const auto want {i < n ? a[i] : static_cast<B>(0x33)};
                    EXPECT(static_cast<B>(e1[i]) == want, "unchecked_store(span)");
                    EXPECT(static_cast<B>(e2[i]) == want, "unchecked_store(iterator, n)");
                }
            }
        }

        // Fixed extent sources
        {
            std::array<T, n> full {};
            T carr[n] {};
            for (std::size_t i {}; i < n; ++i)
            {
                full[i] = T{a[i]};
                carr[i] = T{b[i]};
            }
            const auto f1 {simd::unchecked_load<V>(full)};
            const auto f2 {simd::unchecked_load<V>(carr)};
            const auto f3 {simd::partial_load<V>(full)};
            const auto f4 {simd::partial_load<V>(std::span<const T, n>{full})};
            for (std::size_t i {}; i < n; ++i)
            {
                EXPECT(static_cast<B>(f1[static_cast<int>(i)]) == a[i], "unchecked_load(std::array)");
                EXPECT(static_cast<B>(f2[static_cast<int>(i)]) == b[i], "unchecked_load(built-in array)");
                EXPECT(static_cast<B>(f3[static_cast<int>(i)]) == a[i], "partial_load(std::array)");
                EXPECT(static_cast<B>(f4[static_cast<int>(i)]) == a[i], "partial_load(fixed span)");
            }
            std::array<T, n + 2U> out {};
            out.fill(T{static_cast<B>(0x33)});
            simd::unchecked_store(V{b}, out);
            for (std::size_t i {}; i < n + 2U; ++i)
            {
                EXPECT(static_cast<B>(out[i]) == (i < n ? b[i] : static_cast<B>(0x33)), "unchecked_store(std::array)");
            }
            T cout_arr[n + 1U] {};
            simd::partial_store(V{b}, cout_arr);
            for (std::size_t i {}; i < n + 1U; ++i)
            {
                EXPECT(static_cast<B>(cout_arr[i]) == (i < n ? b[i] : zero), "partial_store(built-in array)");
            }
        }

        // E. generator and default construction
        {
            const V g {[&a](const auto i) { return T{a[static_cast<std::size_t>(static_cast<int>(i))]}; }};
            const V d {};
            const V bc {T{a[0]}};
            for (std::size_t i {}; i < n; ++i)
            {
                EXPECT(static_cast<B>(g[static_cast<int>(i)]) == a[i], "generator constructor");
                EXPECT(static_cast<B>(d[static_cast<int>(i)]) == zero, "default constructor");
                EXPECT(static_cast<B>(bc[static_cast<int>(i)]) == a[0], "broadcast constructor");
            }
        }

        // F. masks
        {
            const V va {a};
            const V vb {b};
            const auto m1 {va < vb};
            const auto m2 {va == vb};
            std::array<bool, n> b1 {};
            std::array<bool, n> b2 {};
            int count {};
            int first {N};
            int last {-1};
            for (std::size_t i {}; i < n; ++i)
            {
                b1[i] = a[i] < b[i];
                b2[i] = a[i] == b[i];
                if (b1[i])
                {
                    ++count;
                    first = std::min(first, static_cast<int>(i));
                    last = static_cast<int>(i);
                }
            }
            const auto not1 {!m1};
            const auto and12 {m1 & m2};
            const auto or12 {m1 | m2};
            const auto xor12 {m1 ^ m2};
            const auto land {m1 && m2};
            const auto lor {m1 || m2};
            const auto eq {m1 == m2};
            const auto ne {m1 != m2};
            for (std::size_t i {}; i < n; ++i)
            {
                const auto lane {static_cast<int>(i)};
                EXPECT(m1[lane] == b1[i], "mask lane");
                EXPECT(not1[lane] == !b1[i], "mask !");
                EXPECT(and12[lane] == (b1[i] && b2[i]), "mask &");
                EXPECT(or12[lane] == (b1[i] || b2[i]), "mask |");
                EXPECT(xor12[lane] == (b1[i] != b2[i]), "mask ^");
                EXPECT(land[lane] == (b1[i] && b2[i]), "mask &&");
                EXPECT(lor[lane] == (b1[i] || b2[i]), "mask ||");
                EXPECT(eq[lane] == (b1[i] == b2[i]), "mask ==");
                EXPECT(ne[lane] == (b1[i] != b2[i]), "mask !=");
            }
            EXPECT(simd::any_of(m1) == (count > 0), "any_of");
            EXPECT(simd::all_of(m1) == (count == N), "all_of");
            EXPECT(simd::none_of(m1) == (count == 0), "none_of");
            EXPECT(simd::reduce_count(m1) == count, "reduce_count");
            if (count > 0)
            {
                EXPECT(simd::reduce_min_index(m1) == first, "reduce_min_index");
                EXPECT(simd::reduce_max_index(m1) == last, "reduce_max_index");
            }
            using mask_type = typename V::mask_type;
            EXPECT(simd::all_of(mask_type{true}) && simd::none_of(mask_type{false}) && simd::none_of(mask_type{}), "mask broadcast");
            EXPECT(simd::reduce_count(mask_type{true}) == N, "reduce_count(all)");
            EXPECT(simd::all_of(!(m1 ^ m1)) && simd::none_of(m1 != m1) && simd::all_of(m1 == m1), "mask identities");
        }
    }
}

// I. A vector that throws is unchanged
template <class T, int N>
void strong(const std::vector<input_t<N>>& in)
{
    using V = simd::vec<T, N>;

#define STRONG(name, stmt) \
    do { \
        V v {a}; const V w {b}; const T t {b[0]}; static_cast<void>(w); static_cast<void>(t); \
        try { stmt; } catch (...) \
        { \
            for (int i {}; i < N; ++i) { EXPECT(static_cast<B>(v[i]) == a[static_cast<std::size_t>(i)], name); } \
        } \
    } while (false)

    for (const auto& [a, b] : in)
    {
        STRONG("v += w unchanged on throw", v += w);
        STRONG("v -= w unchanged on throw", v -= w);
        STRONG("v *= w unchanged on throw", v *= w);
        STRONG("v /= w unchanged on throw", v /= w);
        STRONG("v %= w unchanged on throw", v %= w);
        STRONG("v += t unchanged on throw", v += t);
        STRONG("v *= t unchanged on throw", v *= t);
        STRONG("v /= t unchanged on throw", v /= t);
        STRONG("++v unchanged on throw", ++v);
        STRONG("v++ unchanged on throw", v++);
        STRONG("--v unchanged on throw", --v);
        STRONG("v-- unchanged on throw", v--);
        if constexpr (!is_signed_basis)
        {
            STRONG("v <<= w unchanged on throw", v <<= w);
            STRONG("v >>= w unchanged on throw", v >>= w);
            STRONG("v <<= t unchanged on throw", v <<= t);
        }
    }

#undef STRONG
}

template <int N>
void run_n()
{
    const auto in {make_inputs<N>(6000U)};

    conversions<T_throw, N>(in);
    conversions<T_sat, N>(in);
    conversions<T_hand, N>(in);

    reductions<T_throw, N>("throw", in);
    reductions<T_sat, N>("sat", in);
    reductions<T_hand, N>("handler", in);

    broadcast<T_throw, N>("throw", in);
    broadcast<T_sat, N>("sat", in);
    broadcast<T_hand, N>("handler", in);

    loads_stores<T_throw, N>(in);
    loads_stores<T_sat, N>(in);
    loads_stores<T_hand, N>(in);

    strong<T_throw, N>(in);
    strong<T_sat, N>(in);
    strong<T_throw_hand, N>(in);

    std::printf("done N=%d cases=%ld mismatches=%ld misc_fail=%ld\n", N, drv::g_cases, drv::g_mismatches, g_fail);
    std::fflush(stdout);
}

int main()
{
#ifndef NSEL
#  define NSEL 0
#endif

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::printf("backend: std::simd\n");
#else
    std::printf("backend: array\n");
#endif

#ifdef NONE
    run_n<NONE>();
#elif NSEL == 0
    run_n<static_cast<int>(16U / sizeof(B))>();
    run_n<1>();
#elif NSEL == 1
    run_n<3>();
    run_n<7>();
#elif NSEL == 2
    run_n<static_cast<int>(2U * (16U / sizeof(B)) + 3U)>();
#endif

    std::printf("TOTAL cases=%ld mismatches=%ld misc_fail=%ld\n", drv::g_cases, drv::g_mismatches, g_fail);
    return (drv::g_mismatches == 0 && g_fail == 0) ? 0 : 1;
}
