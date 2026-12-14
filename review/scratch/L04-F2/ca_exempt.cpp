// H9: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, runtime code with constant operands in a
// form C.CA.EXEMPT.1 exempts must build (and give the policy's value).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
namespace bsn = boost::safe_numbers;
using P = overflow_policy;

struct fb_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind, const U value, const char*) const noexcept -> U
    {
        return value;
    }
};

static unsigned long long acc {};

template <typename X>
[[gnu::noinline]] void sink(const X& x)
{
    acc += static_cast<unsigned long long>(sizeof(x));
}

template <typename T>
void common()
{
    using B = typename T::basis_type;
    const T mx {std::numeric_limits<B>::max()};
    const T mn {std::numeric_limits<B>::min()};
    const T one {B {1}};
    const T two {B {2}};
    const T zero {B {0}};
    sink(saturating_add(mx, one)); sink(saturating_sub(mn, one)); sink(saturating_mul(mx, two));
    sink(overflowing_add(mx, one)); sink(overflowing_sub(mn, one)); sink(overflowing_mul(mx, two));
    sink(checked_add(mx, one)); sink(checked_sub(mn, one)); sink(checked_mul(mx, two));
    sink(checked_div(one, zero)); sink(checked_mod(one, zero));
    sink(bsn::add<P::saturate>(mx, one)); sink(bsn::sub<P::saturate>(mn, one)); sink(bsn::mul<P::saturate>(mx, two));
    sink(bsn::add<P::overflow_tuple>(mx, one)); sink(bsn::sub<P::overflow_tuple>(mn, one)); sink(bsn::mul<P::overflow_tuple>(mx, two));
    sink(bsn::add<P::checked>(mx, one)); sink(bsn::sub<P::checked>(mn, one)); sink(bsn::mul<P::checked>(mx, two));
    sink(bsn::div<P::checked>(one, zero)); sink(bsn::mod<P::checked>(one, zero));
}

template <typename T>
void unsigned_only()
{
    using B = typename T::basis_type;
    const T one {B {1}};
    const T big {B {200}};
    sink(saturating_shl(one, big)); sink(saturating_shr(one, big));
    sink(overflowing_shl(one, big)); sink(overflowing_shr(one, big));
    sink(checked_shl(one, big)); sink(checked_shr(one, big));
    sink(bsn::shl<P::saturate>(one, big)); sink(bsn::shr<P::saturate>(one, big));
    sink(bsn::shl<P::overflow_tuple>(one, big)); sink(bsn::shr<P::checked>(one, big));
}

template <typename T>
void signed_only()
{
    using B = typename T::basis_type;
    const T mn {std::numeric_limits<B>::min()};
    const T m1 {B {-1}};
    sink(saturating_div(mn, m1)); sink(saturating_mod(mn, m1));
    sink(overflowing_div(mn, m1)); sink(overflowing_mod(mn, m1));
    sink(checked_div(mn, m1)); sink(checked_mod(mn, m1));
    sink(bsn::div<P::saturate>(mn, m1)); sink(bsn::mod<P::saturate>(mn, m1));
    sink(bsn::div<P::overflow_tuple>(mn, m1)); sink(bsn::mod<P::checked>(mn, m1));
}

// sat types: every operator except / and % by zero
template <typename T>
void sat_ops()
{
    using B = typename T::basis_type;
    const T mx {std::numeric_limits<B>::max()};
    const T mn {std::numeric_limits<B>::min()};
    const T one {B {1}};
    const T two {B {2}};
    sink(mx + one); sink(mn - one); sink(mx * two);
    auto a {mx}; ++a; sink(a);
    auto b {mn}; --b; sink(b);
    auto c {mx}; c += one; sink(c);
    auto d {mn}; d -= one; sink(d);
    auto e {mx}; e *= two; sink(e);
    auto f {mx}; sink(f++);
    auto g {mn}; sink(g--);
}

template <typename T>
void sat_unsigned_ops()
{
    using B = typename T::basis_type;
    const T one {B {1}};
    const T big {B {200}};
    sink(one << big); sink(one >> big);
    auto a {one}; a <<= big; sink(a);
    auto b {one}; b >>= big; sink(b);
}

