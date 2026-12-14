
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
    auto l {i128{boost::int128::int128{1}}};
    auto r {i128{boost::int128::int128{1}}};
    (void)strict_shl(l, r);
}
void test_1()
{
    auto l {i128{boost::int128::int128{1}}};
    auto r {i128{boost::int128::int128{1}}};
    (void)strict_shr(l, r);
}
void test_2()
{
    auto l {i128{boost::int128::int128{1}}};
    auto r {i128{boost::int128::int128{1}}};
    (void)shl<overflow_policy::throw_exception>(l, r);
}
void test_3()
{
    auto l {i128{boost::int128::int128{1}}};
    auto r {i128{boost::int128::int128{1}}};
    (void)shr<overflow_policy::throw_exception>(l, r);
}
void test_4()
{
    auto l {i128{boost::int128::int128{1}}};
    auto r {i128{boost::int128::int128{1}}};
    (void)shl<overflow_policy::saturate>(l, r);
}
void test_5()
{
    auto l {i128{boost::int128::int128{1}}};
    auto r {i128{boost::int128::int128{1}}};
    (void)shr<overflow_policy::checked>(l, r);
}
void test_6()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)has_single_bit(a);
}
void test_7()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)bit_ceil(a);
}
void test_8()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)bit_floor(a);
}
void test_9()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)bit_width(a);
}
void test_10()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)countl_zero(a);
}
void test_11()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)countl_one(a);
}
void test_12()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)countr_zero(a);
}
void test_13()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)countr_one(a);
}
void test_14()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)popcount(a);
}
void test_15()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)isqrt(a);
}
void test_16()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)ilog2(a);
}
void test_17()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)ilog10(a);
}
void test_18()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)is_power_2(a);
}
void test_19()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)is_power_10(a);
}
void test_20()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)remove_trailing_zeros(a);
}
void test_21()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)rotl(a, 1);
}
void test_22()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)rotr(a, 1);
}
void test_23()
{
    auto a {sat_i32{1}};
    (void)(~a);
}
void test_24()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)(l & r);
}
void test_25()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)(l | r);
}
void test_26()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)(l ^ r);
}
void test_27()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)(l << r);
}
void test_28()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)(l >> r);
}
void test_29()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    l &= r;
}
void test_30()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    l |= r;
}
void test_31()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    l ^= r;
}
void test_32()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    l <<= r;
}
void test_33()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    l >>= r;
}
void test_34()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)saturating_shl(l, r);
}
void test_35()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)saturating_shr(l, r);
}
void test_36()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)overflowing_shl(l, r);
}
void test_37()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)overflowing_shr(l, r);
}
void test_38()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)checked_shl(l, r);
}
void test_39()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)checked_shr(l, r);
}
void test_40()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)strict_shl(l, r);
}
void test_41()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)strict_shr(l, r);
}
void test_42()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)shl<overflow_policy::throw_exception>(l, r);
}
void test_43()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)shr<overflow_policy::throw_exception>(l, r);
}
void test_44()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)shl<overflow_policy::saturate>(l, r);
}
void test_45()
{
    auto l {sat_i32{1}};
    auto r {sat_i32{1}};
    (void)shr<overflow_policy::checked>(l, r);
}
void test_46()
{
    auto a {sat_i32{1}};
    (void)has_single_bit(a);
}
void test_47()
{
    auto a {sat_i32{1}};
    (void)bit_ceil(a);
}
void test_48()
{
    auto a {sat_i32{1}};
    (void)bit_floor(a);
}
void test_49()
{
    auto a {sat_i32{1}};
    (void)bit_width(a);
}
void test_50()
{
    auto a {sat_i32{1}};
    (void)countl_zero(a);
}
void test_51()
{
    auto a {sat_i32{1}};
    (void)countl_one(a);
}
void test_52()
{
    auto a {sat_i32{1}};
    (void)countr_zero(a);
}
void test_53()
{
    auto a {sat_i32{1}};
    (void)countr_one(a);
}
void test_54()
{
    auto a {sat_i32{1}};
    (void)popcount(a);
}
void test_55()
{
    auto a {sat_i32{1}};
    (void)isqrt(a);
}
void test_56()
{
    auto a {sat_i32{1}};
    (void)ilog2(a);
}
void test_57()
{
    auto a {sat_i32{1}};
    (void)ilog10(a);
}
void test_58()
{
    auto a {sat_i32{1}};
    (void)is_power_2(a);
}
void test_59()
{
    auto a {sat_i32{1}};
    (void)is_power_10(a);
}
