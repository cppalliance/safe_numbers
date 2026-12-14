// L05-F1 H5: array loops (autovectorized shape) over policy forms, compared with a scalar
// __int128 reference. Types up to 64 bits.

#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <random>
#include <vector>

namespace bsn = boost::safe_numbers;

struct wrap_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind, const T v, const char*) const noexcept -> T
    {
        return v;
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
FAM(std::uint8_t, basic_u8, "u8")
FAM(std::uint16_t, basic_u16, "u16")
FAM(std::uint32_t, basic_u32, "u32")
FAM(std::uint64_t, basic_u64, "u64")

using wide = __int128;

static long long n_cases {0};
static long long n_bad {0};

template <class B>
static void bad(const char* form, const B a, const B b, const wide got, const wide want)
{
    ++n_bad;
    if (n_bad <= 60)
    {
        std::printf("VIOLATION: %s %s a=%lld b=%lld got=%lld want=%lld\n", fam<B>::name, form,
                    static_cast<long long>(a), static_cast<long long>(b), static_cast<long long>(got), static_cast<long long>(want));
    }
}

// --- loops under test (noinline, so each is its own vectorization candidate)

#define LOOP2(NAME, EXPR)                                                                        \
    template <class T>                                                                           \
    [[gnu::noinline]] static void NAME(const T* a, const T* b, T* out, const std::size_t n)      \
    {                                                                                            \
        for (std::size_t i {0}; i < n; ++i)                                                      \
        {                                                                                        \
            out[i] = EXPR;                                                                       \
        }                                                                                        \
    }

LOOP2(l_add, a[i] + b[i])
LOOP2(l_sub, a[i] - b[i])
LOOP2(l_mul, a[i] * b[i])
LOOP2(l_sat_add, bsn::saturating_add(a[i], b[i]))
LOOP2(l_sat_sub, bsn::saturating_sub(a[i], b[i]))
LOOP2(l_sat_mul, bsn::saturating_mul(a[i], b[i]))
LOOP2(l_chk_add, bsn::checked_add(a[i], b[i]).value_or(T {static_cast<typename T::basis_type>(77)}))
LOOP2(l_chk_sub, bsn::checked_sub(a[i], b[i]).value_or(T {static_cast<typename T::basis_type>(77)}))
LOOP2(l_chk_mul, bsn::checked_mul(a[i], b[i]).value_or(T {static_cast<typename T::basis_type>(77)}))
LOOP2(l_chk_div, bsn::checked_div(a[i], b[i]).value_or(T {static_cast<typename T::basis_type>(77)}))
LOOP2(l_chk_mod, bsn::checked_mod(a[i], b[i]).value_or(T {static_cast<typename T::basis_type>(77)}))
LOOP2(l_ovf_add, bsn::overflowing_add(a[i], b[i]).first)
LOOP2(l_ovf_sub, bsn::overflowing_sub(a[i], b[i]).first)
LOOP2(l_ovf_mul, bsn::overflowing_mul(a[i], b[i]).first)

#define LOOPF(NAME, EXPR)                                                                        \
    template <class T>                                                                           \
    [[gnu::noinline]] static void NAME(const T* a, const T* b, unsigned char* out, const std::size_t n) \
    {                                                                                            \
        for (std::size_t i {0}; i < n; ++i)                                                      \
        {                                                                                        \
            out[i] = EXPR ? 1 : 0;                                                               \
        }                                                                                        \
    }

LOOPF(f_ovf_add, bsn::overflowing_add(a[i], b[i]).second)
LOOPF(f_ovf_sub, bsn::overflowing_sub(a[i], b[i]).second)
LOOPF(f_ovf_mul, bsn::overflowing_mul(a[i], b[i]).second)
LOOPF(f_chk_add, bsn::checked_add(a[i], b[i]).has_value())
LOOPF(f_chk_sub, bsn::checked_sub(a[i], b[i]).has_value())
LOOPF(f_chk_mul, bsn::checked_mul(a[i], b[i]).has_value())

// reductions
template <class T>
[[gnu::noinline]] static T r_sum(const T* a, const std::size_t n)
{
    T s {};
    for (std::size_t i {0}; i < n; ++i)
    {
        s += a[i];
    }
    return s;
}

template <class T>
[[gnu::noinline]] static std::size_t r_count_ovf(const T* a, const T* b, const std::size_t n)
{
    std::size_t c {0};
    for (std::size_t i {0}; i < n; ++i)
    {
        if (!bsn::checked_add(a[i], b[i]))
        {
            ++c;
        }
        if (bsn::overflowing_mul(a[i], b[i]).second)
        {
            c += 1000003;
        }
    }
    return c;
}

template <class T>
[[gnu::noinline]] static void l_neg(const T* a, T* out, const std::size_t n)
{
    for (std::size_t i {0}; i < n; ++i)
    {
        out[i] = -a[i];
    }
}

template <class T>
[[gnu::noinline]] static void l_inc(T* a, const std::size_t n)
{
    for (std::size_t i {0}; i < n; ++i)
    {
        ++a[i];
    }
}

template <class T>
[[gnu::noinline]] static void l_dec(T* a, const std::size_t n)
{
    for (std::size_t i {0}; i < n; ++i)
    {
        a[i]--;
    }
}

template <class B>
static wide wrapw(const wide r)
{
    return static_cast<wide>(static_cast<B>(static_cast<std::make_unsigned_t<B>>(static_cast<unsigned __int128>(r))));
}

template <class B>
static void run_type(const std::size_t n, const unsigned seed)
{
    using sat = typename fam<B>::template basic<bsn::saturating>;
    using thr = typename fam<B>::template basic<bsn::throwing>;
    using wrp = typename fam<B>::template basic<wrap_h>;
    constexpr bool sgn {std::is_signed_v<B>};
    constexpr wide mx {std::numeric_limits<B>::max()};
    constexpr wide mn {std::numeric_limits<B>::min()};

    std::mt19937_64 rng {seed};
    std::vector<B> ra(n), rb(n);
    const B specials[] {std::numeric_limits<B>::min(), std::numeric_limits<B>::max(), B {0}, B {1}, static_cast<B>(-1), B {2}, static_cast<B>(-2),
                        static_cast<B>(std::numeric_limits<B>::max() / 2), static_cast<B>(std::numeric_limits<B>::min() / 2), static_cast<B>(std::numeric_limits<B>::max() - 1),
                        static_cast<B>(std::numeric_limits<B>::min() + 1), static_cast<B>(B {1} << (sizeof(B) * 4)), static_cast<B>((B {1} << (sizeof(B) * 4)) - 1)};
    const auto pick = [&]() -> B
    {
        const auto m {rng() % 4U};
        if (m == 0U)
        {
            return specials[rng() % (sizeof(specials) / sizeof(specials[0]))];
        }
        if (m == 1U)
        {
            // small magnitude
            const auto v {static_cast<std::int64_t>(rng() % 33U) - 16};
            return static_cast<B>(v);
        }
        const auto bitsk {1U + static_cast<unsigned>(rng() % (sizeof(B) * 8U))};
        auto v {rng()};
        if (bitsk < 64U)
        {
            v &= (std::uint64_t {1} << bitsk) - 1U;
        }
        if (sgn && (rng() & 1U) != 0U)
        {
            v = ~v + 1U;
        }
        return static_cast<B>(v);
    };
    for (std::size_t i {0}; i < n; ++i)
    {
        ra[i] = pick();
        rb[i] = pick();
    }

    // Exact result, or for u64 products beyond the signed 128-bit range a stand-in above mx
    // (the wrapped value is then taken from wrapmul below).
    const auto exact = [&](const int o, const B a, const B b) -> wide
    {
        const wide x {a};
        const wide y {b};
        if (o == 2 && !sgn && sizeof(B) == 8)
        {
            const unsigned __int128 p {static_cast<unsigned __int128>(a) * static_cast<unsigned __int128>(b)};
            if (p > static_cast<unsigned __int128>(mx))
            {
                // keep the low 64 bits so wrapw() still gives the wrapped product
                return static_cast<wide>((static_cast<unsigned __int128>(1) << 64) | static_cast<std::uint64_t>(p));
            }
            return static_cast<wide>(p);
        }
        return o == 0 ? x + y : (o == 1 ? x - y : x * y);
    };
    const auto clampw = [&](const wide r) -> wide { return r > mx ? mx : (r < mn ? mn : r); };

    // sat types: operator loops and named loops
    {
        std::vector<sat> a(n), b(n), out(n);
        for (std::size_t i {0}; i < n; ++i)
        {
            a[i] = sat {ra[i]};
            b[i] = sat {rb[i]};
        }
        using fn = void (*)(const sat*, const sat*, sat*, std::size_t);
        const fn ops[3] {&l_add<sat>, &l_sub<sat>, &l_mul<sat>};
        const fn named[3] {&l_sat_add<sat>, &l_sat_sub<sat>, &l_sat_mul<sat>};
        const char* names[3] {"sat loop +", "sat loop -", "sat loop *"};
        for (int o {0}; o < 3; ++o)
        {
            for (const bool use_named : {false, true})
            {
                (use_named ? named[o] : ops[o])(a.data(), b.data(), out.data(), n);
                for (std::size_t i {0}; i < n; ++i)
                {
                    ++n_cases;
                    const wide want {clampw(exact(o, ra[i], rb[i]))};
                    const wide got {static_cast<B>(out[i])};
                    if (got != want)
                    {
                        bad<B>(names[o], ra[i], rb[i], got, want);
                    }
                }
            }
        }
        if constexpr (sgn)
        {
            l_neg(a.data(), out.data(), n);
            for (std::size_t i {0}; i < n; ++i)
            {
                ++n_cases;
                const wide want {clampw(-static_cast<wide>(ra[i]))};
                if (static_cast<wide>(static_cast<B>(out[i])) != want)
                {
                    bad<B>("sat loop neg", ra[i], B {0}, static_cast<B>(out[i]), want);
                }
            }
        }
        auto c {a};
        l_inc(c.data(), n);
        auto d {a};
        l_dec(d.data(), n);
        for (std::size_t i {0}; i < n; ++i)
        {
            n_cases += 2;
            if (static_cast<wide>(static_cast<B>(c[i])) != clampw(static_cast<wide>(ra[i]) + 1))
            {
                bad<B>("sat loop ++", ra[i], B {0}, static_cast<B>(c[i]), clampw(static_cast<wide>(ra[i]) + 1));
            }
            if (static_cast<wide>(static_cast<B>(d[i])) != clampw(static_cast<wide>(ra[i]) - 1))
            {
                bad<B>("sat loop --", ra[i], B {0}, static_cast<B>(d[i]), clampw(static_cast<wide>(ra[i]) - 1));
            }
        }
        // saturating reduction
        const auto s {r_sum(a.data(), n)};
        wide ref {0};
        for (std::size_t i {0}; i < n; ++i)
        {
            ref = clampw(ref + static_cast<wide>(ra[i]));
        }
        ++n_cases;
        if (static_cast<wide>(static_cast<B>(s)) != ref)
        {
            bad<B>("sat reduction", B {0}, B {0}, static_cast<B>(s), ref);
        }
    }
    // wrapping handler types: operator loops
    {
        std::vector<wrp> a(n), b(n), out(n);
        for (std::size_t i {0}; i < n; ++i)
        {
            a[i] = wrp {ra[i]};
            b[i] = wrp {rb[i]};
        }
        using fn = void (*)(const wrp*, const wrp*, wrp*, std::size_t);
        const fn ops[3] {&l_add<wrp>, &l_sub<wrp>, &l_mul<wrp>};
        const char* names[3] {"wrap loop +", "wrap loop -", "wrap loop *"};
        for (int o {0}; o < 3; ++o)
        {
            ops[o](a.data(), b.data(), out.data(), n);
            for (std::size_t i {0}; i < n; ++i)
            {
                ++n_cases;
                const wide want {wrapw<B>(exact(o, ra[i], rb[i]))};
                const wide got {static_cast<B>(out[i])};
                if (got != want)
                {
                    bad<B>(names[o], ra[i], rb[i], got, want);
                }
            }
        }
        if constexpr (sgn)
        {
            l_neg(a.data(), out.data(), n);
            for (std::size_t i {0}; i < n; ++i)
            {
                ++n_cases;
                const wide want {wrapw<B>(-static_cast<wide>(ra[i]))};
                if (static_cast<wide>(static_cast<B>(out[i])) != want)
                {
                    bad<B>("wrap loop neg", ra[i], B {0}, static_cast<B>(out[i]), want);
                }
            }
        }
        auto c {a};
        l_inc(c.data(), n);
        auto d {a};
        l_dec(d.data(), n);
        const auto s {r_sum(a.data(), n)};
        wide ref {0};
        for (std::size_t i {0}; i < n; ++i)
        {
            n_cases += 2;
            ref = wrapw<B>(ref + static_cast<wide>(ra[i]));
            if (static_cast<wide>(static_cast<B>(c[i])) != wrapw<B>(static_cast<wide>(ra[i]) + 1))
            {
                bad<B>("wrap loop ++", ra[i], B {0}, static_cast<B>(c[i]), wrapw<B>(static_cast<wide>(ra[i]) + 1));
            }
            if (static_cast<wide>(static_cast<B>(d[i])) != wrapw<B>(static_cast<wide>(ra[i]) - 1))
            {
                bad<B>("wrap loop --", ra[i], B {0}, static_cast<B>(d[i]), wrapw<B>(static_cast<wide>(ra[i]) - 1));
            }
        }
        ++n_cases;
        if (static_cast<wide>(static_cast<B>(s)) != ref)
        {
            bad<B>("wrap reduction", B {0}, B {0}, static_cast<B>(s), ref);
        }
    }
    // throwing types: checked_*, overflowing_* loops (value and flag)
    {
        std::vector<thr> a(n), b(n), out(n);
        std::vector<unsigned char> fl(n);
        for (std::size_t i {0}; i < n; ++i)
        {
            a[i] = thr {ra[i]};
            b[i] = thr {rb[i]};
        }
        using fn = void (*)(const thr*, const thr*, thr*, std::size_t);
        using ff = void (*)(const thr*, const thr*, unsigned char*, std::size_t);
        const fn chk[3] {&l_chk_add<thr>, &l_chk_sub<thr>, &l_chk_mul<thr>};
        const fn ovf[3] {&l_ovf_add<thr>, &l_ovf_sub<thr>, &l_ovf_mul<thr>};
        const ff fchk[3] {&f_chk_add<thr>, &f_chk_sub<thr>, &f_chk_mul<thr>};
        const ff fovf[3] {&f_ovf_add<thr>, &f_ovf_sub<thr>, &f_ovf_mul<thr>};
        for (int o {0}; o < 3; ++o)
        {
            chk[o](a.data(), b.data(), out.data(), n);
            fchk[o](a.data(), b.data(), fl.data(), n);
            for (std::size_t i {0}; i < n; ++i)
            {
                n_cases += 2;
                const wide r {exact(o, ra[i], rb[i])};
                const bool fits {r >= mn && r <= mx};
                const wide want {fits ? r : wide {77}};
                if (static_cast<wide>(static_cast<B>(out[i])) != want)
                {
                    bad<B>("checked loop value", ra[i], rb[i], static_cast<B>(out[i]), want);
                }
                if ((fl[i] != 0) != fits)
                {
                    bad<B>("checked loop engaged", ra[i], rb[i], fl[i], fits ? 1 : 0);
                }
            }
            ovf[o](a.data(), b.data(), out.data(), n);
            fovf[o](a.data(), b.data(), fl.data(), n);
            for (std::size_t i {0}; i < n; ++i)
            {
                n_cases += 2;
                const wide r {exact(o, ra[i], rb[i])};
                const bool fits {r >= mn && r <= mx};
                if (static_cast<wide>(static_cast<B>(out[i])) != wrapw<B>(r))
                {
                    bad<B>("overflowing loop value", ra[i], rb[i], static_cast<B>(out[i]), wrapw<B>(r));
                }
                if ((fl[i] != 0) == fits)
                {
                    bad<B>("overflowing loop flag", ra[i], rb[i], fl[i], fits ? 0 : 1);
                }
            }
        }
        // checked div and mod loops
        l_chk_div(a.data(), b.data(), out.data(), n);
        for (std::size_t i {0}; i < n; ++i)
        {
            ++n_cases;
            const bool err {rb[i] == 0 || (sgn && ra[i] == std::numeric_limits<B>::min() && rb[i] == static_cast<B>(-1))};
            const wide want {err ? wide {77} : static_cast<wide>(ra[i]) / static_cast<wide>(rb[i])};
            if (static_cast<wide>(static_cast<B>(out[i])) != want)
            {
                bad<B>("checked loop div", ra[i], rb[i], static_cast<B>(out[i]), want);
            }
        }
        l_chk_mod(a.data(), b.data(), out.data(), n);
        for (std::size_t i {0}; i < n; ++i)
        {
            ++n_cases;
            const bool err {rb[i] == 0 || (sgn && ra[i] == std::numeric_limits<B>::min() && rb[i] == static_cast<B>(-1))};
            const wide want {err ? wide {77} : static_cast<wide>(ra[i]) % static_cast<wide>(rb[i])};
            if (static_cast<wide>(static_cast<B>(out[i])) != want)
            {
                bad<B>("checked loop mod", ra[i], rb[i], static_cast<B>(out[i]), want);
            }
        }
        // counting reduction
        const auto c {r_count_ovf(a.data(), b.data(), n)};
        std::size_t ref {0};
        for (std::size_t i {0}; i < n; ++i)
        {
            const wide s {exact(0, ra[i], rb[i])};
            const wide m {exact(2, ra[i], rb[i])};
            if (!(s >= mn && s <= mx))
            {
                ++ref;
            }
            if (!(m >= mn && m <= mx))
            {
                ref += 1000003;
            }
        }
        ++n_cases;
        if (c != ref)
        {
            bad<B>("count reduction", B {0}, B {0}, static_cast<long long>(c), static_cast<long long>(ref));
        }
    }
}

int main()
{
    for (const std::size_t n : {std::size_t {1}, std::size_t {3}, std::size_t {7}, std::size_t {15}, std::size_t {16}, std::size_t {17}, std::size_t {31}, std::size_t {33}, std::size_t {64}, std::size_t {100}, std::size_t {1000}, std::size_t {65536}})
    {
        for (unsigned seed {1}; seed <= 4; ++seed)
        {
            run_type<std::int8_t>(n, seed);
            run_type<std::int16_t>(n, seed);
            run_type<std::int32_t>(n, seed);
            run_type<std::int64_t>(n, seed);
            run_type<std::uint8_t>(n, seed);
            run_type<std::uint16_t>(n, seed);
            run_type<std::uint32_t>(n, seed);
            run_type<std::uint64_t>(n, seed);
        }
    }
    std::printf("total cases %lld, bad %lld\n", n_cases, n_bad);
    return n_bad == 0 ? 0 : 1;
}
