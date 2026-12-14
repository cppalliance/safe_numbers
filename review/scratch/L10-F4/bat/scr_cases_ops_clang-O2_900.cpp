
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
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)saturating_mod(l, r);
}
void test_1()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)overflowing_add(l, r);
}
void test_2()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)overflowing_mul(l, r);
}
void test_3()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)overflowing_div(l, r);
}
void test_4()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)checked_add(l, r);
}
void test_5()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)checked_sub(l, r);
}
void test_6()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)checked_div(l, r);
}
void test_7()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)checked_mod(l, r);
}
void test_8()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)strict_add(l, r);
}
void test_9()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)strict_mul(l, r);
}
void test_10()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)widening_add(l, r);
}
void test_11()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)widening_mul(l, r);
}
void test_12()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)add<overflow_policy::throw_exception>(l, r);
}
void test_13()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)add<overflow_policy::saturate>(l, r);
}
void test_14()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)sub<overflow_policy::checked>(l, r);
}
void test_15()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)mul<overflow_policy::overflow_tuple>(l, r);
}
void test_16()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)div<overflow_policy::strict>(l, r);
}
void test_17()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)mod<overflow_policy::saturate>(l, r);
}
void test_18()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)add<overflow_policy::widen>(l, r);
}
void test_19()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)saturating_shl(l, r);
}
void test_20()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)overflowing_shr(l, r);
}
void test_21()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)checked_shl(l, r);
}
void test_22()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)strict_shr(l, r);
}
void test_23()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)shl<overflow_policy::throw_exception>(l, r);
}
void test_24()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)shr<overflow_policy::saturate>(l, r);
}
void test_25()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)gcd(l, r);
}
void test_26()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)lcm(l, r);
}
void test_27()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)midpoint(l, r);
}
void test_28()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)abs_diff(l, r);
}
void test_29()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)div_ceil(l, r);
}
void test_30()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)next_multiple_of(l, r);
}
void test_31()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)ipow(l, r);
}
void test_32()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {u8{std::uint8_t{1}}};
    (void)ilog(l, r);
}
void test_33()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)saturating_add(l, r);
}
void test_34()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)saturating_sub(l, r);
}
void test_35()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)saturating_mul(l, r);
}
void test_36()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)saturating_div(l, r);
}
void test_37()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)saturating_mod(l, r);
}
void test_38()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)overflowing_add(l, r);
}
void test_39()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)overflowing_mul(l, r);
}
void test_40()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)overflowing_div(l, r);
}
void test_41()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)checked_add(l, r);
}
void test_42()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)checked_sub(l, r);
}
void test_43()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)checked_div(l, r);
}
void test_44()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)checked_mod(l, r);
}
void test_45()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)strict_add(l, r);
}
void test_46()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)strict_mul(l, r);
}
void test_47()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)widening_add(l, r);
}
void test_48()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)widening_mul(l, r);
}
void test_49()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)add<overflow_policy::throw_exception>(l, r);
}
void test_50()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)add<overflow_policy::saturate>(l, r);
}
void test_51()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)sub<overflow_policy::checked>(l, r);
}
void test_52()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)mul<overflow_policy::overflow_tuple>(l, r);
}
void test_53()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)div<overflow_policy::strict>(l, r);
}
void test_54()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)mod<overflow_policy::saturate>(l, r);
}
void test_55()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)add<overflow_policy::widen>(l, r);
}
void test_56()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)saturating_shl(l, r);
}
void test_57()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)overflowing_shr(l, r);
}
void test_58()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)checked_shl(l, r);
}
void test_59()
{
    auto l {sat_u8{std::uint8_t{1}}};
    auto r {hu8{std::uint8_t{1}}};
    (void)strict_shr(l, r);
}
