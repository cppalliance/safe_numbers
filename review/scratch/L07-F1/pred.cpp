// Classification and comparison predicates, and the comparison operators, against bit-level
// expectations and the std:: functions (C.CMATH.CLASSIFY.1, C.CMATH.COMPARE.1, C.FLOAT.CMP.1).
#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/floats.hpp>
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <bit>
#include <cmath>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

using namespace boost::safe_numbers;

template <class F> using U = std::conditional_t<sizeof(F) == 4, std::uint32_t, std::uint64_t>;

static long long cases {0};
static int violations {0};

template <class F>
struct cls { bool nan, inf, zero, sub, sign; };

template <class F>
cls<F> classify(const U<F> b)
{
    const int fb {sizeof(F) == 4 ? 23 : 52};
    const U<F> frac {b & ((U<F> {1} << fb) - 1)};
    const U<F> ex {static_cast<U<F>>((b >> fb) & (sizeof(F) == 4 ? 0xffU : 0x7ffU))};
    const U<F> exmax {static_cast<U<F>>(sizeof(F) == 4 ? 0xffU : 0x7ffU)};
    cls<F> c {};
    c.sign = (b >> (sizeof(F) * 8 - 1)) != 0;
    c.nan = ex == exmax && frac != 0;
    c.inf = ex == exmax && frac == 0;
    c.zero = ex == 0 && frac == 0;
    c.sub = ex == 0 && frac != 0;
    return c;
}

template <class T>
[[gnu::noinline]] int unary_bits(const U<typename T::basis_type> b)
{
    using F = typename T::basis_type;
    const T x {std::bit_cast<F>(b)};
    int r {0};
    r |= isnan(x) ? 1 : 0;
    r |= isinf(x) ? 2 : 0;
    r |= isfinite(x) ? 4 : 0;
    r |= isnormal(x) ? 8 : 0;
    r |= signbit(x) ? 16 : 0;
    r |= fpclassify(x) << 8;
    return r;
}

template <class F>
int expected_bits(const U<F> b)
{
    const auto c {classify<F>(b)};
    int r {0};
    r |= c.nan ? 1 : 0;
    r |= c.inf ? 2 : 0;
    r |= (!c.nan && !c.inf) ? 4 : 0;
    r |= (!c.nan && !c.inf && !c.zero && !c.sub) ? 8 : 0;
    r |= c.sign ? 16 : 0;
    const int fc {c.nan ? FP_NAN : c.inf ? FP_INFINITE : c.zero ? FP_ZERO : c.sub ? FP_SUBNORMAL : FP_NORMAL};
    r |= fc << 8;
    return r;
}

template <class F>
[[gnu::noinline]] int std_bits(const F x)
{
    int r {0};
    r |= std::isnan(x) ? 1 : 0;
    r |= std::isinf(x) ? 2 : 0;
    r |= std::isfinite(x) ? 4 : 0;
    r |= std::isnormal(x) ? 8 : 0;
    r |= std::signbit(x) ? 16 : 0;
    r |= std::fpclassify(x) << 8;
    return r;
}

template <class T>
void check_unary(const char* ty, const U<typename T::basis_type> b)
{
    using F = typename T::basis_type;
    ++cases;
    const int got {unary_bits<T>(b)};
    const int want {expected_bits<F>(b)};
    const int sb {std_bits<F>(sn::opaque(std::bit_cast<F>(b)))};
    if (got != want || sb != want)
    {
        if (++violations <= 40)
        {
            std::printf("VIOLATION: %s predicates on bits 0x%llx: lib 0x%x expected 0x%x std 0x%x\n", ty,
                        static_cast<unsigned long long>(b), got, want, sb);
        }
    }
}

