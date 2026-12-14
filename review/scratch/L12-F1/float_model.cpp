// test/theorems/floats.why transcribed: classify_add/sub/mul/div, compare, eq, and the
// real-number lemmas (*_overflow_sound, *_underflow_sound, *_finite_no_error) with exact
// rationals (cpp_int). Compared with f32/f64 through the public API.
#include <boost/safe_numbers/floats.hpp>
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <bit>
#include <cmath>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;

long long g_cases {0};
long long g_exact {0};
long long g_bad {0};
long long g_ro_pos {0};
long long g_ro_neg {0};
long long g_near {0};

enum class cat { NoError, Overflow, Underflow, DivByZero, NanOp, InvalidOp };
enum class ord { Less, Greater, Equivalent, Unordered };
enum class op { add, sub, mul, div };

const char* cat_name(const cat c)
{
    constexpr const char* n[] {"NoError", "Overflow", "Underflow", "DivByZero", "NanOp", "InvalidOp"};
    return n[static_cast<int>(c)];
}

template <class F>
struct fmt
{
    using bits = std::conditional_t<sizeof(F) == 4, std::uint32_t, std::uint64_t>;
    static constexpr int p {sizeof(F) == 4 ? 24 : 53};
    static constexpr int ebits {sizeof(F) == 4 ? 8 : 11};
    static constexpr int emax {sizeof(F) == 4 ? 127 : 1023};
    static constexpr bits sign {bits {1} << (sizeof(F) * 8 - 1)};
    static constexpr bits frac {(bits {1} << (p - 1)) - 1};
    static constexpr bits expm {static_cast<bits>(~(sign | frac))};
    static constexpr bits quiet {bits {1} << (p - 2)};

    // ieee_float predicates on the bit pattern
    static constexpr bool is_nan(bits b) { return (b & expm) == expm && (b & frac) != 0; }
    static constexpr bool is_infinite(bits b) { return (b & ~sign) == expm; }
    static constexpr bool is_finite(bits b) { return (b & expm) != expm; }
    static constexpr bool is_zero(bits b) { return (b & ~sign) == 0; }
    static constexpr bool is_negative(bits b) { return !is_nan(b) && (b & sign) != 0; }
    static constexpr bool is_positive(bits b) { return !is_nan(b) && (b & sign) == 0; }
    static constexpr bool same_sign(bits x, bits y) { return (is_positive(x) && is_positive(y)) || (is_negative(x) && is_negative(y)); }
    static constexpr bool diff_sign(bits x, bits y) { return (is_positive(x) && is_negative(y)) || (is_negative(x) && is_positive(y)); }
    // The abstract is_signaling, refined at the bit level (IEEE 754-2008 6.2.1)
    static constexpr bool is_signaling(bits b) { return is_nan(b) && (b & quiet) == 0; }

    // Ordered comparison from the bits, non-NaN operands only (+0 and -0 share key 0)
    static constexpr std::int64_t key(bits b)
    {
        const auto mag {static_cast<std::int64_t>(b & ~sign)};
        return (b & sign) != 0 ? -mag : mag;
    }
    static constexpr bool lt(bits x, bits y) { return !is_nan(x) && !is_nan(y) && key(x) < key(y); }
    static constexpr bool gt(bits x, bits y) { return !is_nan(x) && !is_nan(y) && key(x) > key(y); }
    static constexpr bool eq(bits x, bits y) { return !is_nan(x) && !is_nan(y) && key(x) == key(y); }

    // Exact value of a finite pattern as num * 2^exp2
    static void exact(bits b, big& num, int& exp2)
    {
        const int e {static_cast<int>((b & expm) >> (p - 1))};
        const bits f {static_cast<bits>(b & frac)};
        if (e == 0)
        {
            num = big {f};
            exp2 = 1 - emax - (p - 1);
        }
        else
        {
            num = big {static_cast<bits>(f | (bits {1} << (p - 1)))};
            exp2 = e - emax - (p - 1);
        }
        if ((b & sign) != 0)
        {
            num = -num;
        }
    }
};