template <typename T>
void sat_signed_ops()
{
    using B = typename T::basis_type;
    const T mn {std::numeric_limits<B>::min()};
    const T m1 {B {-1}};
    sink(-mn); sink(mn / m1); sink(mn % m1);
    auto a {mn}; a /= m1; sink(a);
    auto b {mn}; b %= m1; sink(b);
}

// handler types: every operator (signed / and % by zero are L04-F1-03 and left out)
template <typename T>
void handler_ops(const bool is_signed)
{
    using B = typename T::basis_type;
    const T mx {std::numeric_limits<B>::max()};
    const T mn {std::numeric_limits<B>::min()};
    const T one {B {1}};
    const T two {B {2}};
    const T zero {B {0}};
    sink(mx + one); sink(mn - one); sink(mx * two);
    auto a {mx}; ++a; sink(a);
    auto b {mn}; --b; sink(b);
    auto c {mx}; c += one; sink(c);
    if (!is_signed)
    {
        sink(one / zero); sink(one % zero);
        auto d {one}; d /= zero; sink(d);
    }
}

template <typename T>
void handler_unsigned_ops()
{
    using B = typename T::basis_type;
    const T one {B {1}};
    const T big {B {200}};
    sink(one << big); sink(one >> big);
}

template <typename T>
void handler_signed_ops()
{
    using B = typename T::basis_type;
    const T mn {std::numeric_limits<B>::min()};
    const T m1 {B {-1}};
    sink(-mn); sink(mn / m1); sink(mn % m1);
}

template <typename F>
void float_ops()
{
    using B = typename F::basis_type;
    const F mx {std::numeric_limits<B>::max()};
    const F one {B {1}};
    const F zero {B {0}};
    sink(overflowing_add(mx, mx)); sink(overflowing_mul(mx, mx)); sink(overflowing_div(one, zero)); sink(overflowing_sub(mx, mx));
}

template <typename F>
void sat_float_ops()
{
    using B = typename F::basis_type;
    const F mx {std::numeric_limits<B>::max()};
    const F one {B {1}};
    const F zero {B {0}};
    sink(mx + mx); sink(mx * mx); sink(one / zero); sink(zero / zero);
}

// SIMD: value-promising forms with constant lanes
template <typename T>
void simd_common()
{
    using B = typename T::basis_type;
    using V = simd::vec<T, 4>;
    const V mx {T {std::numeric_limits<B>::max()}};
    const V mn {T {std::numeric_limits<B>::min()}};
    const V one {T {B {1}}};
    const V two {T {B {2}}};
    const V zero {T {B {0}}};
    sink(simd::saturating_add(mx, one)); sink(simd::saturating_sub(mn, one)); sink(simd::saturating_mul(mx, two));
    sink(simd::overflowing_add(mx, one)); sink(simd::overflowing_sub(mn, one)); sink(simd::overflowing_mul(mx, two));
    sink(simd::checked_add(mx, one)); sink(simd::checked_sub(mn, one)); sink(simd::checked_mul(mx, two));
    sink(simd::checked_div(one, zero)); sink(simd::checked_mod(one, zero));
    sink(simd::add<P::saturate>(mx, one)); sink(simd::mul<P::overflow_tuple>(mx, two)); sink(simd::div<P::checked>(one, zero));
}

template <typename T>
void simd_sat_ops()
{
    using B = typename T::basis_type;
    using V = simd::vec<T, 4>;
    const V mx {T {std::numeric_limits<B>::max()}};
    const V mn {T {std::numeric_limits<B>::min()}};
    const V one {T {B {1}}};
    const V two {T {B {2}}};
    sink(mx + one); sink(mn - one); sink(mx * two);
    auto a {mx}; ++a; sink(a);
    auto b {mn}; --b; sink(b);
}

template <typename T>
void simd_handler_ops(const bool is_signed)
{
    using B = typename T::basis_type;
    using V = simd::vec<T, 4>;
    const V mx {T {std::numeric_limits<B>::max()}};
    const V mn {T {std::numeric_limits<B>::min()}};
    const V one {T {B {1}}};
    const V two {T {B {2}}};
    const V zero {T {B {0}}};
    sink(mx + one); sink(mn - one); sink(mx * two);
    auto a {mx}; ++a; sink(a);
    if (!is_signed)
    {
        sink(one / zero); sink(one % zero);
    }
}

