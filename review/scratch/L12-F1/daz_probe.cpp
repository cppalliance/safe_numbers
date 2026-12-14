// Probe: classification of division and multiplication with subnormal operands under DAZ.
#include <boost/safe_numbers/floats.hpp>
#include "oracle/float_oracle.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include "daz_env.hpp"
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

using namespace boost::safe_numbers;
namespace fp = sn::fp;

struct row
{
    std::string text;
    bool bad;
};

template <class F>
const char* kind_name(const error_kind k)
{
    switch (k)
    {
        case error_kind::overflow: return "overflow";
        case error_kind::underflow: return "underflow";
        case error_kind::divide_by_zero: return "divide_by_zero";
        case error_kind::nan_operation: return "nan_operation";
        case error_kind::invalid_operation: return "invalid_operation";
        default: return "?";
    }
}

template <class F, class Safe, class Handler>
void run(const char* tname, std::vector<row>& rows)
{
    using bits = fp::bits_t<F>;
    const F dmin {std::numeric_limits<F>::denorm_min()};
    const F nmin {std::numeric_limits<F>::min()};
    const F sub_max {fp::from_bits<F>(static_cast<bits>(fp::bits_of(nmin) - 1))};
    const F inf {std::numeric_limits<F>::infinity()};
    struct in { fp::fop o; F a; F b; };
    const in inputs[] {
        {fp::fop::div, F {1}, dmin}, {fp::fop::div, F {-1}, dmin}, {fp::fop::div, F {1}, -dmin}, {fp::fop::div, F {-1}, -dmin},
        {fp::fop::div, F {1}, sub_max}, {fp::fop::div, std::numeric_limits<F>::max(), sub_max},
        {fp::fop::div, nmin, dmin}, {fp::fop::div, F {0}, dmin}, {fp::fop::div, dmin, dmin}, {fp::fop::div, dmin, F {0}},
        {fp::fop::div, F {1}, F {0}},
        {fp::fop::mul, dmin, inf}, {fp::fop::mul, inf, -dmin}, {fp::fop::mul, sub_max, -inf},
        {fp::fop::add, dmin, inf}, {fp::fop::sub, dmin, dmin},
    };

    for (const auto& i : inputs)
    {
        const bits ab {fp::bits_of(sn::opaque(i.a))};
        const bits bb {fp::bits_of(sn::opaque(i.b))};
        const auto saved {daz::get_ctl()};

        // Everything between set and restore runs with DAZ on
        daz::set_ctl(saved | daz::daz_bit);
        const auto e {fp::evaluate<F>(i.o, ab, bb)};
        std::string thrown {};
        F tv {};
        try
        {
            const Safe a {sn::opaque(fp::from_bits<F>(ab))};
            const Safe b {sn::opaque(fp::from_bits<F>(bb))};
            Safe r {};
            switch (i.o)
            {
                case fp::fop::add: r = a + b; break;
                case fp::fop::sub: r = a - b; break;
                case fp::fop::mul: r = a * b; break;
                case fp::fop::div: r = a / b; break;
            }
            tv = static_cast<F>(r);
        }
        catch (const std::overflow_error&) { thrown = "std::overflow_error"; }
        catch (const std::underflow_error&) { thrown = "std::underflow_error"; }
        catch (const std::domain_error&) { thrown = "std::domain_error"; }
        catch (...) { thrown = "other"; }

        sn::reset_record();
        F hv {};
        {
            const Handler a {sn::opaque(fp::from_bits<F>(ab))};
            const Handler b {sn::opaque(fp::from_bits<F>(bb))};
            Handler r {};
            switch (i.o)
            {
                case fp::fop::add: r = a + b; break;
                case fp::fop::sub: r = a - b; break;
                case fp::fop::mul: r = a * b; break;
                case fp::fop::div: r = a / b; break;
            }
            hv = static_cast<F>(r);
        }
        const int calls {sn::record().calls};
        const auto kind {sn::record().last.kind};
        daz::set_ctl(saved);

        const std::string want_exc {fp::expected_exception(e.cat)};
        const std::string want_kind {fp::expected_handler_kind(e.cat)};
        const std::string got_kind {calls == 0 ? "" : kind_name<F>(kind)};
        const bool unclassified {e.cat == fp::category::unclassified};
        bool bad {false};
        if (!unclassified)
        {
            bad = (thrown != want_exc) || (got_kind != want_kind) || calls > 1;
        }
        else
        {
            // Not settled by the contract: only "an error is reported" is required
            bad = thrown.empty() || calls != 1;
        }
        char buf[512];
        std::snprintf(buf, sizeof buf,
                      "%s %-14s a=0x%016llx b=0x%016llx native=0x%016llx oracle=%-14s expect[%s|%s] got[%s|%s calls=%d] hv=0x%016llx%s",
                      tname, fp::to_string(i.o), static_cast<unsigned long long>(ab), static_cast<unsigned long long>(bb),
                      static_cast<unsigned long long>(fp::bits_of(e.r)), fp::to_string(e.cat), want_exc.c_str(), want_kind.c_str(),
                      thrown.c_str(), got_kind.c_str(), calls, static_cast<unsigned long long>(fp::bits_of(hv)),
                      bad ? "  <== MISMATCH" : "");
        rows.push_back({buf, bad});
        (void)tv;
    }
}

int main()
{
    if (!daz::available)
    {
        std::printf("no DAZ control on this target\n");
        return 2;
    }

    // Self-check: the mode flushes inputs only
    const auto saved {daz::get_ctl()};
    daz::set_ctl(saved | daz::daz_bit);
    const auto now {daz::get_ctl()};
    volatile double vd {std::numeric_limits<double>::denorm_min()};
    volatile double vm {std::numeric_limits<double>::min()};
    volatile double two {2.0};
    volatile double half {0.5};
    const double in_flushed {vd * two};   // 0 if inputs are flushed
    const double out_kept {vm * half};    // subnormal if results are not flushed
    daz::set_ctl(saved);
    std::printf("control: %s saved=0x%llx with-daz=0x%llx; denorm_min*2=%a (want 0), min*0.5=%a (want nonzero)\n",
                daz::name, static_cast<unsigned long long>(saved), static_cast<unsigned long long>(now), in_flushed, out_kept);
    if ((now & daz::daz_bit) == 0 || (now & daz::ftz_bit) != 0 || in_flushed != 0.0 || out_kept == 0.0)
    {
        std::printf("SETUP: DAZ-only mode is not in effect\n");
        return 2;
    }

    std::vector<row> rows {};
    using h32 = basic_f32<sn::recording_handler>;
    using h64 = basic_f64<sn::recording_handler>;
    run<float, f32, h32>("f32", rows);
    run<double, f64, h64>("f64", rows);
    int bad {0};
    for (const auto& r : rows)
    {
        std::printf("%s\n", r.text.c_str());
        bad += r.bad ? 1 : 0;
    }
    std::printf("mismatches: %d\n", bad);
    return bad ? 1 : 0;
}
