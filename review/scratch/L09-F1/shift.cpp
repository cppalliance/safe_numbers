// L09-F1 H2: shifts on 32, 64 and 128 bits (and 8, 16 as a control) against the formula oracle.
// Error set of shl: bit_width(lhs) + rhs >= N (C.UINT.SHL.1). Error set of shr: rhs >= N.
// Every entry point: operator, compound, named functions, generic functions, sat_ and handler
// operators, strict (sampled, forked).

#include <boost/safe_numbers.hpp>

#include "oracle/adapt.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"

#include <boost/multiprecision/cpp_int.hpp>

#include <cstdio>
#include <cstdlib>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using big = boost::multiprecision::cpp_int;

namespace
{

long g_cases {};
long g_bad {};
bool g_throwing {true};

std::string hex(const big& v)
{
    return "0x" + v.str(0, std::ios_base::hex);
}

void report(const char* type, const char* what, const big& l, const big& r, const std::string& detail)
{
    ++g_bad;
    if (g_bad <= 60)
    {
        std::printf("VIOLATION: %s %s lhs=%s rhs=%s (%s): %s\n", type, what, hex(l).c_str(), r.str().c_str(), hex(r).c_str(),
                    detail.c_str());
    }
}

int bw(const big& v)
{
    return v == 0 ? 0 : static_cast<int>(msb(v)) + 1;
}

template <class T, class ST, class HT, class XT>
void one(const char* type, const int n, const big& lz, const big& rz, const bool do_throw, const bool do_strict)
{
    using B = typename T::basis_type;
    const big mod {big {1} << n};
    const big maxv {mod - 1};

    const bool shl_err {rz >= n || bw(lz) + static_cast<int>(rz) >= n};
    const bool shr_err {rz >= n};
    const unsigned rn {rz >= 2 * n ? 0U : static_cast<unsigned>(rz)};
    const big shl_exact {shl_err && rz >= n ? big {0} : big {lz << rn}};
    const big shl_wrap {rz >= n ? big {0} : big {(lz << rn) % mod}};
    const unsigned rmod {static_cast<unsigned>(big {rz % n})};
    const big shl_fb {(lz << rmod) % mod};
    const big shr_exact {shr_err ? big {0} : big {lz >> rn}};
    const big shr_fb {lz >> rmod};

    const auto a {sn::opaque(so::from_z<T>(lz))};
    const auto b {sn::opaque(so::from_z<T>(rz))};
    const auto sa {sn::opaque(so::from_z<ST>(lz))};
    const auto sb {sn::opaque(so::from_z<ST>(rz))};
    const auto ha {sn::opaque(so::from_z<HT>(lz))};
    const auto hb {sn::opaque(so::from_z<HT>(rz))};

    const auto val = [&](const char* what, const big& got, const big& want) {
        ++g_cases;
        if (got != want)
        {
            report(type, what, lz, rz, "got " + hex(got) + ", expected " + hex(want));
        }
    };
    const auto flag = [&](const char* what, const bool got, const bool want) {
        ++g_cases;
        if (got != want)
        {
            report(type, what, lz, rz, std::string {"flag/engaged "} + (got ? "true" : "false") + ", expected " + (want ? "true" : "false"));
        }
    };

    // ---- named functions on the throwing type
    {
        const auto c {checked_shl(a, b)};
        flag("checked_shl engaged", c.has_value(), !shl_err);
        if (c.has_value() && !shl_err)
        {
            val("checked_shl", so::to_z(*c), shl_exact);
        }
        const auto c2 {shl<overflow_policy::checked>(a, b)};
        flag("shl<checked> engaged", c2.has_value(), !shl_err);
        if (c2.has_value() && !shl_err)
        {
            val("shl<checked>", so::to_z(*c2), shl_exact);
        }
        const auto o {overflowing_shl(a, b)};
        flag("overflowing_shl flag", o.second, shl_err);
        val("overflowing_shl", so::to_z(o.first), shl_wrap);
        const auto o2 {shl<overflow_policy::overflow_tuple>(a, b)};
        flag("shl<overflow_tuple> flag", o2.second, shl_err);
        val("shl<overflow_tuple>", so::to_z(o2.first), shl_wrap);
        val("saturating_shl", so::to_z(saturating_shl(a, b)), shl_err ? maxv : shl_exact);
        val("shl<saturate>", so::to_z(shl<overflow_policy::saturate>(a, b)), shl_err ? maxv : shl_exact);

        const auto d {checked_shr(a, b)};
        flag("checked_shr engaged", d.has_value(), !shr_err);
        if (d.has_value() && !shr_err)
        {
            val("checked_shr", so::to_z(*d), shr_exact);
        }
        const auto d2 {shr<overflow_policy::checked>(a, b)};
        flag("shr<checked> engaged", d2.has_value(), !shr_err);
        if (d2.has_value() && !shr_err)
        {
            val("shr<checked>", so::to_z(*d2), shr_exact);
        }
        const auto p {overflowing_shr(a, b)};
        flag("overflowing_shr flag", p.second, shr_err);
        val("overflowing_shr", so::to_z(p.first), shr_exact);
        const auto p2 {shr<overflow_policy::overflow_tuple>(a, b)};
        flag("shr<overflow_tuple> flag", p2.second, shr_err);
        val("shr<overflow_tuple>", so::to_z(p2.first), shr_exact);
        val("saturating_shr", so::to_z(saturating_shr(a, b)), shr_exact);
        val("shr<saturate>", so::to_z(shr<overflow_policy::saturate>(a, b)), shr_exact);
    }

    // ---- sat_ type: operator, compound, named functions keep their own name
    {
        val("sat <<", so::to_z(sa << sb), shl_err ? maxv : shl_exact);
        val("sat >>", so::to_z(sa >> sb), shr_exact);
        auto t {sa};
        t <<= sb;
        val("sat <<=", so::to_z(t), shl_err ? maxv : shl_exact);
        t = sa;
        t >>= sb;
        val("sat >>=", so::to_z(t), shr_exact);
        const auto c {checked_shl(sa, sb)};
        flag("checked_shl(sat) engaged", c.has_value(), !shl_err);
        const auto o {overflowing_shl(sa, sb)};
        flag("overflowing_shl(sat) flag", o.second, shl_err);
        val("overflowing_shl(sat)", so::to_z(o.first), shl_wrap);
        const auto p {overflowing_shr(sa, sb)};
        flag("overflowing_shr(sat) flag", p.second, shr_err);
        val("overflowing_shr(sat)", so::to_z(p.first), shr_exact);
    }

    // ---- handler type: operator and compound; kind, fallback, call count
    {
        sn::reset_record();
        const auto r {ha << hb};
        ++g_cases;
        if (shl_err)
        {
            if (sn::record().calls != 1 || sn::record().last.kind != error_kind::overflow ||
                so::to_z(sn::last_fallback<B>()) != shl_fb || so::to_z(r) != shl_fb)
            {
                report(type, "handler <<", lz, rz,
                       "calls " + std::to_string(sn::record().calls) + ", fallback " + hex(so::to_z(sn::last_fallback<B>())) + ", result " +
                           hex(so::to_z(r)) + ", expected fallback " + hex(shl_fb));
            }
        }
        else if (sn::record().calls != 0 || so::to_z(r) != shl_exact)
        {
            report(type, "handler << (no error due)", lz, rz, "calls " + std::to_string(sn::record().calls) + ", result " + hex(so::to_z(r)));
        }

        sn::reset_record();
        auto t {ha};
        t <<= hb;
        ++g_cases;
        if (sn::record().calls != (shl_err ? 1 : 0) || so::to_z(t) != (shl_err ? shl_fb : shl_exact))
        {
            report(type, "handler <<=", lz, rz, "calls " + std::to_string(sn::record().calls) + ", result " + hex(so::to_z(t)));
        }

        sn::reset_record();
        const auto q {ha >> hb};
        ++g_cases;
        if (shr_err)
        {
            if (sn::record().calls != 1 || sn::record().last.kind != error_kind::overflow ||
                so::to_z(sn::last_fallback<B>()) != shr_fb || so::to_z(q) != shr_fb)
            {
                report(type, "handler >>", lz, rz,
                       "calls " + std::to_string(sn::record().calls) + ", fallback " + hex(so::to_z(sn::last_fallback<B>())) + ", result " +
                           hex(so::to_z(q)) + ", expected fallback " + hex(shr_fb));
            }
        }
        else if (sn::record().calls != 0 || so::to_z(q) != shr_exact)
        {
            report(type, "handler >> (no error due)", lz, rz, "calls " + std::to_string(sn::record().calls) + ", result " + hex(so::to_z(q)));
        }

        sn::reset_record();
        t = ha;
        t >>= hb;
        ++g_cases;
        if (sn::record().calls != (shr_err ? 1 : 0) || so::to_z(t) != (shr_err ? shr_fb : shr_exact))
        {
            report(type, "handler >>=", lz, rz, "calls " + std::to_string(sn::record().calls) + ", result " + hex(so::to_z(t)));
        }

        // Named functions on handler operands must not call the handler
        sn::reset_record();
        const auto s {saturating_shl(ha, hb)};
        const auto o {overflowing_shl(ha, hb)};
        const auto c {checked_shr(ha, hb)};
        ++g_cases;
        if (sn::record().calls != 0 || so::to_z(s) != (shl_err ? maxv : shl_exact) || o.second != shl_err || so::to_z(o.first) != shl_wrap ||
            c.has_value() == shr_err)
        {
            report(type, "named functions on handler operands", lz, rz, "calls " + std::to_string(sn::record().calls));
        }
    }

    // ---- throwing operators (slow path: about 20 us per throw)
    if (do_throw && g_throwing)
    {
        const auto thr = [&](const char* what, const bool err, const big& exact, auto&& f) {
            ++g_cases;
            try
            {
                const big got {f()};
                if (err)
                {
                    report(type, what, lz, rz, "returned " + hex(got) + " with no error, expected std::overflow_error");
                }
                else if (got != exact)
                {
                    report(type, what, lz, rz, "got " + hex(got) + ", expected " + hex(exact));
                }
            }
            catch (const std::overflow_error& e)
            {
                if (!err)
                {
                    report(type, what, lz, rz, std::string {"threw std::overflow_error ("} + e.what() + "), expected " + hex(exact));
                }
            }
            catch (const std::exception& e)
            {
                report(type, what, lz, rz, std::string {"threw another exception: "} + e.what());
            }
        };
        thr("<<", shl_err, shl_exact, [&] { return so::to_z(a << b); });
        thr(">>", shr_err, shr_exact, [&] { return so::to_z(a >> b); });
        thr("<<=", shl_err, shl_exact, [&] {
            auto t {a};
            try
            {
                t <<= b;
            }
            catch (...)
            {
                if (so::to_z(t) != lz)
                {
                    report(type, "<<= strong guarantee", lz, rz, "left operand changed to " + hex(so::to_z(t)));
                }
                throw;
            }
            return so::to_z(t);
        });
        thr(">>=", shr_err, shr_exact, [&] {
            auto t {a};
            try
            {
                t >>= b;
            }
            catch (...)
            {
                if (so::to_z(t) != lz)
                {
                    report(type, ">>= strong guarantee", lz, rz, "left operand changed to " + hex(so::to_z(t)));
                }
                throw;
            }
            return so::to_z(t);
        });
        thr("shl<throw_exception>(sat)", shl_err, shl_exact, [&] { return so::to_z(shl<overflow_policy::throw_exception>(sa, sb)); });
        thr("shr<throw_exception>(sat)", shr_err, shr_exact, [&] { return so::to_z(shr<overflow_policy::throw_exception>(sa, sb)); });
    }

    // ---- strict: success inputs in-process (a wrong exit ends the sweep without a summary)
    {
        const auto xa {sn::opaque(so::from_z<XT>(lz))};
        const auto xb {sn::opaque(so::from_z<XT>(rz))};
        if (!shl_err)
        {
            val("strict <<", so::to_z(xa << xb), shl_exact);
            val("strict_shl", so::to_z(strict_shl(a, b)), shl_exact);
            val("shl<strict>", so::to_z(shl<overflow_policy::strict>(a, b)), shl_exact);
        }
        if (!shr_err)
        {
            val("strict >>", so::to_z(xa >> xb), shr_exact);
            val("strict_shr", so::to_z(strict_shr(a, b)), shr_exact);
            val("shr<strict>", so::to_z(shr<overflow_policy::strict>(a, b)), shr_exact);
        }
        if (do_strict)
        {
            const auto child = [&](const char* what, auto&& f) {
                ++g_cases;
                const auto res {sn::run_in_child(f)};
                if (res.how != sn::child_end::exited || res.code != EXIT_FAILURE || !res.out.empty())
                {
                    report(type, what, lz, rz, "expected exit(EXIT_FAILURE), child " + res.describe());
                }
            };
            if (shl_err)
            {
                child("strict << (error)", [&] {
                    const auto v {xa << xb};
                    std::printf("returned %s\n", hex(so::to_z(v)).c_str());
                });
                child("strict_shl (error)", [&] {
                    const auto v {strict_shl(a, b)};
                    std::printf("returned %s\n", hex(so::to_z(v)).c_str());
                });
            }
            if (shr_err)
            {
                child("strict >> (error)", [&] {
                    const auto v {xa >> xb};
                    std::printf("returned %s\n", hex(so::to_z(v)).c_str());
                });
                child("strict_shr (error)", [&] {
                    const auto v {strict_shr(a, b)};
                    std::printf("returned %s\n", hex(so::to_z(v)).c_str());
                });
            }
        }
    }
}

template <class T, class ST, class HT, class XT>
void sweep(const char* type, const int n, const unsigned seed)
{
    const big mod {big {1} << n};
    const big maxv {mod - 1};
    std::mt19937_64 rng {seed};

    const auto rnd_bits = [&](const int bits) {
        big v {0};
        for (int i {0}; i < bits; i += 64)
        {
            v = (v << 64) | big {rng()};
        }
        v &= (big {1} << bits) - 1;
        if (bits > 0)
        {
            v |= big {1} << (bits - 1);
        }
        return v;
    };

    std::vector<big> lhs {big {0}, maxv, maxv - 1};
    for (int k {0}; k < n; ++k)
    {
        const big p {big {1} << k};
        lhs.push_back(p);
        lhs.push_back(p + 1 <= maxv ? big {p + 1} : p);
        lhs.push_back((p << 1) - 1);
        lhs.push_back(rnd_bits(k + 1));
        lhs.push_back(rnd_bits(k + 1));
    }

    std::vector<big> rhs {};
    for (int k {0}; k <= 2 * n + 2; ++k)
    {
        rhs.push_back(big {k});
    }
    for (int k {0}; k < n; ++k)
    {
        const big p {big {1} << k};
        for (int d {-2}; d <= 2; ++d)
        {
            const big v {p + d};
            if (v >= 0 && v <= maxv)
            {
                rhs.push_back(v);
            }
        }
        // multiples of the width and of 2^32 / 2^64 plus small counts: a truncated count would look valid
        for (int d {0}; d <= 3; ++d)
        {
            const big v {p * n + d};
            if (v <= maxv)
            {
                rhs.push_back(v);
            }
            const big w {p + (p >> 1) + d};
            if (w <= maxv)
            {
                rhs.push_back(w);
            }
        }
    }
    for (int j {0}; j <= n + 2; ++j)
    {
        rhs.push_back(maxv - j);
    }
    for (int i {0}; i < 64; ++i)
    {
        rhs.push_back(rnd_bits(1 + static_cast<int>(rng() % static_cast<unsigned>(n))));
    }

    const long before {g_cases};
    std::size_t idx {};
    for (const auto& l : lhs)
    {
        for (const auto& r : rhs)
        {
            ++idx;
            // The throwing path on every pair with a count up to 2N + 2 and on a sample of the rest
            const bool do_throw {r <= 2 * n + 2 || idx % 7 == 0};
            const bool do_strict {idx % 997 == 0};
            one<T, ST, HT, XT>(type, n, l, r, do_throw, do_strict);
        }
    }
    std::printf("%s: %zu lhs x %zu rhs, %ld checks\n", type, lhs.size(), rhs.size(), g_cases - before);
    std::fflush(stdout);
}

} // namespace

int main(int argc, char** argv)
{
    const unsigned seed {argc > 1 ? static_cast<unsigned>(std::strtoul(argv[1], nullptr, 10)) : 20261212U};
    g_throwing = !(argc > 2 && std::string {argv[2]} == "nothrow");
    using rh = sn::recording_handler;

    sweep<u8, sat_u8, basic_u8<rh>, strict_u8>("u8", 8, seed);
    sweep<u16, sat_u16, basic_u16<rh>, strict_u16>("u16", 16, seed);
    sweep<u32, sat_u32, basic_u32<rh>, strict_u32>("u32", 32, seed);
    sweep<u64, sat_u64, basic_u64<rh>, strict_u64>("u64", 64, seed);
    sweep<u128, sat_u128, basic_u128<rh>, strict_u128>("u128", 128, seed);

    std::printf("total checks %ld, violations %ld\n", g_cases, g_bad);
    return g_bad == 0 ? 0 : 1;
}
