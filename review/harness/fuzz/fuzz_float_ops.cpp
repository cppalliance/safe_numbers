// Fuzz target: f32/f64 + - * / under every float policy form, checked against the independent
// classifier and the native IEEE result (C.FLOAT.CLASSIFY.1, C.FLOAT.THROW.1, C.FLOAT.VALUE.1,
// C.FLOAT.SAT.1, C.FLOAT.OVF.1, C.FLOAT.HANDLER.1). Operands are edge-biased bit patterns,
// signaling NaNs with payloads included.

#include <boost/safe_numbers.hpp>
#include "fuzz/fuzz_common.hpp"
#include "oracle/float_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/recording_handler.hpp"

using namespace boost::safe_numbers;
namespace so = sn::oracle;
namespace fp = sn::fp;
using fp::fop;

namespace
{

template <fop O, class T>
auto apply_op(const T a, const T b)
{
    if constexpr (O == fop::add)
    {
        return a + b;
    }
    else if constexpr (O == fop::sub)
    {
        return a - b;
    }
    else if constexpr (O == fop::mul)
    {
        return a * b;
    }
    else
    {
        return a / b;
    }
}

template <fop O, class T>
auto overflowing(const T a, const T b)
{
    if constexpr (O == fop::add)
    {
        return overflowing_add(a, b);
    }
    else if constexpr (O == fop::sub)
    {
        return overflowing_sub(a, b);
    }
    else if constexpr (O == fop::mul)
    {
        return overflowing_mul(a, b);
    }
    else
    {
        return overflowing_div(a, b);
    }
}

template <class F, class T, class S, class H, fop O>
void run(sn::fuzz::reader& r)
{
    using U = fp::bits_t<F>;
    const U ab {sn::fuzz::pick_float_bits<U>(r)};
    const U bb {sn::fuzz::pick_float_bits<U>(r)};
    const F a {fp::from_bits<F>(ab)};
    const F b {fp::from_bits<F>(bb)};
    const auto e {fp::evaluate<F>(O, ab, bb)};
    const auto where {
        [&](const char* family)
        {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "%s %s %s a=0x%llx b=0x%llx (%a, %a): ", sizeof(F) == 4 ? "f32" : "f64",
                          family, fp::to_string(O), static_cast<unsigned long long>(ab),
                          static_cast<unsigned long long>(bb), static_cast<double>(a), static_cast<double>(b));
            return std::string {buf};
        }};
    if (e.cat == fp::category::unclassified)
    {
        sn::fuzz::violation("harness", where("oracle") + "unclassified result in the default environment");
    }
    switch (r.u8() % 4)
    {
        case 0:
        {
            const auto ob {so::observe([&] { return apply_op<O>(T {a}, T {b}); })};
            const auto err {so::check_float<F>(so::policy::throw_exception, e, sn::fuzz::plant(ob, ab == bb))};
            sn::fuzz::expect_ok("C.FLOAT.CLASSIFY.1", err.empty() ? err : where("operator") + err);
            if (ob.form == so::seen::threw && ob.what != fp::expected_message<F>(O, e.cat))
            {
                sn::fuzz::expect_ok("C.FLOAT.THROW.1.msg", where("operator") + "what() \"" + ob.what +
                                                               "\", expected \"" + fp::expected_message<F>(O, e.cat) +
                                                               "\"");
            }
            break;
        }
        case 1:
        {
            const auto err {
                so::check_float<F>(so::policy::saturate, e, so::observe([&] { return apply_op<O>(S {a}, S {b}); }))};
            sn::fuzz::expect_ok("C.FLOAT.SAT.1", err.empty() ? err : where("sat_operator") + err);
            break;
        }
        case 2:
        {
            const auto err {so::check_float<F>(so::policy::overflow_tuple, e,
                                               so::observe([&] { return overflowing<O>(T {a}, T {b}); }))};
            sn::fuzz::expect_ok("C.FLOAT.OVF.1", err.empty() ? err : where("overflowing_fn") + err);
            break;
        }
        default:
        {
            const auto err {so::check_float<F>(so::policy::handler, e,
                                               so::observe_handler<F>([&] { return apply_op<O>(H {a}, H {b}); }))};
            sn::fuzz::expect_ok("C.FLOAT.HANDLER.1", err.empty() ? err : where("handler_operator") + err);
            break;
        }
    }
}

template <class F, class T, class S, class H>
void run_type(sn::fuzz::reader& r)
{
    switch (r.u8() % 4)
    {
        case 0:
            run<F, T, S, H, fop::add>(r);
            break;
        case 1:
            run<F, T, S, H, fop::sub>(r);
            break;
        case 2:
            run<F, T, S, H, fop::mul>(r);
            break;
        default:
            run<F, T, S, H, fop::div>(r);
            break;
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, const std::size_t size)
{
    sn::fuzz::reader r {data, size};
    if ((r.u8() & 1) == 0)
    {
        run_type<float, f32, sat_f32, basic_f32<sn::recording_handler>>(r);
    }
    else
    {
        run_type<double, f64, sat_f64, basic_f64<sn::recording_handler>>(r);
    }
    return 0;
}
