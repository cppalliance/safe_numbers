// H3: bounded arithmetic against cpp_int. Value, exception type, strong guarantee, domain invariant.
#include <boost/safe_numbers.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using namespace boost::safe_numbers;
using big = boost::multiprecision::cpp_int;
using boost::int128::int128;
using boost::int128::uint128;

static long long g_cases {};
static long long g_bad {};

enum class kind { value, overflow, underflow, domain, none };

static const char* kname(kind k)
{
    switch (k)
    {
        case kind::value: return "value";
        case kind::overflow: return "overflow_error";
        case kind::underflow: return "underflow_error";
        case kind::domain: return "domain_error";
        default: return "other";
    }
}

struct outcome
{
    kind k {kind::none};
    big v {};
};

template <class U>
big to_big(const U& v)
{
    if constexpr (std::is_integral_v<U>)
    {
        return big {v};
    }
    else
    {
        big r {big {static_cast<std::uint64_t>(v.high)} << 64};
        r += big {static_cast<std::uint64_t>(v.low)};
        if (std::numeric_limits<U>::is_signed && (static_cast<std::uint64_t>(v.high) >> 63) != 0)
        {
            r -= big {1} << 128;
        }
        return r;
    }
}

template <class U>
U from_big(const big& z)
{
    if constexpr (std::is_integral_v<U>)
    {
        return static_cast<U>(z);
    }
    else
    {
        const big u {z < 0 ? big {z + (big {1} << 128)} : z};
        const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
        const auto hi {static_cast<std::uint64_t>(u >> 64)};
        if constexpr (std::numeric_limits<U>::is_signed)
        {
            return U {static_cast<std::int64_t>(hi), lo};
        }
        else
        {
            return U {hi, lo};
        }
    }
}

template <class B>
struct traits
{
    using basis = typename B::basis_type;
    using under = typename basis::basis_type;
    static constexpr bool is_signed {std::numeric_limits<under>::is_signed};
    static big tmin() { return to_big((std::numeric_limits<under>::min)()); }
    static big tmax() { return to_big((std::numeric_limits<under>::max)()); }
};

template <class B>
big raw_of(const B& b)
{
    return to_big(static_cast<typename traits<B>::under>(b));
}

template <class B>
B make(const big& z)
{
    return B {sn::opaque(from_big<typename traits<B>::under>(z))};
}

template <class F>
outcome observe(F&& f)
{
    outcome o {};
    try
    {
        o.v = f();
        o.k = kind::value;
    }
    catch (const std::overflow_error&)
    {
        o.k = kind::overflow;
    }
    catch (const std::underflow_error&)
    {
        o.k = kind::underflow;
    }
    catch (const std::domain_error&)
    {
        o.k = kind::domain;
    }
    catch (...)
    {
        o.k = kind::none;
    }
    return o;
}

static outcome classify(const big& r, const big& lo, const big& hi, const big& tmin, const big& tmax)
{
    if (r > tmax)
    {
        return {kind::overflow, 0};
    }
    if (r < tmin)
    {
        return {kind::underflow, 0};
    }
    if (r < lo || r > hi)
    {
        return {kind::domain, 0};
    }
    return {kind::value, r};
}

static void report(const std::string& type, const char* op, const big& a, const big& b, const outcome& e, const outcome& o, const char* extra = "")
{
    ++g_bad;
    if (g_bad <= 40)
    {
        std::printf("VIOLATION: %s: %s %s %s %s: expected %s %s, observed %s %s\n", type.c_str(), a.str().c_str(), op, b.str().c_str(), extra,
                    kname(e.k), e.k == kind::value ? e.v.str().c_str() : "", kname(o.k), o.k == kind::value ? o.v.str().c_str() : "");
    }
}

static bool same(const outcome& e, const outcome& o)
{
    return e.k == o.k && (e.k != kind::value || e.v == o.v);
}

