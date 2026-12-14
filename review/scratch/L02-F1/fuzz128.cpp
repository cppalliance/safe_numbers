// Fuzz target: integer ops across all widths (8..128, both signednesses) and policy forms,
// checked against the cpp_int oracle (C.UINT.TABLE.1, C.SINT.TABLE.1, C.HANDLER.*, C.POLICY.*).
// Input: [type][op][family] then operands (edge-biased). Strict is left to the exhaustive sweep.

#include <boost/safe_numbers.hpp>
#include "fuzz/fuzz_common.hpp"
#include "oracle/adapt.hpp"
#include "oracle/int_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/recording_handler.hpp"

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using so::op;
using so::policy;

namespace
{

// The saturating and recording-handler forms of each throwing type.
template <class T>
struct forms;

#define SN_FORMS(X)                                                                                                    \
    template <>                                                                                                        \
    struct forms<X>                                                                                                    \
    {                                                                                                                  \
        using sat = sat_##X;                                                                                           \
        using rec = basic_##X<sn::recording_handler>;                                                                  \
    }

SN_FORMS(u8);
SN_FORMS(u16);
SN_FORMS(u32);
SN_FORMS(u64);
SN_FORMS(u128);
SN_FORMS(i8);
SN_FORMS(i16);
SN_FORMS(i32);
SN_FORMS(i64);
SN_FORMS(i128);
#undef SN_FORMS

template <op O, class T>
auto apply_op(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return a + b;
    }
    else if constexpr (O == op::sub)
    {
        return a - b;
    }
    else if constexpr (O == op::mul)
    {
        return a * b;
    }
    else if constexpr (O == op::div)
    {
        return a / b;
    }
    else if constexpr (O == op::mod)
    {
        return a % b;
    }
    else if constexpr (O == op::shl)
    {
        return a << b;
    }
    else if constexpr (O == op::shr)
    {
        return a >> b;
    }
    else if constexpr (O == op::neg)
    {
        return -a;
    }
    else if constexpr (O == op::inc)
    {
        auto y {a};
        return ++y;
    }
    else
    {
        auto y {a};
        return --y;
    }
}

template <op O, class T>
void apply_compound(T& y, const T b)
{
    if constexpr (O == op::add)
    {
        y += b;
    }
    else if constexpr (O == op::sub)
    {
        y -= b;
    }
    else if constexpr (O == op::mul)
    {
        y *= b;
    }
    else if constexpr (O == op::div)
    {
        y /= b;
    }
    else if constexpr (O == op::mod)
    {
        y %= b;
    }
    else if constexpr (O == op::shl)
    {
        y <<= b;
    }
    else if constexpr (O == op::shr)
    {
        y >>= b;
    }
    else if constexpr (O == op::inc)
    {
        y++;
    }
    else if constexpr (O == op::dec)
    {
        y--;
    }
}

template <op O, class T>
auto f_checked(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return checked_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return checked_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return checked_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return checked_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return checked_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return checked_shl(a, b);
    }
    else
    {
        return checked_shr(a, b);
    }
}

template <op O, class T>
auto f_overflowing(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return overflowing_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return overflowing_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return overflowing_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return overflowing_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return overflowing_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return overflowing_shl(a, b);
    }
    else
    {
        return overflowing_shr(a, b);
    }
}

template <op O, class T>
auto f_saturating(const T a, const T b)
{
    if constexpr (O == op::add)
    {
        return saturating_add(a, b);
    }
    else if constexpr (O == op::sub)
    {
        return saturating_sub(a, b);
    }
    else if constexpr (O == op::mul)
    {
        return saturating_mul(a, b);
    }
    else if constexpr (O == op::div)
    {
        return saturating_div(a, b);
    }
    else if constexpr (O == op::mod)
    {
        return saturating_mod(a, b);
    }
    else if constexpr (O == op::shl)
    {
        return saturating_shl(a, b);
    }
    else
    {
        return saturating_shr(a, b);
    }
}

std::string ctx_of(const char* tn, const char* family, const op o, const big& a, const big& b)
{
    return std::string {tn} + " " + family + " " + so::to_string(o) + " a=" + a.str() + " b=" + b.str() + ": ";
}