int main()
{
    #define ALLU(F) F<u8>(); F<u16>(); F<u32>(); F<u64>(); F<u128>();
    #define ALLS(F) F<i8>(); F<i16>(); F<i32>(); F<i64>(); F<i128>();
    #define ALLSATU(F) F<sat_u8>(); F<sat_u16>(); F<sat_u32>(); F<sat_u64>(); F<sat_u128>();
    #define ALLSATS(F) F<sat_i8>(); F<sat_i16>(); F<sat_i32>(); F<sat_i64>(); F<sat_i128>();
    #if !defined(SN_PART) || SN_PART == 1
    ALLU(common) ALLS(common) ALLSATU(common) ALLSATS(common)
    common<strict_u32>(); common<strict_i64>(); common<basic_u16<fb_handler>>(); common<basic_i32<fb_handler>>();
    ALLU(unsigned_only) ALLSATU(unsigned_only) unsigned_only<strict_u8>(); unsigned_only<basic_u64<fb_handler>>();
    ALLS(signed_only) ALLSATS(signed_only) signed_only<strict_i8>(); signed_only<basic_i64<fb_handler>>();
    #endif
    #if !defined(SN_PART) || SN_PART == 2
    ALLSATU(sat_ops) ALLSATS(sat_ops) ALLSATU(sat_unsigned_ops) ALLSATS(sat_signed_ops)
    #endif
    #if !defined(SN_PART) || SN_PART == 3
    handler_ops<basic_u8<fb_handler>>(false); handler_ops<basic_u16<fb_handler>>(false); handler_ops<basic_u32<fb_handler>>(false);
    handler_ops<basic_u64<fb_handler>>(false); handler_ops<basic_u128<fb_handler>>(false);
    handler_ops<basic_i8<fb_handler>>(true); handler_ops<basic_i16<fb_handler>>(true); handler_ops<basic_i32<fb_handler>>(true);
    handler_ops<basic_i64<fb_handler>>(true); handler_ops<basic_i128<fb_handler>>(true);
    handler_unsigned_ops<basic_u8<fb_handler>>(); handler_unsigned_ops<basic_u32<fb_handler>>(); handler_unsigned_ops<basic_u128<fb_handler>>();
    handler_signed_ops<basic_i8<fb_handler>>(); handler_signed_ops<basic_i32<fb_handler>>(); handler_signed_ops<basic_i128<fb_handler>>();
    #endif
    #if !defined(SN_PART) || SN_PART == 4
    float_ops<f32>(); float_ops<f64>(); float_ops<sat_f32>(); float_ops<sat_f64>();
    sat_float_ops<sat_f32>(); sat_float_ops<sat_f64>(); sat_float_ops<basic_f32<fb_handler>>(); sat_float_ops<basic_f64<fb_handler>>();
    #endif
    #if !defined(SN_PART) || SN_PART == 5
    simd_common<u8>(); simd_common<u16>(); simd_common<u32>(); simd_common<u64>();
    simd_common<i8>(); simd_common<i16>(); simd_common<i32>(); simd_common<i64>();
    simd_common<sat_u8>(); simd_common<sat_i32>(); simd_common<basic_u32<fb_handler>>();
    simd_sat_ops<sat_u8>(); simd_sat_ops<sat_u16>(); simd_sat_ops<sat_u32>(); simd_sat_ops<sat_u64>();
    simd_sat_ops<sat_i8>(); simd_sat_ops<sat_i16>(); simd_sat_ops<sat_i32>(); simd_sat_ops<sat_i64>();
    simd_handler_ops<basic_u8<fb_handler>>(false); simd_handler_ops<basic_u32<fb_handler>>(false); simd_handler_ops<basic_u64<fb_handler>>(false);
    simd_handler_ops<basic_i8<fb_handler>>(true); simd_handler_ops<basic_i32<fb_handler>>(true); simd_handler_ops<basic_i64<fb_handler>>(true);
    #endif
    std::printf("built and ran, acc %llu\n", acc);
    return 0;
}
