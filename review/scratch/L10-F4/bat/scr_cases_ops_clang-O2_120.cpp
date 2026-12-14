
#include <boost/safe_numbers.hpp>
#include <algorithm>
#include <array>
#include <atomic>
#include <compare>
#include <concepts>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <ranges>
#include <set>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
using namespace boost::safe_numbers;
struct wh
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; }
};
struct wh2
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; }
};
using hu8 = basic_u8<wh>;
using h2u8 = basic_u8<wh2>;
using hi32 = basic_i32<wh>;
using hf32 = basic_f32<wh>;
using bu10 = bounded_uint<0U, 10U>;
using bu20 = bounded_uint<0U, 20U>;
using bul10 = bounded_uint<0UL, 10UL>;
using bi5 = bounded_int<-5, 5>;
using bi6 = bounded_int<-5, 6>;
using bf1 = bounded_float<0.0F, 1.0F>;
using bf2 = bounded_float<0.0F, 2.0F>;
using bd1 = bounded_float<0.0, 1.0>;

void test_0()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l *= r;
}
void test_1()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l /= r;
}
void test_2()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l %= r;
}
void test_3()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l &= r;
}
void test_4()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l |= r;
}
void test_5()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l ^= r;
}
void test_6()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l <<= r;
}
void test_7()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    l >>= r;
}
void test_8()
{
    auto a {sat_f32{1.0F}};
    ++a;
}
void test_9()
{
    auto a {sat_f32{1.0F}};
    a++;
}
void test_10()
{
    auto a {sat_f32{1.0F}};
    --a;
}
void test_11()
{
    auto a {sat_f32{1.0F}};
    a--;
}
void test_12()
{
    auto a {sat_f32{1.0F}};
    (void)(+a);
}
void test_13()
{
    auto a {sat_f32{1.0F}};
    (void)(-a);
}
void test_14()
{
    auto a {sat_f32{1.0F}};
    (void)(~a);
}
void test_15()
{
    auto a {sat_f32{1.0F}};
    (void)(!a);
}
void test_16()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)(l % r);
}
void test_17()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)(l & r);
}
void test_18()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)(l | r);
}
void test_19()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)(l ^ r);
}
void test_20()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)(l << r);
}
void test_21()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)(l >> r);
}
void test_22()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)saturating_add(l, r);
}
void test_23()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)saturating_sub(l, r);
}
void test_24()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)saturating_mul(l, r);
}
void test_25()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)saturating_div(l, r);
}
void test_26()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)checked_add(l, r);
}
void test_27()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)checked_sub(l, r);
}
void test_28()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)checked_mul(l, r);
}
void test_29()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)checked_div(l, r);
}
void test_30()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)strict_add(l, r);
}
void test_31()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)strict_sub(l, r);
}
void test_32()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)strict_mul(l, r);
}
void test_33()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)strict_div(l, r);
}
void test_34()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)widening_add(l, r);
}
void test_35()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)widening_mul(l, r);
}
void test_36()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)add<overflow_policy::throw_exception>(l, r);
}
void test_37()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)add<overflow_policy::saturate>(l, r);
}
void test_38()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)add<overflow_policy::checked>(l, r);
}
void test_39()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)add<overflow_policy::overflow_tuple>(l, r);
}
void test_40()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)sub<overflow_policy::saturate>(l, r);
}
void test_41()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)mul<overflow_policy::checked>(l, r);
}
void test_42()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)div<overflow_policy::throw_exception>(l, r);
}
void test_43()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)mod<overflow_policy::throw_exception>(l, r);
}
void test_44()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)overflowing_mod(l, r);
}
void test_45()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)saturating_mod(l, r);
}
void test_46()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)checked_mod(l, r);
}
void test_47()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)gcd(l, r);
}
void test_48()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)lcm(l, r);
}
void test_49()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)midpoint(l, r);
}
void test_50()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)abs_diff(l, r);
}
void test_51()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)div_ceil(l, r);
}
void test_52()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)ipow(l, r);
}
void test_53()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)overflowing_add(l, r);
}
void test_54()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)overflowing_sub(l, r);
}
void test_55()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)overflowing_mul(l, r);
}
void test_56()
{
    auto l {sat_f32{1.0F}};
    auto r {sat_f32{1.0F}};
    (void)overflowing_div(l, r);
}
void test_57()
{
    auto l {sat_f64{1.0}};
    auto r {sat_f64{1.0}};
    l += r;
}
void test_58()
{
    auto l {sat_f64{1.0}};
    auto r {sat_f64{1.0}};
    l -= r;
}
void test_59()
{
    auto l {sat_f64{1.0}};
    auto r {sat_f64{1.0}};
    l *= r;
}