// floats.why classify_* (r is the native result bits)
template <class F>
cat classify(const op o, const typename fmt<F>::bits x, const typename fmt<F>::bits y, const typename fmt<F>::bits r)
{
    using M = fmt<F>;
    if (M::is_finite(r)) { return cat::NoError; }
    if (M::is_signaling(x) || M::is_signaling(y)) { return cat::InvalidOp; }
    switch (o)
    {
        case op::add:
            if (M::is_infinite(x) && M::is_infinite(y) && M::diff_sign(x, y)) { return cat::InvalidOp; }
            break;
        case op::sub:
            if (M::is_infinite(x) && M::is_infinite(y) && M::same_sign(x, y)) { return cat::InvalidOp; }
            break;
        case op::mul:
            if ((M::is_zero(x) && M::is_infinite(y)) || (M::is_infinite(x) && M::is_zero(y))) { return cat::InvalidOp; }
            break;
        case op::div:
            if (M::is_zero(x) && M::is_zero(y)) { return cat::InvalidOp; }
            if (M::is_infinite(x) && M::is_infinite(y)) { return cat::InvalidOp; }
            if (M::is_zero(y) && !M::is_infinite(x) && !M::is_nan(x)) { return cat::DivByZero; }
            break;
    }
    if (M::is_nan(x) || M::is_nan(y)) { return cat::NanOp; }
    if (M::is_positive(r)) { return cat::Overflow; }
    return cat::Underflow;
}

// The real-number side: +1 exact result rounds to +inf, -1 to -inf, 0 no_overflow.
// no_overflow RNE v  <=>  |v| < (2^p - 1/2) * 2^(emax - p + 1); v = num / den * 2^e2.
template <class F>
int real_overflow(const op o, const typename fmt<F>::bits x, const typename fmt<F>::bits y)
{
    using M = fmt<F>;
    big nx {}, ny {};
    int ex {0}, ey {0};
    M::exact(x, nx, ex);
    M::exact(y, ny, ey);
    big num {}, den {1};
    int e2 {0};
    switch (o)
    {
        case op::add:
        case op::sub:
        {
            const int e {ex < ey ? ex : ey};
            const big a {nx << (ex - e)};
            const big b {ny << (ey - e)};
            num = o == op::add ? big {a + b} : big {a - b};
            e2 = e;
            break;
        }
        case op::mul:
            num = nx * ny;
            e2 = ex + ey;
            break;
        case op::div:
            num = nx;
            den = ny;
            e2 = ex - ey;
            break;
    }
    if (den < 0)
    {
        den = -den;
        num = -num;
    }
    // |num| * 2^e2 / den  >=  (2^(p+1) - 1) * 2^(emax - p)   (threshold doubled to stay integral)
    big lhs {num < 0 ? big {-num} : num};
#ifdef PLANT_THRESHOLD
    big rhs {((big {1} << (M::p + 1)) - 2) * den};
#else
    big rhs {((big {1} << (M::p + 1)) - 1) * den};
#endif
    const int shift {e2 - (M::emax - M::p)};
    if (shift >= 0) { lhs <<= shift; } else { rhs <<= -shift; }
    if (lhs >= rhs)
    {
        ++(num < 0 ? g_ro_neg : g_ro_pos);
        return num < 0 ? -1 : 1;
    }
    // Within a factor 2 below the threshold
    if (lhs * 2 >= rhs)
    {
        ++g_near;
    }
    return 0;
}

template <class F>
[[gnu::noinline]] F native(const op o, const F a, const F b)
{
    volatile F va {a};
    volatile F vb {b};
    const F x {va};
    const F y {vb};
    switch (o)
    {
        case op::add: return x + y;
        case op::sub: return x - y;
        case op::mul: return x * y;
        default: return x / y;
    }
}

const char* kind_cat(const error_kind k)
{
    switch (k)
    {
        case error_kind::overflow: return "Overflow";
        case error_kind::underflow: return "Underflow";
        case error_kind::divide_by_zero: return "DivByZero";
        case error_kind::nan_operation: return "NanOp";
        case error_kind::invalid_operation: return "InvalidOp";
        default: return "?";
    }
}

// The exact source patterns the comment at float_basis.hpp:98-99 names, one function each
template <class S> [[gnu::noinline]] bool sp_le0(const S a, const S b) { return (a <=> b) <= 0; }
template <class S> [[gnu::noinline]] bool sp_ge0(const S a, const S b) { return (a <=> b) >= 0; }
template <class S> [[gnu::noinline]] bool sp_lt0(const S a, const S b) { return (a <=> b) < 0; }
template <class S> [[gnu::noinline]] bool sp_gt0(const S a, const S b) { return (a <=> b) > 0; }
template <class S> [[gnu::noinline]] bool sp_eq0(const S a, const S b) { return (a <=> b) == 0; }
template <class S> [[gnu::noinline]] bool sp_ne0(const S a, const S b) { return (a <=> b) != 0; }
template <class S> [[gnu::noinline]] bool sp_is_lteq(const S a, const S b) { return std::is_lteq(a <=> b); }
template <class S> [[gnu::noinline]] bool sp_is_gteq(const S a, const S b) { return std::is_gteq(a <=> b); }