template <class T, op O>
void run(sn::fuzz::reader& r, const char* tn)
{
    using S = typename forms<T>::sat;
    using H = typename forms<T>::rec;
    using B = typename T::basis_type;
    constexpr auto t {so::int_type_of<T>()};
    constexpr bool unary {O == op::neg || O == op::inc || O == op::dec};
    big a {sn::fuzz::pick_int(r, t.bits, t.is_signed)};
    big b {unary ? big {0} : sn::fuzz::pick_int(r, t.bits, t.is_signed)};
    if constexpr (!unary && O != op::shl && O != op::shr)
    {
        // L02-F1: frontier bias. mode 1: |a| = floor(M / |b|) + d; mode 2: a + b = limit + d; mode 3: a = q * b + r.
        const auto mode {r.u8() & 7};
        const big lo {so::min_of<big>(t)};
        const big hi {so::max_of<big>(t)};
        const int d {static_cast<int>(r.u8() % 5) - 2};
        if (mode == 1 && b != 0)
        {
            const auto neg_a {t.is_signed && (r.u8() & 1) != 0};
            const big ab {b < 0 ? big {-b} : b};
            const big m {(neg_a != (b < 0)) ? big {-lo} : hi};
            big mag {m / ab + d};
            if (mag < 0)
            {
                mag = 0;
            }
            const big cand {neg_a ? big {-mag} : mag};
            if (cand >= lo && cand <= hi)
            {
                a = cand;
            }
        }
        else if (mode == 2)
        {
            const big cand {((r.u8() & 1) != 0 ? hi : lo) - b + d};
            if (cand >= lo && cand <= hi)
            {
                a = cand;
            }
        }
        else if (mode == 3 && b != 0)
        {
            const big q {sn::fuzz::pick_int(r, t.bits, t.is_signed)};
            const big cand {q / (b < 0 ? big {-b} : b) * b + d};
            if (cand >= lo && cand <= hi)
            {
                a = cand;
            }
        }
        if ((r.u8() & 15) == 0)
        {
            const big tmp {a};
            a = b;
            b = tmp;
        }
    }
    if constexpr (O == op::shl || O == op::shr)
    {
        if ((r.u8() & 3) != 0)
        {
            b = big {r.u8() % (2 * t.bits + 1)}; // mostly shift amounts in 0..2N
        }
    }
    const auto ta {so::from_z<T>(a)};
    const auto tb {so::from_z<T>(b)};
    const auto family {r.u8() % 8};
    const char* clause {t.is_signed ? "C.SINT.TABLE.1" : "C.UINT.TABLE.1"};
    const auto check = [&](const char* name, const policy p, const so::observation& ob)
    {
        const auto x {so::expect<big>(t, p, O, a, b)};
        const auto err {so::check(x, sn::fuzz::plant(ob, a == b))};
        sn::fuzz::expect_ok(x.clause[0] != '\0' ? x.clause : clause,
                            err.empty() ? err : ctx_of(tn, name, O, a, b) + err);
    };
    switch (family)
    {
        case 0:
            check("operator", policy::throw_exception, so::observe([&] { return apply_op<O>(ta, tb); }));
            break;
        case 1:
            if constexpr (O != op::neg)
            {
                // Compound assignment and postfix: same outcome, lhs unchanged after a throw (Q-08).
                auto y {ta};
                const auto ob {so::observe(
                    [&]
                    {
                        apply_compound<O>(y, tb);
                        return y;
                    })};
                check("compound", policy::throw_exception, ob);
                if (ob.form == so::seen::threw && so::to_z(y) != a)
                {
                    sn::fuzz::expect_ok("C.UINT.COMPOUND.2",
                                        ctx_of(tn, "compound", O, a, b) + "lhs changed by a throwing operation");
                }
            }
            break;
        case 2:
            check("sat_operator", policy::saturate,
                  so::observe([&] { return apply_op<O>(so::from_z<S>(a), so::from_z<S>(b)); }));
            break;
        case 3:
            check("handler_operator", policy::handler,
                  so::observe_handler<B>([&] { return apply_op<O>(so::from_z<H>(a), so::from_z<H>(b)); }));
            break;
        case 4:
            if constexpr (!unary)
            {
                check("checked_fn", policy::checked, so::observe([&] { return f_checked<O>(ta, tb); }));
            }
            break;
        case 5:
            if constexpr (!unary)
            {
                check("overflowing_fn", policy::overflow_tuple, so::observe([&] { return f_overflowing<O>(ta, tb); }));
            }
            break;
        case 6:
            if constexpr (!unary)
            {
                check("saturating_fn", policy::saturate, so::observe([&] { return f_saturating<O>(ta, tb); }));
            }
            break;
        default:
            if constexpr ((O == op::add || O == op::mul) && t.bits < 128)
            {
                check("widening_fn", policy::widen,
                      so::observe([&] { return O == op::add ? widening_add(ta, tb) : widening_mul(ta, tb); }));
            }
            break;
    }
}

template <class T>
void run_type(sn::fuzz::reader& r, const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    switch (r.u8() % 10)
    {
        case 0:
            run<T, op::add>(r, tn);
            break;
        case 1:
            run<T, op::sub>(r, tn);
            break;
        case 2:
            run<T, op::mul>(r, tn);
            break;
        case 3:
            run<T, op::div>(r, tn);
            break;
        case 4:
            run<T, op::mod>(r, tn);
            break;
        case 5:
            if constexpr (!t.is_signed)
            {
                run<T, op::shl>(r, tn);
            }
            break;
        case 6:
            if constexpr (!t.is_signed)
            {
                run<T, op::shr>(r, tn);
            }
            break;
        case 7:
            if constexpr (t.is_signed)
            {
                run<T, op::neg>(r, tn);
            }
            break;
        case 8:
            run<T, op::inc>(r, tn);
            break;
        default:
            run<T, op::dec>(r, tn);
            break;
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, const std::size_t size)
{
    sn::fuzz::reader r {data, size};
    if ((r.u8() & 1) == 0)
    {
        run_type<u128>(r, "u128");
    }
    else
    {
        run_type<i128>(r, "i128");
    }
    return 0;
}