template <class B>
void check_pair(const std::string& type, const big& lo, const big& hi, const big& a, const big& b)
{
    const auto tmin {traits<B>::tmin()};
    const auto tmax {traits<B>::tmax()};
    const auto in_dom = [&](const big& v) { return v >= lo && v <= hi; };

    const auto x {make<B>(a)};
    const auto y {make<B>(b)};

    // expected
    const outcome e_add {classify(a + b, lo, hi, tmin, tmax)};
    const outcome e_sub {classify(a - b, lo, hi, tmin, tmax)};
    const outcome e_mul {classify(a * b, lo, hi, tmin, tmax)};
    outcome e_div {};
    outcome e_mod {};
    if (b == 0)
    {
        e_div = {kind::domain, 0};
        e_mod = {kind::domain, 0};
    }
    else if (traits<B>::is_signed && a == tmin && b == -1)
    {
        e_div = {kind::overflow, 0};
        e_mod = {kind::overflow, 0};
    }
    else
    {
        e_div = classify(a / b, lo, hi, tmin, tmax);
        e_mod = classify(a % b, lo, hi, tmin, tmax);
    }

    struct row { const char* op; outcome e; outcome o; outcome oc; big after; };
    std::vector<row> rows {};

    {
        auto z {x};
        const auto oc {observe([&] { z += y; return raw_of(z); })};
        rows.push_back({"+", e_add, observe([&] { return raw_of(x + y); }), oc, raw_of(z)});
    }
    {
        auto z {x};
        const auto oc {observe([&] { z -= y; return raw_of(z); })};
        rows.push_back({"-", e_sub, observe([&] { return raw_of(x - y); }), oc, raw_of(z)});
    }
    {
        auto z {x};
        const auto oc {observe([&] { z *= y; return raw_of(z); })};
        rows.push_back({"*", e_mul, observe([&] { return raw_of(x * y); }), oc, raw_of(z)});
    }
    {
        auto z {x};
        const auto oc {observe([&] { z /= y; return raw_of(z); })};
        rows.push_back({"/", e_div, observe([&] { return raw_of(x / y); }), oc, raw_of(z)});
    }
    {
        // no %= on bounded types
        const auto o {observe([&] { return raw_of(x % y); })};
        rows.push_back({"%", e_mod, o, o, o.k == kind::value ? o.v : a});
    }

    for (const auto& r : rows)
    {
        ++g_cases;
        if (!same(r.e, r.o))
        {
            report(type, r.op, a, b, r.e, r.o);
        }
        if (!same(r.e, r.oc))
        {
            report(type, r.op, a, b, r.e, r.oc, "(compound)");
        }
        const big want_after {r.e.k == kind::value ? r.e.v : a};
        if (r.after != want_after || !in_dom(r.after))
        {
            report(type, r.op, a, b, {kind::value, want_after}, {kind::value, r.after}, "(object after compound)");
        }
    }
}

template <class B>
void check_unary(const std::string& type, const big& lo, const big& hi, const big& a)
{
    const auto tmin {traits<B>::tmin()};
    const auto tmax {traits<B>::tmax()};
    const auto x {make<B>(a)};

    // ++ / --
    {
        outcome e {};
        if (a + 1 > tmax) { e = {kind::overflow, 0}; }
        else if (a + 1 > hi) { e = {kind::domain, 0}; }
        else { e = {kind::value, a + 1}; }
        auto z {x};
        const auto o {observe([&] { ++z; return raw_of(z); })};
        ++g_cases;
        if (!same(e, o)) { report(type, "++pre", a, 0, e, o); }
        if (raw_of(z) != (e.k == kind::value ? e.v : a)) { report(type, "++pre", a, 0, e, {kind::value, raw_of(z)}, "(object after)"); }
        auto w {x};
        const auto o2 {observe([&] { const auto old {w++}; if (raw_of(old) != a) { throw 1; } return raw_of(w); })};
        if (!same(e, o2)) { report(type, "post++", a, 0, e, o2); }
        if (raw_of(w) != (e.k == kind::value ? e.v : a)) { report(type, "post++", a, 0, e, {kind::value, raw_of(w)}, "(object after)"); }
    }
    {
        outcome e {};
        if (a - 1 < tmin) { e = {kind::underflow, 0}; }
        else if (a - 1 < lo) { e = {kind::domain, 0}; }
        else { e = {kind::value, a - 1}; }
        auto z {x};
        const auto o {observe([&] { --z; return raw_of(z); })};
        ++g_cases;
        if (!same(e, o)) { report(type, "--pre", a, 0, e, o); }
        if (raw_of(z) != (e.k == kind::value ? e.v : a)) { report(type, "--pre", a, 0, e, {kind::value, raw_of(z)}, "(object after)"); }
        auto w {x};
        const auto o2 {observe([&] { const auto old {w--}; if (raw_of(old) != a) { throw 1; } return raw_of(w); })};
        if (!same(e, o2)) { report(type, "post--", a, 0, e, o2); }
        if (raw_of(w) != (e.k == kind::value ? e.v : a)) { report(type, "post--", a, 0, e, {kind::value, raw_of(w)}, "(object after)"); }
    }
    if constexpr (traits<B>::is_signed)
    {
        outcome e {};
        if (a == tmin) { e = {kind::overflow, 0}; }
        else if (-a < lo || -a > hi) { e = {kind::domain, 0}; }
        else { e = {kind::value, -a}; }
        const auto o {observe([&] { return raw_of(-x); })};
        ++g_cases;
        if (!same(e, o)) { report(type, "neg", a, 0, e, o); }
        const auto p {observe([&] { return raw_of(+x); })};
        if (p.k != kind::value || p.v != a) { report(type, "unary+", a, 0, {kind::value, a}, p); }
    }
}

