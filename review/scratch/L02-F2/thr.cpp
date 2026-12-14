// H1/H4: throwing handler on basic_u128/basic_i128, and the message channel of the
// default throwing types and of the handler msg argument, against cpp_int.
#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <string>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;

static long cases {0};
static long violations {0};

static void report(const char* form, const char* opname, const so::big& a, const so::big& b, const std::string& why)
{
    ++violations;
    if (violations <= 60)
    {
        std::printf("VIOLATION: %s %s a=%s b=%s: %s\n", form, opname, a.str().c_str(), b.str().c_str(), why.c_str());
    }
}

static const char* op_name(const so::op o)
{
    switch (o)
    {
        case so::op::add: return "add";
        case so::op::sub: return "sub";
        case so::op::mul: return "mul";
        case so::op::div: return "div";
        case so::op::mod: return "mod";
        case so::op::shl: return "shl";
        case so::op::shr: return "shr";
        case so::op::neg: return "neg";
        case so::op::inc: return "inc";
        case so::op::dec: return "dec";
        default: return "?";
    }
}

template <class T>
T apply(const so::op o, const T a, const T b)
{
    switch (o)
    {
        case so::op::add: return a + b;
        case so::op::sub: return a - b;
        case so::op::mul: return a * b;
        case so::op::div: return a / b;
        case so::op::mod: return a % b;
        case so::op::shl:
            if constexpr (!std::numeric_limits<typename T::basis_type>::is_signed) { return a << b; }
            break;
        case so::op::shr:
            if constexpr (!std::numeric_limits<typename T::basis_type>::is_signed) { return a >> b; }
            break;
        case so::op::neg:
            if constexpr (std::numeric_limits<typename T::basis_type>::is_signed) { return -a; }
            break;
        case so::op::inc: { auto c {a}; ++c; return c; }
        case so::op::dec: { auto c {a}; --c; return c; }
        default: break;
    }
    return a;
}

// Compound form; returns the stored value, leaves `x` visible to the caller through ref.
template <class T>
void apply_compound(const so::op o, T& x, const T b)
{
    switch (o)
    {
        case so::op::add: x += b; break;
        case so::op::sub: x -= b; break;
        case so::op::mul: x *= b; break;
        case so::op::div: x /= b; break;
        case so::op::mod: x %= b; break;
        case so::op::shl:
            if constexpr (!std::numeric_limits<typename T::basis_type>::is_signed) { x <<= b; }
            break;
        case so::op::shr:
            if constexpr (!std::numeric_limits<typename T::basis_type>::is_signed) { x >>= b; }
            break;
        case so::op::inc: x++; break;
        case so::op::dec: x--; break;
        default: break;
    }
}

