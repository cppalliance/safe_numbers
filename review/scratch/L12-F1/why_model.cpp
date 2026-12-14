// WhyML predicates of test/theorems/{unsigned,signed}_integers.why transcribed into cpp_int,
// compared with what the C++ delivers through the public API:
//   overflowing_* (value = model wrap, flag = model *_detected and *_overflows),
//   checked_*     (engaged iff not *_overflows),
//   basic_*<recording_handler> operators (called iff detected; kind = direction; fallback = wrap).
// The transcription uses only mathematical integers (cpp_int) and the definitions in the .why files.
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using big = boost::multiprecision::cpp_int;

long long g_cases {0};
long long g_bad {0};

void fail(const char* type, const char* what, const big& a, const big& b, const std::string& detail)
{
    if (g_bad++ < 60)
    {
        std::printf("MISMATCH %s %s a=%s b=%s: %s\n", type, what, a.str().c_str(), b.str().c_str(), detail.c_str());
    }
}

// ---- int.EuclideanDivision and int.ComputerDivision ----
big ediv(const big& n, const big& d) // floor for d > 0 (only use here)
{
    big q {n / d};
    if ((n % d) < 0)
    {
        q -= 1;
    }
    return q;
}
big emod(const big& n, const big& d)
{
    big r {n % d};
    if (r < 0)
    {
        r += d;
    }
    return r;
}
big cdiv(const big& n, const big& d) { return n / d; } // truncation
big cmod(const big& n, const big& d) { return n % d; } // sign of the dividend

big pow2(const int n) { return big {1} << n; }

// ---- SignedBounds / SignedWrap ----
big max_s(const int n) { return pow2(n - 1) - 1; }
big min_s(const int n) { return -pow2(n - 1); }
big abs_s(const big& x) { return x >= 0 ? x : big {-x}; }
big s_wrap(const big& s, const int n)
{
    const big u {emod(s, pow2(n))};
    return u < pow2(n - 1) ? u : big {u - pow2(n)};
}

const char* kind_name(const error_kind k)
{
    switch (k)
    {
        case error_kind::overflow: return "overflow";
        case error_kind::underflow: return "underflow";
        case error_kind::divide_by_zero: return "divide_by_zero";
        default: return "?";
    }
}

// Runs a handler-type operation and returns "" (not called) or "kind:fallback"
template <class HT, class Fn>
std::string handler_outcome(Fn&& fn, big& value)
{
    using B = typename HT::basis_type;
    sn::reset_record();
    const HT r {fn()};
    value = so::to_z(r);
    if (sn::record().calls == 0)
    {
        return "";
    }
    return std::string {kind_name(sn::record().last.kind)} + ":" + so::to_z(sn::last_fallback<B>()).str() +
           (sn::record().calls > 1 ? ":multiple-calls" : "");
}