template <class B>
void sweep(const std::string& type, const big& lo, const big& hi, const bool exhaustive, const int randoms)
{
    const auto tmin {traits<B>::tmin()};
    const auto tmax {traits<B>::tmax()};

    // numeric_limits must agree with the declared bounds
    if (raw_of((std::numeric_limits<B>::min)()) != lo || raw_of((std::numeric_limits<B>::max)()) != hi)
    {
        std::printf("VIOLATION: %s: numeric_limits min/max disagree with bounds\n", type.c_str());
        ++g_bad;
    }

    std::vector<big> vals {};
    if (exhaustive)
    {
        for (big v {lo}; v <= hi; ++v)
        {
            vals.push_back(v);
        }
    }
    else
    {
        std::vector<big> cand {};
        const big mid {(lo + hi) / 2};
        const big rt {boost::multiprecision::sqrt(tmax)};
        const std::vector<big> bases {lo, hi, mid, big {0}, tmin, tmax, big {tmax / 2}, big {tmax / 3}, big {tmin / 2}, rt, big {rt + 1}, big {-rt},
                                      big {big {1} << 7}, big {big {1} << 8}, big {big {1} << 15}, big {big {1} << 16}, big {big {1} << 31},
                                      big {big {1} << 32}, big {big {1} << 63}, big {big {1} << 64}, big {big {1} << 127},
                                      big {-(big {1} << 31)}, big {-(big {1} << 63)}, big {-(big {1} << 15)}, big {-(big {1} << 7)}};
        for (const big& base : bases)
        {
            for (int d {-3}; d <= 3; ++d)
            {
                cand.push_back(big {base + d});
            }
        }
        std::mt19937_64 gen {20261211U};
        const big span {hi - lo + 1};
        for (int i {}; i < randoms; ++i)
        {
            big r {gen()};
            r = (r << 64) + gen();
            cand.push_back(big {lo + (r % span)});
            // small magnitudes too
            cand.push_back(big {lo + (big {gen()} % span) % 1000});
        }
        for (const auto& c : cand)
        {
            if (c >= lo && c <= hi)
            {
                vals.push_back(c);
            }
        }
    }

    const auto before {g_bad};
    for (const auto& a : vals)
    {
        check_unary<B>(type, lo, hi, a);
        for (const auto& b : vals)
        {
            check_pair<B>(type, lo, hi, a, b);
        }
    }
    std::printf("%-48s values=%zu mismatches=%lld\n", type.c_str(), vals.size(), g_bad - before);
    std::fflush(stdout);
}