template <class F, class S, class H, class Sat>
void check(const typename fmt<F>::bits xb, const typename fmt<F>::bits yb, const bool with_exact)
{
    using M = fmt<F>;
    using bits = typename M::bits;
    const F xf {std::bit_cast<F>(xb)};
    const F yf {std::bit_cast<F>(yb)};
    const H hx {sn::opaque(xf)};
    const H hy {sn::opaque(yf)};
    const S sx {sn::opaque(xf)};
    const S sy {sn::opaque(yf)};
    const Sat tx {sn::opaque(xf)};
    const Sat ty {sn::opaque(yf)};

    for (const auto o : {op::add, op::sub, op::mul, op::div})
    {
        const bits rb {std::bit_cast<bits>(native<F>(o, xf, yf))};
        const cat want {classify<F>(o, xb, yb, rb)};
        sn::reset_record();
        H hr {};
        std::pair<S, bool> ov {};
        Sat tr {};
        switch (o)
        {
            case op::add: hr = hx + hy; ov = overflowing_add(sx, sy); tr = tx + ty; break;
            case op::sub: hr = hx - hy; ov = overflowing_sub(sx, sy); tr = tx - ty; break;
            case op::mul: hr = hx * hy; ov = overflowing_mul(sx, sy); tr = tx * ty; break;
            case op::div: hr = hx / hy; ov = overflowing_div(sx, sy); tr = tx / ty; break;
        }
        const int calls {sn::record().calls};
        const std::string got {calls == 0 ? "NoError" : kind_cat(sn::record().last.kind)};
        const auto same {[&](const F v) {
            const bits vb {std::bit_cast<bits>(v)};
            return vb == rb || (M::is_nan(vb) && M::is_nan(rb));
        }};
        ++g_cases;
        bool bad {got != cat_name(want) || calls > 1 || !same(static_cast<F>(hr)) || !same(static_cast<F>(ov.first)) ||
                  ov.second != !M::is_finite(rb) || !same(static_cast<F>(tr))};
        std::string why {};
        if (with_exact && M::is_finite(xb) && M::is_finite(yb) && !(o == op::div && M::is_zero(yb)))
        {
            ++g_exact;
            const int ro {real_overflow<F>(o, xb, yb)};
            // *_overflow_sound, *_underflow_sound, *_finite_no_error
            const cat real_want {ro > 0 ? cat::Overflow : (ro < 0 ? cat::Underflow : cat::NoError)};
            if (real_want != want || got != cat_name(real_want))
            {
                bad = true;
                why = std::string {" real-number lemma wants "} + cat_name(real_want);
            }
        }
        if (bad && g_bad++ < 40)
        {
            std::printf("MISMATCH f%zu op=%d x=0x%llx y=0x%llx native=0x%llx model=%s lib=%s calls=%d flag=%d%s\n", sizeof(F) * 8,
                        static_cast<int>(o), static_cast<unsigned long long>(xb), static_cast<unsigned long long>(yb),
                        static_cast<unsigned long long>(rb), cat_name(want), got.c_str(), calls, ov.second ? 1 : 0, why.c_str());
        }
    }

    // compare, eq (floats.why:170-174, 383-413)
    const ord want {(M::is_nan(xb) || M::is_nan(yb)) ? ord::Unordered : (M::lt(xb, yb) ? ord::Less : (M::gt(xb, yb) ? ord::Greater : ord::Equivalent))};
    const auto c {sx <=> sy};
    const ord got {c == std::partial_ordering::less ? ord::Less : (c == std::partial_ordering::greater ? ord::Greater :
                   (c == std::partial_ordering::equivalent ? ord::Equivalent : ord::Unordered))};
    const bool eqm {M::eq(xb, yb)};
    ++g_cases;
    if (got != want || (sx == sy) != eqm || (sx != sy) != !eqm || (sx < sy) != M::lt(xb, yb) || (sx > sy) != M::gt(xb, yb) ||
        (sx <= sy) != (M::lt(xb, yb) || eqm) || (sx >= sy) != (M::gt(xb, yb) || eqm) ||
        (hx <=> hy) != c || (tx <=> ty) != c || (hx == hy) != eqm || (tx == ty) != eqm ||
        sp_le0(sx, sy) != (want == ord::Less || want == ord::Equivalent) || sp_ge0(sx, sy) != (want == ord::Greater || want == ord::Equivalent) ||
        sp_lt0(sx, sy) != (want == ord::Less) || sp_gt0(sx, sy) != (want == ord::Greater) ||
        sp_eq0(sx, sy) != (want == ord::Equivalent) || sp_ne0(sx, sy) != (want != ord::Equivalent) ||
        sp_is_lteq(sx, sy) != (want == ord::Less || want == ord::Equivalent) || sp_is_gteq(sx, sy) != (want == ord::Greater || want == ord::Equivalent) ||
        sp_le0(hx, hy) != (want == ord::Less || want == ord::Equivalent) || sp_ge0(tx, ty) != (want == ord::Greater || want == ord::Equivalent))
    {
        if (g_bad++ < 40)
        {
            std::printf("MISMATCH f%zu compare x=0x%llx y=0x%llx model=%d lib=%d\n", sizeof(F) * 8,
                        static_cast<unsigned long long>(xb), static_cast<unsigned long long>(yb), static_cast<int>(want), static_cast<int>(got));
        }
    }
}