template <class UT, class HT>
void check_unsigned(const char* name, const int n, const big& a, const big& b)
{
    const big max_int {pow2(n) - 1};
    const UT x {sn::opaque(so::from_z<UT>(a))};
    const UT y {sn::opaque(so::from_z<UT>(b))};
    const HT hx {sn::opaque(so::from_z<HT>(a))};
    const HT hy {sn::opaque(so::from_z<HT>(b))};
    big hv {};

    // ---- addition: add_detected = ult (add a b) a; add_overflows = a + b > max_int ----
    {
        const big add_ab {emod(a + b, pow2(n))};
#ifdef PLANT_MODEL
        const bool detected {add_ab <= a};
#else
        const bool detected {add_ab < a};
#endif
        const bool overflows {a + b > max_int};
        const auto [v, f] {overflowing_add(x, y)};
        const auto c {checked_add(x, y)};
        const auto h {handler_outcome<HT>([&] { return hx + hy; }, hv)};
        ++g_cases;
        if (detected != overflows) { fail(name, "add lemma", a, b, "add_detected != add_overflows"); }
        if (so::to_z(v) != add_ab || f != detected) { fail(name, "overflowing_add", a, b, "value or flag differs from the model"); }
        if (c.has_value() == overflows || (c && so::to_z(*c) != a + b)) { fail(name, "checked_add", a, b, "differs from add_overflows / add_correctness"); }
        if (h != (detected ? "overflow:" + add_ab.str() : std::string {}) || hv != add_ab) { fail(name, "handler +", a, b, h); }
    }
    // ---- subtraction: sub_detected = ugt (sub a b) a; sub_underflows = a < b ----
    {
        const big sub_ab {emod(a - b, pow2(n))};
        const bool detected {sub_ab > a};
        const bool underflows {a < b};
        const auto [v, f] {overflowing_sub(x, y)};
        const auto c {checked_sub(x, y)};
        const auto h {handler_outcome<HT>([&] { return hx - hy; }, hv)};
        ++g_cases;
        if (detected != underflows) { fail(name, "sub lemma", a, b, "sub_detected != sub_underflows"); }
        if (so::to_z(v) != sub_ab || f != detected) { fail(name, "overflowing_sub", a, b, "value or flag differs from the model"); }
        if (c.has_value() == underflows || (c && so::to_z(*c) != a - b)) { fail(name, "checked_sub", a, b, "differs from sub_underflows / sub_correctness"); }
        if (h != (detected ? "underflow:" + sub_ab.str() : std::string {}) || hv != sub_ab) { fail(name, "handler -", a, b, h); }
    }
    // ---- multiplication: mul_div_check = b <> 0 /\ a > div max_int b; mul_overflows = a * b > max_int ----
    {
        const big mul_ab {emod(a * b, pow2(n))};
        const bool div_check {b != 0 && a > ediv(max_int, b)};
        const bool overflows {a * b > max_int};
        const auto [v, f] {overflowing_mul(x, y)};
        const auto c {checked_mul(x, y)};
        const auto h {handler_outcome<HT>([&] { return hx * hy; }, hv)};
        ++g_cases;
        if (div_check != overflows) { fail(name, "mul lemma", a, b, "mul_div_check != mul_overflows"); }
        if (so::to_z(v) != mul_ab || f != div_check) { fail(name, "overflowing_mul", a, b, "value or flag differs from the model"); }
        if (c.has_value() == overflows || (c && so::to_z(*c) != a * b)) { fail(name, "checked_mul", a, b, "differs from mul_overflows / mul_correctness"); }
        if (h != (div_check ? "overflow:" + mul_ab.str() : std::string {}) || hv != mul_ab) { fail(name, "handler *", a, b, h); }
    }
    // ---- division and modulo: udiv = div, urem = mod for b <> 0 ----
    {
        const auto cd {checked_div(x, y)};
        const auto cm {checked_mod(x, y)};
        ++g_cases;
        if (b != 0)
        {
            const auto [dv, df] {overflowing_div(x, y)};
            const auto [mv, mf] {overflowing_mod(x, y)};
            const auto hd {handler_outcome<HT>([&] { return hx / hy; }, hv)};
            const big hdv {hv};
            const auto hm {handler_outcome<HT>([&] { return hx % hy; }, hv)};
            if (so::to_z(dv) != ediv(a, b) || df || !cd || so::to_z(*cd) != ediv(a, b) || !hd.empty() || hdv != ediv(a, b))
            {
                fail(name, "div", a, b, "differs from div_correctness");
            }
            if (so::to_z(mv) != emod(a, b) || mf || !cm || so::to_z(*cm) != emod(a, b) || !hm.empty() || hv != emod(a, b))
            {
                fail(name, "mod", a, b, "differs from mod_correctness");
            }
        }
        else
        {
            const auto hd {handler_outcome<HT>([&] { return hx / hy; }, hv)};
            const auto hm {handler_outcome<HT>([&] { return hx % hy; }, hv)};
            if (cd || cm || hd != "divide_by_zero:" + a.str() || hm != "divide_by_zero:" + a.str())
            {
                fail(name, "div/mod by zero", a, b, hd + " " + hm);
            }
        }
    }
}

