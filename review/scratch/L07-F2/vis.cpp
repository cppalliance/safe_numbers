// L07-F2 H1: operands visible to the optimizer as constants (no sn::opaque).
// Every pair of the float_edges patterns, + - * /, on the throwing type, a recording handler type,
// a throwing handler type, the sat type and overflowing_*. The expectation side runs the native
// operation through volatile operands (float_oracle.hpp), so it is not folded.
// Build with -DFT=float or -DFT=double.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include "oracle/float_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <string>
#include <utility>

#ifndef FT
#define FT double
#endif

namespace bsn = boost::safe_numbers;
namespace fp = sn::fp;
namespace so = sn::oracle;

using F = FT;
using T = std::conditional_t<sizeof(F) == 4, bsn::f32, bsn::f64>;
using S = std::conditional_t<sizeof(F) == 4, bsn::sat_f32, bsn::sat_f64>;
using H = std::conditional_t<sizeof(F) == 4, bsn::basic_f32<sn::recording_handler>, bsn::basic_f64<sn::recording_handler>>;
using HT = std::conditional_t<sizeof(F) == 4, bsn::basic_f32<sn::recording_throw_handler>,
                              bsn::basic_f64<sn::recording_throw_handler>>;

static long g_cases {};
static long g_bad {};

static void report(const char* form, const fp::fop o, const std::uint64_t a, const std::uint64_t b, const std::string& err)
{
    if (!err.empty())
    {
        ++g_bad;
        if (g_bad <= 40)
        {
            std::printf("VIOLATION: %s %s a=0x%llx b=0x%llx: %s\n", form, fp::to_string(o),
                        static_cast<unsigned long long>(a), static_cast<unsigned long long>(b), err.c_str());
        }
    }
}

#define SN_OP_add +
#define SN_OP_sub -
#define SN_OP_mul *
#define SN_OP_div /

#define SN_ONE(OPNAME)                                                                                        \
    {                                                                                                         \
        const auto o {fp::fop::OPNAME};                                                                       \
        const auto e {fp::evaluate<F>(o, ab, bb)};                                                            \
        ++g_cases;                                                                                            \
        {                                                                                                     \
            const auto ob {so::observe([] { return T {av} SN_OP_##OPNAME T {bv}; })};                         \
            auto err {so::check_float<F>(so::policy::throw_exception, e, ob)};                                \
            if (err.empty() && ob.form == so::seen::threw && ob.what != fp::expected_message<F>(o, e.cat))    \
            {                                                                                                 \
                err = "what() \"" + ob.what + "\", expected \"" + fp::expected_message<F>(o, e.cat) + "\""; \
            }                                                                                                 \
            report("throwing", o, ab, bb, err);                                                               \
        }                                                                                                     \
        {                                                                                                     \
            const auto ob {so::observe_handler<F>([] { return H {av} SN_OP_##OPNAME H {bv}; })};              \
            auto err {so::check_float<F>(so::policy::handler, e, ob)};                                        \
            if (err.empty() && ob.handler_calls == 1 && ob.handler_msg != fp::expected_message<F>(o, e.cat))  \
            {                                                                                                 \
                err = "handler msg \"" + ob.handler_msg + "\"";                                               \
            }                                                                                                 \
            report("handler", o, ab, bb, err);                                                                \
        }                                                                                                     \
        {                                                                                                     \
            std::string err {};                                                                               \
            try                                                                                               \
            {                                                                                                 \
                const auto r {HT {av} SN_OP_##OPNAME HT {bv}};                                                \
                if (e.cat != fp::category::no_error)                                                          \
                {                                                                                             \
                    err = "throwing handler: no exception";                                                   \
                }                                                                                             \
                else if (!fp::same_value<F>(fp::bits_of(static_cast<F>(r)), fp::bits_of(e.r)))                \
                {                                                                                             \
                    err = "throwing handler: wrong value";                                                    \
                }                                                                                             \
            }                                                                                                 \
            catch (const sn::handler_exception& x)                                                            \
            {                                                                                                 \
                if (e.cat == fp::category::no_error)                                                          \
                {                                                                                             \
                    err = std::string {"throwing handler: spurious handler_exception "} + x.what();           \
                }                                                                                             \
                else if (fp::expected_message<F>(o, e.cat) != x.what())                                       \
                {                                                                                             \
                    err = std::string {"throwing handler: message "} + x.what();                              \
                }                                                                                             \
            }                                                                                                 \
            catch (...)                                                                                       \
            {                                                                                                 \
                err = "throwing handler: another exception type";                                             \
            }                                                                                                 \
            report("throw-handler", o, ab, bb, err);                                                          \
        }                                                                                                     \
        {                                                                                                     \
            const auto ob {so::observe([] { return S {av} SN_OP_##OPNAME S {bv}; })};                         \
            report("sat", o, ab, bb, so::check_float<F>(so::policy::saturate, e, ob));                        \
        }                                                                                                     \
        {                                                                                                     \
            const auto ob {so::observe([] { return bsn::overflowing_##OPNAME(T {av}, T {bv}); })};            \
            report("overflowing", o, ab, bb, so::check_float<F>(so::policy::overflow_tuple, e, ob));          \
        }                                                                                                     \
    }

template <std::size_t I, std::size_t J>
[[gnu::noinline]] void pair_case()
{
    static constexpr auto ab {sn::edges::float_edges<F>[I]};
    static constexpr auto bb {sn::edges::float_edges<F>[J]};
    static constexpr F av {fp::from_bits<F>(ab)};
    static constexpr F bv {fp::from_bits<F>(bb)};
    SN_ONE(add)
    SN_ONE(sub)
    SN_ONE(mul)
    SN_ONE(div)
}

constexpr std::size_t n_edges {std::size(sn::edges::float_edges<F>)};

template <std::size_t I, std::size_t... Js>
void row(std::index_sequence<Js...>)
{
    (pair_case<I, Js>(), ...);
}

template <std::size_t... Is>
void all(std::index_sequence<Is...>)
{
    (row<Is>(std::make_index_sequence<n_edges> {}), ...);
}

int main()
{
    all(std::make_index_sequence<n_edges> {});
    std::printf("%s: cases=%ld bad=%ld\n", sizeof(F) == 4 ? "f32" : "f64", g_cases, g_bad);
    return g_bad != 0 ? 1 : 0;
}