template <class Plain, class Thr, class Rec>
void run(const char* tname)
{
    using B = typename Plain::basis_type;
    constexpr auto t {so::int_type_of<Plain>()};
    auto vals {sn::edges::int_edges_z(t.bits, t.is_signed)};
    std::vector<so::op> ops {so::op::add, so::op::sub, so::op::mul, so::op::div, so::op::mod, so::op::inc, so::op::dec};
    if (t.is_signed)
    {
        ops.push_back(so::op::neg);
    }
    else
    {
        ops.push_back(so::op::shl);
        ops.push_back(so::op::shr);
        for (int k : {0, 1, 63, 64, 65, 126, 127, 128, 129, 200})
        {
            vals.push_back(so::big {k});
        }
    }
    std::printf("%s: %zu edge values\n", tname, vals.size());
    for (const auto& a : vals)
    {
        for (const auto& b : vals)
        {
            for (const auto o : ops)
            {
                const auto unary {o == so::op::neg || o == so::op::inc || o == so::op::dec};
                if (unary && &b != &vals[0])
                {
                    continue;
                }
                ++cases;
                const auto xt {so::expect(t, so::policy::throw_exception, o, a, b)};
                const auto xh {so::expect(t, so::policy::handler, o, a, b)};

                // 1. default throwing type: value channel and message channel
                {
                    const auto pa {sn::opaque(so::from_z<Plain>(a))};
                    const auto pb {sn::opaque(so::from_z<Plain>(b))};
                    const auto ob {so::observe([&] { return apply(o, pa, pb); })};
                    if (const auto e {so::check(xt, ob)}; !e.empty())
                    {
                        report(tname, op_name(o), a, b, e);
                    }
                    if (const auto e {so::check_message(t, o, xt, ob)}; !e.empty())
                    {
                        report(tname, op_name(o), a, b, e);
                    }
                    // compound: same outcome, strong guarantee
                    if (o != so::op::neg)
                    {
                        auto x {sn::opaque(so::from_z<Plain>(a))};
                        const auto oc {so::observe([&] { apply_compound(o, x, pb); return x; })};
                        if (const auto e {so::check(xt, oc)}; !e.empty())
                        {
                            report(tname, (std::string {op_name(o)} + "=").c_str(), a, b, e);
                        }
                        if (const auto e {so::check_message(t, o, xt, oc)}; !e.empty())
                        {
                            report(tname, (std::string {op_name(o)} + "=").c_str(), a, b, e);
                        }
                        if (oc.form == so::seen::threw && so::to_z(x) != a)
                        {
                            report(tname, (std::string {op_name(o)} + "=").c_str(), a, b, "lhs changed after throw: " + so::to_z(x).str());
                        }
                    }
                }
                // 2. recording handler: msg channel
                {
                    const auto pa {sn::opaque(so::from_z<Rec>(a))};
                    const auto pb {sn::opaque(so::from_z<Rec>(b))};
                    const auto ob {so::observe_handler<B>([&] { return apply(o, pa, pb); })};
                    if (const auto e {so::check(xh, ob)}; !e.empty())
                    {
                        report("rec-handler", op_name(o), a, b, e);
                    }
                    if (const auto e {so::check_message(t, o, xh, ob)}; !e.empty())
                    {
                        report("rec-handler", op_name(o), a, b, e);
                    }
                }
                // 3. throwing handler: exception passes through, one call, strong guarantee
                {
                    const auto pa {sn::opaque(so::from_z<Thr>(a))};
                    const auto pb {sn::opaque(so::from_z<Thr>(b))};
                    for (int compound {0}; compound < 2; ++compound)
                    {
                        if (compound == 1 && o == so::op::neg)
                        {
                            continue;
                        }
                        auto x {pa};
                        const auto ob {so::observe_handler<B>([&] { if (compound == 1) { apply_compound(o, x, pb); return x; } return apply(o, pa, pb); })};
                        const std::string form {compound == 1 ? "thr-handler(compound)" : "thr-handler"};
                        if (xh.form == so::outcome::handler)
                        {
                            const auto want_msg {so::expected_message(t, o, xh.cls)};
                            if (ob.form != so::seen::threw || ob.exc_type.find("handler_exception") == std::string::npos)
                            {
                                report(form.c_str(), op_name(o), a, b, "expected sn::handler_exception; observed " + so::describe(ob));
                            }
                            else if (ob.handler_calls != 1 || ob.handler_kind != xh.error || ob.handler_fallback != xh.value)
                            {
                                report(form.c_str(), op_name(o), a, b, "handler args: calls=" + std::to_string(ob.handler_calls) + " kind=" + ob.handler_kind_name + " fallback=" + ob.handler_fallback.str() + " expected kind=" + so::to_string(xh.error) + " fallback=" + xh.value.str());
                            }
                            else if (ob.what != want_msg)
                            {
                                report(form.c_str(), op_name(o), a, b, "msg \"" + ob.what + "\" expected \"" + want_msg + "\"");
                            }
                            if (compound == 1 && so::to_z(x) != a)
                            {
                                report(form.c_str(), op_name(o), a, b, "lhs changed after handler throw: " + so::to_z(x).str());
                            }
                        }
                        else if (xh.form == so::outcome::value)
                        {
                            if (ob.form != so::seen::value || ob.value != xh.value || ob.handler_calls != 0)
                            {
                                report(form.c_str(), op_name(o), a, b, "expected value " + xh.value.str() + "; observed " + so::describe(ob));
                            }
                        }
                    }
                }
            }
        }
    }
}

int main()
{
    run<u128, basic_u128<sn::recording_throw_handler>, basic_u128<sn::recording_handler>>("u128");
    run<i128, basic_i128<sn::recording_throw_handler>, basic_i128<sn::recording_handler>>("i128");
    std::printf("cases=%ld violations=%ld\n", cases, violations);
    return violations != 0 ? 1 : 0;
}