template <class ST, class HT>
void check_signed(const char* name, const int n, const big& a, const big& b)
{
    const big mx {max_s(n)};
    const big mn {min_s(n)};
    const ST x {sn::opaque(so::from_z<ST>(a))};
    const ST y {sn::opaque(so::from_z<ST>(b))};
    const HT hx {sn::opaque(so::from_z<HT>(a))};
    const HT hy {sn::opaque(so::from_z<HT>(b))};
    big hv {};

    // ---- addition: sadd_detected, sadd_overflows ----
    {
        const big r {s_wrap(a + b, n)};
        const bool detected {((a >= 0) == (b >= 0)) && ((a >= 0) != (r >= 0))};
        const bool overflows {a + b < -pow2(n - 1) || a + b >= pow2(n - 1)};
        const auto [v, f] {overflowing_add(x, y)};
        const auto c {checked_add(x, y)};
        const auto h {handler_outcome<HT>([&] { return hx + hy; }, hv)};
        ++g_cases;
        // Direction has no lemma: the exact sum decides it
        const std::string want {!overflows ? std::string {} : (a + b > mx ? "overflow:" : "underflow:") + r.str()};
        if (detected != overflows) { fail(name, "sadd lemma", a, b, "sadd_detected != sadd_overflows"); }
        if (so::to_z(v) != r || f != detected) { fail(name, "overflowing_add", a, b, "value or flag differs from the model"); }
        if (c.has_value() == overflows || (c && so::to_z(*c) != a + b)) { fail(name, "checked_add", a, b, "differs from sadd_overflows / sadd_correctness"); }
        if (h != want || hv != r) { fail(name, "handler +", a, b, h + " want " + want); }
    }
    // ---- subtraction: ssub_detected, ssub_overflows ----
    {
        const big r {s_wrap(a - b, n)};
        const bool detected {((a >= 0) != (b >= 0)) && ((a >= 0) != (r >= 0))};
        const bool overflows {a - b < -pow2(n - 1) || a - b >= pow2(n - 1)};
        const auto [v, f] {overflowing_sub(x, y)};
        const auto c {checked_sub(x, y)};
        const auto h {handler_outcome<HT>([&] { return hx - hy; }, hv)};
        ++g_cases;
        const std::string want {!overflows ? std::string {} : (a - b > mx ? "overflow:" : "underflow:") + r.str()};
        if (detected != overflows) { fail(name, "ssub lemma", a, b, "ssub_detected != ssub_overflows"); }
        if (so::to_z(v) != r || f != detected) { fail(name, "overflowing_sub", a, b, "value or flag differs from the model"); }
        if (c.has_value() == overflows || (c && so::to_z(*c) != a - b)) { fail(name, "checked_sub", a, b, "differs from ssub_overflows / ssub_correctness"); }
        if (h != want || hv != r) { fail(name, "handler -", a, b, h + " want " + want); }
    }
    // ---- multiplication: signed_div_check, mul_overflows_s, wrap_mul_s ----
    {
        const big r {s_wrap(a * b, n)};
#ifdef PLANT_MODEL
        // Planted fault: the same-sign bound for every sign combination
        const big max_magnitude {mx};
#else
        const big max_magnitude {((a >= 0) == (b >= 0)) ? mx : pow2(n - 1)};
#endif
        const bool div_check {b != 0 && abs_s(a) > ediv(max_magnitude, abs_s(b))};
        const bool overflows {a * b > mx || a * b < mn};
        const auto [v, f] {overflowing_mul(x, y)};
        const auto c {checked_mul(x, y)};
        const auto h {handler_outcome<HT>([&] { return hx * hy; }, hv)};
        ++g_cases;
        const std::string want {!overflows ? std::string {} : (a * b > mx ? "overflow:" : "underflow:") + r.str()};
        if (div_check != overflows) { fail(name, "smul lemma", a, b, "signed_div_check != mul_overflows_s"); }
        if (so::to_z(v) != r || f != div_check) { fail(name, "overflowing_mul", a, b, "value or flag differs from the model"); }
        if (c.has_value() == overflows || (c && so::to_z(*c) != a * b)) { fail(name, "checked_mul", a, b, "differs from mul_overflows_s / mul_correctness"); }
        if (h != want || hv != r) { fail(name, "handler *", a, b, h + " want " + want); }
    }
    // ---- division and modulo: sdiv_overflows; CD.div, CD.mod ----
    {
        const auto cd {checked_div(x, y)};
        const auto cm {checked_mod(x, y)};
        const auto hd {handler_outcome<HT>([&] { return hx / hy; }, hv)};
        const big hdv {hv};
        const auto hm {handler_outcome<HT>([&] { return hx % hy; }, hv)};
        ++g_cases;
        if (b == 0)
        {
            if (cd || cm || hd != "divide_by_zero:" + a.str() || hm != "divide_by_zero:" + a.str())
            {
                fail(name, "div/mod by zero", a, b, hd + " " + hm);
            }
        }
        else if (a == mn && b == -1)
        {
            const auto [dv, df] {overflowing_div(x, y)};
            const auto [mv, mf] {overflowing_mod(x, y)};
            if (cd || cm || hd != "overflow:" + mn.str() || hm != "overflow:0" || so::to_z(dv) != mn || !df || so::to_z(mv) != 0 || !mf)
            {
                fail(name, "MIN / -1, MIN % -1", a, b, hd + " " + hm);
            }
        }
        else
        {
            const auto [dv, df] {overflowing_div(x, y)};
            const auto [mv, mf] {overflowing_mod(x, y)};
            if (so::to_z(dv) != cdiv(a, b) || df || !cd || so::to_z(*cd) != cdiv(a, b) || !hd.empty() || hdv != cdiv(a, b))
            {
                fail(name, "div", a, b, "differs from sdiv_correctness");
            }
            if (so::to_z(mv) != cmod(a, b) || mf || !cm || so::to_z(*cm) != cmod(a, b) || !hm.empty() || hv != cmod(a, b))
            {
                fail(name, "mod", a, b, "differs from srem_correctness");
            }
        }
    }
    // ---- unary minus (neg_overflows), ++ (inc_biconditional), -- (dec_biconditional) on a ----
    {
        ++g_cases;
        const auto hn {handler_outcome<HT>([&] { return -hx; }, hv)};
        if (hn != (a == mn ? "overflow:" + mn.str() : std::string {}) || hv != s_wrap(-a, n)) { fail(name, "unary minus", a, b, hn); }
        const auto hi {handler_outcome<HT>([&] { auto t {hx}; ++t; return t; }, hv)};
        if (hi != (a == mx ? "overflow:" + mn.str() : std::string {}) || hv != s_wrap(a + 1, n)) { fail(name, "++", a, b, hi); }
        const auto hdc {handler_outcome<HT>([&] { auto t {hx}; --t; return t; }, hv)};
        if (hdc != (a == mn ? "underflow:" + mx.str() : std::string {}) || hv != s_wrap(a - 1, n)) { fail(name, "--", a, b, hdc); }
    }
}

