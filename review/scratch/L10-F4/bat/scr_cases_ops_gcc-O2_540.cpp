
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
    auto a {sat_i32{1}};
    (void)remove_trailing_zeros(a);
}
void test_1()
{
    auto a {sat_i32{1}};
    (void)rotl(a, 1);
}
void test_2()
{
    auto a {sat_i32{1}};
    (void)rotr(a, 1);
}
void test_3()
{
    auto a {strict_i32{1}};
    (void)(~a);
}
void test_4()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)(l & r);
}
void test_5()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)(l | r);
}
void test_6()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)(l ^ r);
}
void test_7()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)(l << r);
}
void test_8()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)(l >> r);
}
void test_9()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    l &= r;
}
void test_10()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    l |= r;
}
void test_11()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    l ^= r;
}
void test_12()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    l <<= r;
}
void test_13()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    l >>= r;
}
void test_14()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)saturating_shl(l, r);
}
void test_15()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)saturating_shr(l, r);
}
void test_16()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)overflowing_shl(l, r);
}
void test_17()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)overflowing_shr(l, r);
}
void test_18()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)checked_shl(l, r);
}
void test_19()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)checked_shr(l, r);
}
void test_20()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)strict_shl(l, r);
}
void test_21()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)strict_shr(l, r);
}
void test_22()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)shl<overflow_policy::throw_exception>(l, r);
}
void test_23()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)shr<overflow_policy::throw_exception>(l, r);
}
void test_24()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)shl<overflow_policy::saturate>(l, r);
}
void test_25()
{
    auto l {strict_i32{1}};
    auto r {strict_i32{1}};
    (void)shr<overflow_policy::checked>(l, r);
}
void test_26()
{
    auto a {strict_i32{1}};
    (void)has_single_bit(a);
}
void test_27()
{
    auto a {strict_i32{1}};
    (void)bit_ceil(a);
}
void test_28()
{
    auto a {strict_i32{1}};
    (void)bit_floor(a);
}
void test_29()
{
    auto a {strict_i32{1}};
    (void)bit_width(a);
}
void test_30()
{
    auto a {strict_i32{1}};
    (void)countl_zero(a);
}
void test_31()
{
    auto a {strict_i32{1}};
    (void)countl_one(a);
}
void test_32()
{
    auto a {strict_i32{1}};
    (void)countr_zero(a);
}
void test_33()
{
    auto a {strict_i32{1}};
    (void)countr_one(a);
}
void test_34()
{
    auto a {strict_i32{1}};
    (void)popcount(a);
}
void test_35()
{
    auto a {strict_i32{1}};
    (void)isqrt(a);
}
void test_36()
{
    auto a {strict_i32{1}};
    (void)ilog2(a);
}
void test_37()
{
    auto a {strict_i32{1}};
    (void)ilog10(a);
}
void test_38()
{
    auto a {strict_i32{1}};
    (void)is_power_2(a);
}
void test_39()
{
    auto a {strict_i32{1}};
    (void)is_power_10(a);
}
void test_40()
{
    auto a {strict_i32{1}};
    (void)remove_trailing_zeros(a);
}
void test_41()
{
    auto a {strict_i32{1}};
    (void)rotl(a, 1);
}
void test_42()
{
    auto a {strict_i32{1}};
    (void)rotr(a, 1);
}
void test_43()
{
    auto a {hi32{1}};
    (void)(~a);
}
void test_44()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)(l & r);
}
void test_45()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)(l | r);
}
void test_46()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)(l ^ r);
}
void test_47()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)(l << r);
}
void test_48()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)(l >> r);
}
void test_49()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    l &= r;
}
void test_50()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    l |= r;
}
void test_51()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    l ^= r;
}
void test_52()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    l <<= r;
}
void test_53()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    l >>= r;
}
void test_54()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)saturating_shl(l, r);
}
void test_55()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)saturating_shr(l, r);
}
void test_56()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)overflowing_shl(l, r);
}
void test_57()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)overflowing_shr(l, r);
}
void test_58()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)checked_shl(l, r);
}
void test_59()
{
    auto l {hi32{1}};
    auto r {hi32{1}};
    (void)checked_shr(l, r);
}