template <class F, class S, class H, class Sat>
void run(const char* name, const int random_count)
{
    using M = fmt<F>;
    using bits = typename M::bits;
    std::vector<bits> edges {};
    for (const auto b : sn::edges::float_edges<F>)
    {
        edges.push_back(static_cast<bits>(b));
    }
    const long long before {g_cases};
    for (const auto x : edges)
    {
        for (const auto y : edges)
        {
            check<F, S, H, Sat>(x, y, true);
        }
    }
    std::mt19937_64 rng {0xf10a7ULL + sizeof(F)};
    const F fmax {std::numeric_limits<F>::max()};
    const auto step {[&](const F v, const int k) {
        bits b {std::bit_cast<bits>(v)};
        b = static_cast<bits>(b + static_cast<bits>(static_cast<std::int64_t>(k)));
        return b;
    }};
    for (int i {0}; i < random_count; ++i)
    {
        // A random finite x with a biased exponent, and partners on the overflow frontier of each op
        const bits xb {static_cast<bits>(rng() & ~M::expm) | static_cast<bits>((static_cast<bits>(rng() % (2 * M::emax + 1)) << (M::p - 1)) & M::expm)};
        const F x {std::bit_cast<F>(xb)};
        const bits rb {static_cast<bits>(rng())};
        const int k {static_cast<int>(rng() % 9) - 4};
        check<F, S, H, Sat>(xb, rb, i % 8 == 0);                                   // random bits partner
        check<F, S, H, Sat>(xb, step(native<F>(op::div, fmax, x), k), true);       // x * y near max
        check<F, S, H, Sat>(xb, step(native<F>(op::div, x, fmax), k), true);       // x / y near max
        const bits nearmax {static_cast<bits>(std::bit_cast<bits>(fmax) - static_cast<bits>(rng() % 64))};
        const F big_x {std::bit_cast<F>(static_cast<bits>(nearmax | (xb & M::sign)))};
        const F gap {native<F>(op::sub, (xb & M::sign) != 0 ? -fmax : fmax, big_x)};
        const F half_ulp {std::ldexp(F {1}, M::emax - M::p)};
        check<F, S, H, Sat>(std::bit_cast<bits>(big_x), step(native<F>(op::add, gap, (xb & M::sign) != 0 ? -half_ulp : half_ulp), k), true); // sum near max + ulp/2
        check<F, S, H, Sat>(std::bit_cast<bits>(big_x), step(native<F>(op::sub, F {0}, native<F>(op::add, gap, (xb & M::sign) != 0 ? -half_ulp : half_ulp)), k), true);
    }
    std::printf("%s: cases=%lld exact-checked=%lld (real +overflow %lld, -overflow %lld, within 2x below %lld) bad=%lld\n", name, g_cases - before, g_exact, g_ro_pos, g_ro_neg, g_near, g_bad);
}

int main(int argc, char** argv)
{
    const int rc {argc > 1 ? std::atoi(argv[1]) : 400000};
    using Hd = sn::recording_handler;
    run<float, f32, basic_f32<Hd>, sat_f32>("f32", rc);
    run<double, f64, basic_f64<Hd>, sat_f64>("f64", rc);
    return g_bad != 0 ? 1 : 0;
}