std::vector<big> values(const int n, const bool is_signed, const int random_count, std::mt19937_64& rng)
{
    std::vector<big> v {};
    const big lo {is_signed ? min_s(n) : big {0}};
    const big hi {is_signed ? max_s(n) : big {pow2(n) - 1}};
    if (n == 8)
    {
        for (big x {lo}; x <= hi; ++x)
        {
            v.push_back(x);
        }
        return v;
    }
    v = sn::edges::int_edges_z(n, is_signed);
    for (int i {0}; i < random_count; ++i)
    {
        // Uniform bit length, then random bits
        const int len {static_cast<int>(rng() % static_cast<unsigned>(n + 1))};
        big x {0};
        for (int k {0}; k < len; k += 64)
        {
            x = (x << 64) | big {rng()};
        }
        x &= (pow2(len) - 1);
        if (is_signed)
        {
            x = s_wrap(x, n);
            if ((rng() & 1U) != 0 && x != lo)
            {
                x = -x;
            }
        }
        if (x >= lo && x <= hi)
        {
            v.push_back(x);
        }
    }
    return v;
}

template <class UT, class HT>
void run_unsigned(const char* name, const int n, const int random_count)
{
    std::mt19937_64 rng {0x12f1ULL + static_cast<unsigned>(n)};
    const auto vs {values(n, false, random_count, rng)};
    const big max_int {pow2(n) - 1};
    const long long before {g_cases};
    for (const auto& a : vs)
    {
        for (const auto& b : vs)
        {
            check_unsigned<UT, HT>(name, n, a, b);
        }
        // Frontier of the division check for this a: b = floor(max / a) and neighbours
        if (a != 0)
        {
            const big q {ediv(max_int, a)};
            for (const big& b : {q, big {q + 1}, big {q - 1}})
            {
                if (b >= 0 && b <= max_int)
                {
                    check_unsigned<UT, HT>(name, n, a, b);
                    check_unsigned<UT, HT>(name, n, b, a);
                }
            }
            check_unsigned<UT, HT>(name, n, a, max_int - a);
            if (a != max_int)
            {
                check_unsigned<UT, HT>(name, n, a, max_int - a + 1);
            }
        }
    }
    std::printf("%-5s values=%zu cases=%lld bad=%lld\n", name, vs.size(), g_cases - before, g_bad);
}

