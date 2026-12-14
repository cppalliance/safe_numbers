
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
    auto a {bi5{std::int8_t{1}}};
    (void)remove_trailing_zeros(a);
}
void test_1()
{
    auto a {bi5{std::int8_t{1}}};
    (void)rotl(a, 1);
}
void test_2()
{
    auto a {bi5{std::int8_t{1}}};
    (void)rotr(a, 1);
}
void test_3()
{
    auto a {u8{std::uint8_t{1}}};
    (void)(-a);
}
void test_4()
{
    auto a {u8{std::uint8_t{1}}};
    (void)(-std::ref(a));
}
void test_5()
{
    auto a {u8{std::uint8_t{1}}};
    (void)std::negate<>{}(a);
}
void test_6()
{
    auto a {u8{std::uint8_t{1}}};
    (void)(+a);
}
void test_7()
{
    auto a {u16{std::uint16_t{1}}};
    (void)(-a);
}
void test_8()
{
    auto a {u16{std::uint16_t{1}}};
    (void)(-std::ref(a));
}
void test_9()
{
    auto a {u16{std::uint16_t{1}}};
    (void)std::negate<>{}(a);
}
void test_10()
{
    auto a {u16{std::uint16_t{1}}};
    (void)(+a);
}
void test_11()
{
    auto a {u32{1U}};
    (void)(-a);
}
void test_12()
{
    auto a {u32{1U}};
    (void)(-std::ref(a));
}
void test_13()
{
    auto a {u32{1U}};
    (void)std::negate<>{}(a);
}
void test_14()
{
    auto a {u32{1U}};
    (void)(+a);
}
void test_15()
{
    auto a {u64{std::uint64_t{1}}};
    (void)(-a);
}
void test_16()
{
    auto a {u64{std::uint64_t{1}}};
    (void)(-std::ref(a));
}
void test_17()
{
    auto a {u64{std::uint64_t{1}}};
    (void)std::negate<>{}(a);
}
void test_18()
{
    auto a {u64{std::uint64_t{1}}};
    (void)(+a);
}
void test_19()
{
    auto a {u128{boost::int128::uint128{1U}}};
    (void)(-a);
}
void test_20()
{
    auto a {u128{boost::int128::uint128{1U}}};
    (void)(-std::ref(a));
}
void test_21()
{
    auto a {u128{boost::int128::uint128{1U}}};
    (void)std::negate<>{}(a);
}
void test_22()
{
    auto a {u128{boost::int128::uint128{1U}}};
    (void)(+a);
}
void test_23()
{
    auto a {sat_u8{std::uint8_t{1}}};
    (void)(-a);
}
void test_24()
{
    auto a {sat_u8{std::uint8_t{1}}};
    (void)(-std::ref(a));
}
void test_25()
{
    auto a {sat_u8{std::uint8_t{1}}};
    (void)std::negate<>{}(a);
}
void test_26()
{
    auto a {sat_u8{std::uint8_t{1}}};
    (void)(+a);
}
void test_27()
{
    auto a {strict_u8{std::uint8_t{1}}};
    (void)(-a);
}
void test_28()
{
    auto a {strict_u8{std::uint8_t{1}}};
    (void)(-std::ref(a));
}
void test_29()
{
    auto a {strict_u8{std::uint8_t{1}}};
    (void)std::negate<>{}(a);
}
void test_30()
{
    auto a {strict_u8{std::uint8_t{1}}};
    (void)(+a);
}
void test_31()
{
    auto a {hu8{std::uint8_t{1}}};
    (void)(-a);
}
void test_32()
{
    auto a {hu8{std::uint8_t{1}}};
    (void)(-std::ref(a));
}
void test_33()
{
    auto a {hu8{std::uint8_t{1}}};
    (void)std::negate<>{}(a);
}
void test_34()
{
    auto a {hu8{std::uint8_t{1}}};
    (void)(+a);
}
void test_35()
{
    auto a {bu10{std::uint8_t{1}}};
    (void)(-a);
}
void test_36()
{
    auto a {bu10{std::uint8_t{1}}};
    (void)(-std::ref(a));
}
void test_37()
{
    auto a {bu10{std::uint8_t{1}}};
    (void)std::negate<>{}(a);
}
void test_38()
{
    auto a {bu10{std::uint8_t{1}}};
    (void)(+a);
}
void test_39()
{
    auto a {i8{std::int8_t{1}}};
    (void)(-a);
}
void test_40()
{
    auto a {i8{std::int8_t{1}}};
    (void)(+a);
}
void test_41()
{
    auto a {i32{1}};
    (void)(-a);
}
void test_42()
{
    auto a {i32{1}};
    (void)(+a);
}
void test_43()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)(-a);
}
void test_44()
{
    auto a {i128{boost::int128::int128{1}}};
    (void)(+a);
}
void test_45()
{
    auto a {sat_i32{1}};
    (void)(-a);
}
void test_46()
{
    auto a {sat_i32{1}};
    (void)(+a);
}
void test_47()
{
    auto a {hi32{1}};
    (void)(-a);
}
void test_48()
{
    auto a {hi32{1}};
    (void)(+a);
}
void test_49()
{
    auto a {bi5{std::int8_t{1}}};
    (void)(-a);
}
void test_50()
{
    auto a {bi5{std::int8_t{1}}};
    (void)(+a);
}
void test_51()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)saturating_add(l, r);
}
void test_52()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)saturating_sub(l, r);
}
void test_53()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)saturating_mul(l, r);
}
void test_54()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)saturating_div(l, r);
}
void test_55()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)saturating_mod(l, r);
}
void test_56()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)overflowing_add(l, r);
}
void test_57()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)overflowing_mul(l, r);
}
void test_58()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)overflowing_div(l, r);
}
void test_59()
{
    auto l {u8{std::uint8_t{1}}};
    auto r {u16{std::uint16_t{1}}};
    (void)checked_add(l, r);
}
