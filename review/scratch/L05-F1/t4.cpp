// L05-F1 H6: static side of the policy matrix: noexcept table (C.POLICY.NOEXCEPT.1/.2,
// C.HANDLER.NOEXCEPT.1), result types (C.POLICY.EQUIV.2/.3, C.POLICY.WIDEN.1), alias identities,
// plus widening values on every policy form.

#include <boost/safe_numbers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>

namespace bsn = boost::safe_numbers;
namespace so = sn::oracle;
using so::big;
using bsn::overflow_policy;

struct nx_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind, const T v, const char*) const noexcept -> T
    {
        return v;
    }
};

struct th_h
{
    template <class T>
    constexpr auto on_error(const bsn::error_kind, const T v, const char*) const -> T
    {
        return v;
    }
};

static int n_bad {0};
static int n_chk {0};

#define CHK(...)                                                     \
    do                                                               \
    {                                                                \
        ++n_chk;                                                     \
        if (!(__VA_ARGS__))                                          \
        {                                                            \
            ++n_bad;                                                 \
            std::printf("VIOLATION: %s : %s\n", tn, #__VA_ARGS__);   \
        }                                                            \
    } while (false)

template <class T>
T dv() noexcept;

template <template <class> class basic, class W, const bool is_signed, const bool has_wide>
static void check(const char* tn)
{
    using thr = basic<bsn::throwing>;
    using sat = basic<bsn::saturating>;
    using str = basic<bsn::strict>;
    using hnx = basic<nx_h>;
    using hth = basic<th_h>;

    // identities
    CHK(thr::error_policy == overflow_policy::throw_exception);
    CHK(sat::error_policy == overflow_policy::saturate);
    CHK(str::error_policy == overflow_policy::strict);

    // (a) throwing operators
    CHK(!noexcept(dv<thr>() + dv<thr>()));
    CHK(!noexcept(dv<thr>() - dv<thr>()));
    CHK(!noexcept(dv<thr>() * dv<thr>()));
    CHK(!noexcept(dv<thr>() / dv<thr>()));
    CHK(!noexcept(dv<thr>() % dv<thr>()));
    CHK(!noexcept(++dv<thr&>()));
    CHK(!noexcept(dv<thr&>()++));
    CHK(!noexcept(--dv<thr&>()));
    CHK(!noexcept(dv<thr&>()--));
    CHK(!noexcept(dv<thr&>() += dv<thr>()));
    CHK(!noexcept(dv<thr&>() -= dv<thr>()));
    CHK(!noexcept(dv<thr&>() *= dv<thr>()));
    CHK(!noexcept(dv<thr&>() /= dv<thr>()));
    CHK(!noexcept(dv<thr&>() %= dv<thr>()));
    // (b) saturate
    CHK(noexcept(dv<sat>() + dv<sat>()));
    CHK(noexcept(dv<sat>() - dv<sat>()));
    CHK(noexcept(dv<sat>() * dv<sat>()));
    CHK(!noexcept(dv<sat>() / dv<sat>()));
    CHK(!noexcept(dv<sat>() % dv<sat>()));
    CHK(noexcept(++dv<sat&>()));
    CHK(noexcept(dv<sat&>()++));
    CHK(noexcept(--dv<sat&>()));
    CHK(noexcept(dv<sat&>()--));
    CHK(noexcept(dv<sat&>() += dv<sat>()));
    CHK(noexcept(dv<sat&>() *= dv<sat>()));
    CHK(!noexcept(dv<sat&>() /= dv<sat>()));
    CHK(!noexcept(dv<sat&>() %= dv<sat>()));
    // (c) strict
    CHK(noexcept(dv<str>() + dv<str>()));
    CHK(noexcept(dv<str>() - dv<str>()));
    CHK(noexcept(dv<str>() * dv<str>()));
    CHK(noexcept(dv<str>() / dv<str>()));
    CHK(noexcept(dv<str>() % dv<str>()));
    CHK(noexcept(++dv<str&>()));
    CHK(noexcept(dv<str&>()--));
    CHK(noexcept(dv<str&>() /= dv<str>()));
    // handler: follows on_error
    CHK(noexcept(dv<hnx>() + dv<hnx>()));
    CHK(noexcept(dv<hnx>() * dv<hnx>()));
    CHK(noexcept(dv<hnx>() / dv<hnx>()));
    CHK(noexcept(dv<hnx>() % dv<hnx>()));
    CHK(noexcept(++dv<hnx&>()));
    CHK(noexcept(dv<hnx&>()--));
    CHK(noexcept(dv<hnx&>() /= dv<hnx>()));
    CHK(!noexcept(dv<hth>() + dv<hth>()));
    CHK(!noexcept(dv<hth>() - dv<hth>()));
    CHK(!noexcept(dv<hth>() * dv<hth>()));
    CHK(!noexcept(dv<hth>() / dv<hth>()));
    CHK(!noexcept(dv<hth>() % dv<hth>()));
    CHK(!noexcept(++dv<hth&>()));
    CHK(!noexcept(dv<hth&>()++));
    CHK(!noexcept(--dv<hth&>()));
    CHK(!noexcept(dv<hth&>()--));
    CHK(!noexcept(dv<hth&>() += dv<hth>()));
    CHK(!noexcept(dv<hth&>() /= dv<hth>()));
    if constexpr (is_signed)
    {
        CHK(!noexcept(-dv<thr>()));
        CHK(noexcept(-dv<sat>()));
        CHK(noexcept(-dv<str>()));
        CHK(noexcept(-dv<hnx>()));
        CHK(!noexcept(-dv<hth>()));
        CHK(noexcept(+dv<thr>()));
    }
    else
    {
        CHK(!noexcept(dv<thr>() << dv<thr>()));
        CHK(!noexcept(dv<thr>() >> dv<thr>()));
        CHK(!noexcept(dv<thr&>() <<= dv<thr>()));
        CHK(noexcept(dv<sat>() << dv<sat>()));
        CHK(noexcept(dv<sat>() >> dv<sat>()));
        CHK(noexcept(dv<str>() << dv<str>()));
        CHK(noexcept(dv<hnx>() << dv<hnx>()));
        CHK(!noexcept(dv<hth>() << dv<hth>()));
        CHK(!noexcept(dv<hth>() >> dv<hth>()));
        CHK(noexcept(~dv<thr>()));
        CHK(noexcept(dv<thr>() & dv<thr>()));
        CHK(noexcept(bsn::saturating_shl(dv<thr>(), dv<thr>())));
        CHK(noexcept(bsn::overflowing_shr(dv<hth>(), dv<hth>())));
        CHK(noexcept(bsn::checked_shl(dv<hth>(), dv<hth>())));
        CHK(noexcept(bsn::strict_shl(dv<thr>(), dv<thr>())));
        CHK(!noexcept(bsn::shl<overflow_policy::throw_exception>(dv<sat>(), dv<sat>())));
        CHK(noexcept(bsn::shl<overflow_policy::saturate>(dv<thr>(), dv<thr>())));
        CHK(noexcept(bsn::shr<overflow_policy::checked>(dv<hth>(), dv<hth>())));
    }

    // named functions, on every operand form X (the noexcept must not depend on X)
    const auto named = [&]<class X>(const char* tn)
    {
        CHK(noexcept(bsn::saturating_add(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::saturating_sub(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::saturating_mul(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::saturating_div(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::saturating_mod(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::overflowing_add(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::overflowing_sub(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::overflowing_mul(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::overflowing_div(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::overflowing_mod(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::checked_add(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::checked_sub(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::checked_mul(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::checked_div(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::checked_mod(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::strict_add(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::strict_sub(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::strict_mul(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::strict_div(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::strict_mod(dv<X>(), dv<X>())));
        // generic
        CHK(!noexcept(bsn::add<overflow_policy::throw_exception>(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::sub<overflow_policy::throw_exception>(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::mul<overflow_policy::throw_exception>(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::div<overflow_policy::throw_exception>(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::mod<overflow_policy::throw_exception>(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::add<overflow_policy::saturate>(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::div<overflow_policy::saturate>(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::mul<overflow_policy::overflow_tuple>(dv<X>(), dv<X>())));
        CHK(!noexcept(bsn::mod<overflow_policy::overflow_tuple>(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::div<overflow_policy::checked>(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::mod<overflow_policy::strict>(dv<X>(), dv<X>())));
        CHK(noexcept(bsn::sub<overflow_policy::strict>(dv<X>(), dv<X>())));
        // result types keep the operand's policy form
        CHK(std::is_same_v<decltype(bsn::saturating_add(dv<X>(), dv<X>())), X>);
        CHK(std::is_same_v<decltype(bsn::saturating_div(dv<X>(), dv<X>())), X>);
        CHK(std::is_same_v<decltype(bsn::overflowing_mul(dv<X>(), dv<X>())), std::pair<X, bool>>);
        CHK(std::is_same_v<decltype(bsn::overflowing_mod(dv<X>(), dv<X>())), std::pair<X, bool>>);
        CHK(std::is_same_v<decltype(bsn::checked_sub(dv<X>(), dv<X>())), std::optional<X>>);
        CHK(std::is_same_v<decltype(bsn::checked_div(dv<X>(), dv<X>())), std::optional<X>>);
        CHK(std::is_same_v<decltype(bsn::strict_mul(dv<X>(), dv<X>())), X>);
        CHK(std::is_same_v<decltype(bsn::add<overflow_policy::throw_exception>(dv<X>(), dv<X>())), X>);
        CHK(std::is_same_v<decltype(bsn::add<overflow_policy::saturate>(dv<X>(), dv<X>())), X>);
        CHK(std::is_same_v<decltype(bsn::mul<overflow_policy::overflow_tuple>(dv<X>(), dv<X>())), std::pair<X, bool>>);
        CHK(std::is_same_v<decltype(bsn::div<overflow_policy::checked>(dv<X>(), dv<X>())), std::optional<X>>);
        CHK(std::is_same_v<decltype(bsn::mod<overflow_policy::strict>(dv<X>(), dv<X>())), X>);
        CHK(std::is_same_v<decltype(dv<X>() + dv<X>()), X>);
        CHK(std::is_same_v<decltype(dv<X>() % dv<X>()), X>);
        CHK(std::is_same_v<decltype(dv<X&>() += dv<X>()), X&>);
        CHK(std::is_same_v<decltype(++dv<X&>()), X&>);
        CHK(std::is_same_v<decltype(dv<X&>()++), X>);
    };
    named.template operator()<thr>(tn);
    named.template operator()<sat>(tn);
    named.template operator()<str>(tn);
    named.template operator()<hnx>(tn);
    named.template operator()<hth>(tn);

    if constexpr (has_wide)
    {
        const auto wide = [&]<class X, class WX>(const char* tn)
        {
            CHK(noexcept(bsn::widening_add(dv<X>(), dv<X>())));
            CHK(noexcept(bsn::widening_mul(dv<X>(), dv<X>())));
            CHK(noexcept(bsn::add<overflow_policy::widen>(dv<X>(), dv<X>())));
            CHK(std::is_same_v<decltype(bsn::widening_add(dv<X>(), dv<X>())), WX>);
            CHK(std::is_same_v<decltype(bsn::widening_mul(dv<X>(), dv<X>())), WX>);
            CHK(std::is_same_v<decltype(bsn::add<overflow_policy::widen>(dv<X>(), dv<X>())), WX>);
            CHK(std::is_same_v<decltype(bsn::mul<overflow_policy::widen>(dv<X>(), dv<X>())), WX>);
            // values at the extremes
            using B = typename X::basis_type;
            const B ex[] {std::numeric_limits<B>::min(), std::numeric_limits<B>::max(), B {0}, B {1}, static_cast<B>(-1), static_cast<B>(std::numeric_limits<B>::max() / 2 + 1), static_cast<B>(std::numeric_limits<B>::min() / 2), B {3}, static_cast<B>(-3)};
            for (const B a : ex)
            {
                for (const B b : ex)
                {
                    const X xa {sn::opaque(a)};
                    const X xb {sn::opaque(b)};
                    const big za {so::to_z(xa)};
                    const big zb {so::to_z(xb)};
                    CHK(so::to_z(bsn::widening_add(xa, xb)) == za + zb);
                    CHK(so::to_z(bsn::widening_mul(xa, xb)) == za * zb);
                    CHK(so::to_z(bsn::add<overflow_policy::widen>(xa, xb)) == za + zb);
                    CHK(so::to_z(bsn::mul<overflow_policy::widen>(xa, xb)) == za * zb);
                    constexpr auto c1 {bsn::widening_mul(X {std::numeric_limits<B>::max()}, X {std::numeric_limits<B>::max()})};
                    constexpr auto c2 {bsn::widening_add(X {std::numeric_limits<B>::min()}, X {std::numeric_limits<B>::min()})};
                    CHK(so::to_z(c1) == so::to_z(std::numeric_limits<B>::max()) * so::to_z(std::numeric_limits<B>::max()));
                    CHK(so::to_z(c2) == so::to_z(std::numeric_limits<B>::min()) * 2);
                }
            }
        };
        wide.template operator()<thr, typename W::template basic<bsn::throwing>>(tn);
        wide.template operator()<sat, typename W::template basic<bsn::saturating>>(tn);
        wide.template operator()<str, typename W::template basic<bsn::strict>>(tn);
        wide.template operator()<hnx, typename W::template basic<nx_h>>(tn);
        wide.template operator()<hth, typename W::template basic<th_h>>(tn);
    }
}

#define WRAP(NAME, A)             \
    struct NAME                   \
    {                             \
        template <class H>        \
        using basic = bsn::A<H>;  \
    };

WRAP(w_i16, basic_i16)
WRAP(w_i32, basic_i32)
WRAP(w_i64, basic_i64)
WRAP(w_i128, basic_i128)
WRAP(w_u16, basic_u16)
WRAP(w_u32, basic_u32)
WRAP(w_u64, basic_u64)
WRAP(w_u128, basic_u128)

struct w_none
{
};

int main()
{
    check<bsn::basic_i8, w_i16, true, true>("i8");
    check<bsn::basic_i16, w_i32, true, true>("i16");
    check<bsn::basic_i32, w_i64, true, true>("i32");
    check<bsn::basic_i64, w_i128, true, true>("i64");
    check<bsn::basic_i128, w_none, true, false>("i128");
    check<bsn::basic_u8, w_u16, false, true>("u8");
    check<bsn::basic_u16, w_u32, false, true>("u16");
    check<bsn::basic_u32, w_u64, false, true>("u32");
    check<bsn::basic_u64, w_u128, false, true>("u64");
    check<bsn::basic_u128, w_none, false, false>("u128");
    std::printf("checks %d, bad %d\n", n_chk, n_bad);
    return n_bad == 0 ? 0 : 1;
}