int main(int argc, char** argv)
{
    const std::string which {argc > 1 ? argv[1] : "all"};
    const big u128max {(big {1} << 128) - 1};
    const big i128max {(big {1} << 127) - 1};
    const big i128min {-(big {1} << 127)};

    if (which == "all" || which == "u8")
    {
        sweep<bounded_uint<0U, 255U>>("bounded_uint<0U, 255U>", big {0}, big {255}, true, 0);
        sweep<bounded_uint<1U, 255U>>("bounded_uint<1U, 255U>", big {1}, big {255}, true, 0);
        sweep<bounded_uint<0U, 254U>>("bounded_uint<0U, 254U>", big {0}, big {254}, true, 0);
        sweep<bounded_uint<10U, 200U>>("bounded_uint<10U, 200U>", big {10}, big {200}, true, 0);
        sweep<bounded_uint<100U, 101U>>("bounded_uint<100U, 101U>", big {100}, big {101}, true, 0);
    }
    if (which == "all" || which == "i8")
    {
        sweep<bounded_int<-128, 127>>("bounded_int<-128, 127>", big {-128}, big {127}, true, 0);
        sweep<bounded_int<-127, 127>>("bounded_int<-127, 127>", big {-127}, big {127}, true, 0);
        sweep<bounded_int<-100, 100>>("bounded_int<-100, 100>", big {-100}, big {100}, true, 0);
        sweep<bounded_int<-128, 0>>("bounded_int<-128, 0>", big {-128}, big {0}, true, 0);
        sweep<bounded_int<0, 127>>("bounded_int<0, 127>", big {0}, big {127}, true, 0);
        sweep<bounded_int<-5, -1>>("bounded_int<-5, -1>", big {-5}, big {-1}, true, 0);
    }
    if (which == "all" || which == "wide")
    {
        sweep<bounded_uint<0U, 65535U>>("bounded_uint<0U, 65535U>", big {0}, big {65535}, false, 30);
        sweep<bounded_uint<256U, 65535U>>("bounded_uint<256U, 65535U>", big {256}, big {65535}, false, 30);
        sweep<bounded_uint<1000U, 60000U>>("bounded_uint<1000U, 60000U>", big {1000}, big {60000}, false, 30);
        sweep<bounded_uint<0U, 4294967295U>>("bounded_uint<0U, 4294967295U>", big {0}, big {4294967295U}, false, 30);
        sweep<bounded_uint<70000U, 4000000000U>>("bounded_uint<70000U, 4000000000U>", big {70000}, big {4000000000U}, false, 30);
        sweep<bounded_uint<0ULL, 18446744073709551615ULL>>("bounded_uint<0ULL, 18446744073709551615ULL>", big {0}, big {UINT64_MAX}, false, 30);
        sweep<bounded_uint<1ULL, 9223372036854775808ULL>>("bounded_uint<1ULL, 9223372036854775808ULL>", big {1}, big {big {1} << 63}, false, 30);
        sweep<bounded_uint<4294967296ULL, 4294967297ULL>>("bounded_uint<4294967296ULL, 4294967297ULL>", big {4294967296ULL}, big {4294967297ULL}, false, 0);
        sweep<bounded_uint<uint128 {0U, 0U}, uint128 {UINT64_MAX, UINT64_MAX}>>("bounded_uint<0, 2^128-1>", 0, u128max, false, 30);
        sweep<bounded_uint<uint128 {1U, 0U}, uint128 {std::uint64_t {1} << 62, 0U}>>("bounded_uint<2^64, 2^126>", big {1} << 64, big {1} << 126, false, 30);
        sweep<bounded_int<-32768, 32767>>("bounded_int<-32768, 32767>", big {-32768}, big {32767}, false, 30);
        sweep<bounded_int<-1000, 50>>("bounded_int<-1000, 50>", big {-1000}, big {50}, false, 30);
        sweep<bounded_int<-129, 128>>("bounded_int<-129, 128>", big {-129}, big {128}, false, 30);
        sweep<bounded_int<INT32_MIN, INT32_MAX>>("bounded_int<INT32_MIN, INT32_MAX>", INT32_MIN, INT32_MAX, false, 30);
        sweep<bounded_int<-100000, 100000>>("bounded_int<-100000, 100000>", big {-100000}, big {100000}, false, 30);
        sweep<bounded_int<INT64_MIN, INT64_MAX>>("bounded_int<INT64_MIN, INT64_MAX>", INT64_MIN, INT64_MAX, false, 30);
        sweep<bounded_int<-5000000000LL, 5000000000LL>>("bounded_int<-5000000000LL, 5000000000LL>", big {-5000000000LL}, big {5000000000LL}, false, 30);
        sweep<bounded_int<(std::numeric_limits<int128>::min)(), (std::numeric_limits<int128>::max)()>>("bounded_int<I128_MIN, I128_MAX>", i128min, i128max, false, 30);
        sweep<bounded_int<int128 {-1, 0U}, int128 {1, 0U}>>("bounded_int<-2^64, 2^64>", -(big {1} << 64), big {1} << 64, false, 30);
    }
    std::printf("cases=%lld bad=%lld\n", g_cases, g_bad);
    return g_bad != 0 ? 1 : 0;
}