// One noinline function per operator: gcc 14 to 16 at -O2 mis-thread several float comparisons
// combined in one function, for the bare types as well (see gcc_bare_spaceship.cpp).
#define ONE(NAME, EXPR) template <class T> [[gnu::noinline]] bool NAME(const T a, const T b) { return EXPR; }
ONE(o_eq, a == b) ONE(o_ne, a != b) ONE(o_lt, a < b) ONE(o_le, a <= b) ONE(o_gt, a > b) ONE(o_ge, a >= b)
ONE(t_less, (a <=> b) == std::partial_ordering::less) ONE(t_greater, (a <=> b) == std::partial_ordering::greater)
ONE(t_equiv, (a <=> b) == std::partial_ordering::equivalent) ONE(t_unord, (a <=> b) == std::partial_ordering::unordered)
ONE(i_lt, std::is_lt(a <=> b)) ONE(i_lteq, std::is_lteq(a <=> b)) ONE(i_gt, std::is_gt(a <=> b)) ONE(i_gteq, std::is_gteq(a <=> b))
ONE(i_eq, std::is_eq(a <=> b)) ONE(i_neq, std::is_neq(a <=> b)) ONE(z_le, (a <=> b) <= 0) ONE(z_ge, (a <=> b) >= 0)
ONE(p_gt, isgreater(a, b)) ONE(p_ge, isgreaterequal(a, b)) ONE(p_lt, isless(a, b)) ONE(p_le, islessequal(a, b))
ONE(p_lg, islessgreater(a, b)) ONE(p_un, isunordered(a, b))
template <class T> [[gnu::noinline]] std::partial_ordering three(const T a, const T b) { return a <=> b; }

template <class T>
int cmp_bits(const T a, const T b)
{
    int r {0};
    r |= o_eq(a, b) ? 1 : 0;
    r |= o_ne(a, b) ? 2 : 0;
    r |= o_lt(a, b) ? 4 : 0;
    r |= o_le(a, b) ? 8 : 0;
    r |= o_gt(a, b) ? 16 : 0;
    r |= o_ge(a, b) ? 32 : 0;
    r |= t_less(a, b) ? 64 : 0;
    r |= t_greater(a, b) ? 128 : 0;
    r |= t_equiv(a, b) ? 256 : 0;
    r |= t_unord(a, b) ? 512 : 0;
    r |= i_lt(a, b) ? 1024 : 0;
    r |= i_lteq(a, b) ? 2048 : 0;
    r |= i_gt(a, b) ? 4096 : 0;
    r |= i_gteq(a, b) ? 8192 : 0;
    r |= i_eq(a, b) ? 16384 : 0;
    r |= i_neq(a, b) ? 32768 : 0;
    r |= z_le(a, b) ? (1 << 16) : 0;
    r |= z_ge(a, b) ? (1 << 17) : 0;
    r |= p_gt(a, b) ? (1 << 18) : 0;
    r |= p_ge(a, b) ? (1 << 19) : 0;
    r |= p_lt(a, b) ? (1 << 20) : 0;
    r |= p_le(a, b) ? (1 << 21) : 0;
    r |= p_lg(a, b) ? (1 << 22) : 0;
    r |= p_un(a, b) ? (1 << 23) : 0;
    // the returned ordering object must carry the same answer
    const auto o {three(a, b)};
    const int code {std::bit_cast<signed char>(o)};
    const int want {std::bit_cast<signed char>(((r >> 6) & 1) ? std::partial_ordering::less : ((r >> 7) & 1) ? std::partial_ordering::greater : ((r >> 8) & 1) ? std::partial_ordering::equivalent : std::partial_ordering::unordered)};
    r |= (code != want) ? (1 << 24) : 0;
    return r;
}

// Expected relation from the bit patterns: -1 less, 0 equal, 1 greater, 2 unordered
template <class F>
int relation(const U<F> a, const U<F> b)
{
    const auto ca {classify<F>(a)};
    const auto cb {classify<F>(b)};
    if (ca.nan || cb.nan) { return 2; }
    if (ca.zero && cb.zero) { return 0; }
    const U<F> signbit {U<F> {1} << (sizeof(F) * 8 - 1)};
    // map to a monotone unsigned key
    const auto key {[&](const U<F> x) { return (x & signbit) != 0 ? static_cast<U<F>>(~x) : static_cast<U<F>>(x | signbit); }};
    const auto ka {key(a)};
    const auto kb {key(b)};
    return ka < kb ? -1 : ka > kb ? 1 : 0;
}