template <class ST, class HT>
void run_signed(const char* name, const int n, const int random_count)
{
    std::mt19937_64 rng {0x51f1ULL + static_cast<unsigned>(n)};
    const auto vs {values(n, true, random_count, rng)};
    const big mx {max_s(n)};
    const big mn {min_s(n)};
    const long long before {g_cases};
    for (const auto& a : vs)
    {
        for (const auto& b : vs)
        {
            check_signed<ST, HT>(name, n, a, b);
        }
        // Frontier of the signed division check: |b| = floor(M / |a|) and neighbours, both M
        if (a != 0)
        {
            for (const big& m : {mx, big {mx + 1}})
            {
                const big q {ediv(m, abs_s(a))};
                for (const big& d : {q, big {q + 1}, big {q - 1}})
                {
                    for (const big& b : {d, big {-d}})
                    {
                        if (b >= mn && b <= mx)
                        {
                            check_signed<ST, HT>(name, n, a, b);
                            check_signed<ST, HT>(name, n, b, a);
                        }
                    }
                }
            }
            // Frontier of addition and subtraction for this a
            for (const big& b : {big {mx - a}, big {mx - a + 1}, big {mn - a}, big {mn - a - 1}, big {a - mx}, big {a - mx - 1}, big {a - mn}, big {a - mn + 1}})
            {
                if (b >= mn && b <= mx)
                {
                    check_signed<ST, HT>(name, n, a, b);
                }
            }
        }
    }
    std::printf("%-5s values=%zu cases=%lld bad=%lld\n", name, vs.size(), g_cases - before, g_bad);
}

int main(int argc, char** argv)
{
    const int rc {argc > 1 ? std::atoi(argv[1]) : 300};
    using H = sn::recording_handler;
    run_unsigned<u8, basic_u8<H>>("u8", 8, rc);
    run_unsigned<u16, basic_u16<H>>("u16", 16, rc);
    run_unsigned<u32, basic_u32<H>>("u32", 32, rc);
    run_unsigned<u64, basic_u64<H>>("u64", 64, rc);
    run_unsigned<u128, basic_u128<H>>("u128", 128, rc);
    run_signed<i8, basic_i8<H>>("i8", 8, rc);
    run_signed<i16, basic_i16<H>>("i16", 16, rc);
    run_signed<i32, basic_i32<H>>("i32", 32, rc);
    run_signed<i64, basic_i64<H>>("i64", 64, rc);
    run_signed<i128, basic_i128<H>>("i128", 128, rc);
    std::printf("total cases=%lld bad=%lld\n", g_cases, g_bad);
    return g_bad != 0 ? 1 : 0;
}