static int expected_cmp(const int rel)
{
    const bool lt {rel == -1}, eq {rel == 0}, gt {rel == 1}, un {rel == 2};
    int r {0};
    r |= eq ? 1 : 0;
    r |= !eq ? 2 : 0;
    r |= lt ? 4 : 0;
    r |= (lt || eq) ? 8 : 0;
    r |= gt ? 16 : 0;
    r |= (gt || eq) ? 32 : 0;
    r |= lt ? 64 : 0;
    r |= gt ? 128 : 0;
    r |= eq ? 256 : 0;
    r |= un ? 512 : 0;
    r |= lt ? 1024 : 0;
    r |= (lt || eq) ? 2048 : 0;
    r |= gt ? 4096 : 0;
    r |= (gt || eq) ? 8192 : 0;
    r |= eq ? 16384 : 0;
    r |= !eq ? 32768 : 0;
    r |= (lt || eq) ? (1 << 16) : 0;
    r |= (gt || eq) ? (1 << 17) : 0;
    r |= gt ? (1 << 18) : 0;
    r |= (gt || eq) ? (1 << 19) : 0;
    r |= lt ? (1 << 20) : 0;
    r |= (lt || eq) ? (1 << 21) : 0;
    r |= (lt || gt) ? (1 << 22) : 0;
    r |= un ? (1 << 23) : 0;
    return r;
}

template <class T>
void check_cmp(const char* ty, const U<typename T::basis_type> a, const U<typename T::basis_type> b)
{
    using F = typename T::basis_type;
    ++cases;
    const int got {cmp_bits<T>(T {sn::opaque(std::bit_cast<F>(a))}, T {sn::opaque(std::bit_cast<F>(b))})};
    const int want {expected_cmp(relation<F>(a, b))};
    if (got != want)
    {
        if (++violations <= 40)
        {
            std::printf("VIOLATION: %s compare a=0x%llx b=0x%llx: lib 0x%x expected 0x%x (diff 0x%x)\n", ty,
                        static_cast<unsigned long long>(a), static_cast<unsigned long long>(b), got, want, got ^ want);
        }
    }
}

template <class T>
void run_cmp(const char* ty, const std::size_t nrandom)
{
    using F = typename T::basis_type;
    std::vector<U<F>> v;
    for (const auto b : sn::edges::float_edges<F>) { v.push_back(b); }
    std::mt19937_64 g {99};
    for (int i {0}; i < 200; ++i) { v.push_back(static_cast<U<F>>(g())); }
    for (const auto a : v) { for (const auto b : v) { check_cmp<T>(ty, a, b); } }
    for (std::size_t i {0}; i < nrandom; ++i)
    {
        const auto a {static_cast<U<F>>(g())};
        auto b {static_cast<U<F>>(g())};
        if ((i & 7) == 0) { b = a; }
        if ((i & 7) == 1) { b = a ^ (U<F> {1} << (sizeof(F) * 8 - 1)); }
        if ((i & 7) == 2) { b = a + 1; }
        check_cmp<T>(ty, a, b);
    }
}

int main(int argc, char** argv)
{
    const std::uint64_t step {argc > 1 ? std::stoull(argv[1]) : 1};
    for (std::uint64_t b {0}; b <= 0xffffffffULL; b += step)
    {
        check_unary<f32>("f32", static_cast<std::uint32_t>(b));
    }
    for (const auto b : sn::edges::float_edges<float>) { check_unary<f32>("f32", b); check_unary<sat_f32>("sat_f32", b); check_unary<basic_f32<sn::recording_handler>>("h_f32", b); }
    for (const auto b : sn::edges::float_edges<double>) { check_unary<f64>("f64", b); check_unary<sat_f64>("sat_f64", b); check_unary<basic_f64<sn::recording_handler>>("h_f64", b); }
    std::mt19937_64 g {7};
    for (std::uint64_t i {0}; i < (1ULL << 27) / step; ++i) { check_unary<f64>("f64", g()); }
    // every exponent with a few fractions
    for (std::uint64_t e {0}; e < 0x800; ++e)
    {
        for (const std::uint64_t f : {0ULL, 1ULL, 0x8000000000000ULL, 0xfffffffffffffULL, 0x7ffffffffffffULL})
        {
            check_unary<f64>("f64", (e << 52) | f);
            check_unary<f64>("f64", (e << 52) | f | (1ULL << 63));
        }
    }
    std::printf("unary cases %lld violations %d\n", cases, violations);

    const std::size_t n {static_cast<std::size_t>(20000000 / step)};
    run_cmp<f32>("f32", n);
    run_cmp<f64>("f64", n);
    run_cmp<sat_f32>("sat_f32", n / 10);
    run_cmp<sat_f64>("sat_f64", n / 10);
    run_cmp<basic_f32<sn::recording_handler>>("h_f32", n / 10);
    run_cmp<basic_f64<sn::recording_handler>>("h_f64", n / 10);
    std::printf("total cases %lld violations %d\n", cases, violations);
    return violations == 0 ? 0 : 1;
}
