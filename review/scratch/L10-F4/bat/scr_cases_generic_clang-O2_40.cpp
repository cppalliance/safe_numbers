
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
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)(cond ? f : 1.0F);
}
void test_1()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::common_type_t<u8, u16> t {};
}
void test_2()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::common_type_t<u8, std::uint8_t> t {};
}
void test_3()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::common_type_t<u8, sat_u8> t {};
}
void test_4()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::common_type_t<f32, f64> t {};
}
void test_5()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::common_type_t<bu10, u8> t {};
}
void test_6()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::plus<>{}(a, b);
}
void test_7()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::plus<u8>{}(a, b);
}
void test_8()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::plus<>{}(a, 1);
}
void test_9()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::plus<u8>{}(a, 1);
}
void test_10()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::less<>{}(a, b);
}
void test_11()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::less<u8>{}(a, b);
}
void test_12()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::equal_to<>{}(a, s);
}
void test_13()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::equal_to<>{}(a, 1);
}
void test_14()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::ranges::less{}(a, b);
}
void test_15()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::ranges::equal_to{}(a, 1);
}
void test_16()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::compare_three_way{}(a, b);
}
void test_17()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::accumulate(va.begin(), va.end(), 0);
}
void test_18()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::accumulate(va.begin(), va.end(), b);
}
void test_19()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::accumulate(va.begin(), va.end(), std::uint8_t{0});
}
void test_20()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::reduce(va.begin(), va.end(), 0);
}
void test_21()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::inner_product(va.begin(), va.end(), vb.begin(), a);
}
void test_22()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::equal(va.begin(), va.end(), vb.begin());
}
void test_23()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::ranges::equal(va, vb);
}
void test_24()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::find(va.begin(), va.end(), 1);
}
void test_25()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::find(va.begin(), va.end(), b);
}
void test_26()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::ranges::find(va, 1);
}
void test_27()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::count(va.begin(), va.end(), std::uint8_t{1});
}
void test_28()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::fill(va.begin(), va.end(), 1);
}
void test_29()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::iota(va.begin(), va.end(), 0);
}
void test_30()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::lower_bound(va.begin(), va.end(), 1);
}
void test_31()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::lower_bound(va.begin(), va.end(), b);
}
void test_32()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::binary_search(va.begin(), va.end(), std::uint8_t{1});
}
void test_33()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    (void)std::lexicographical_compare(va.begin(), va.end(), vb.begin(), vb.end());
}
void test_34()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::optional<u8> o {a}; (void)(o == b);
}
void test_35()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::optional<u8> o {a}; (void)(o == 1);
}
void test_36()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::optional<u8> o {a}; std::optional<u16> p {b}; (void)(o == p);
}
void test_37()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::optional<u8> o {a}; std::optional<sat_u8> p {s}; (void)(o < p);
}
void test_38()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::optional<u8> o {a}; o = 1;
}
void test_39()
{
    u8 a {std::uint8_t{1}};
    u8 a2 {std::uint8_t{2}};
    u16 b {std::uint16_t{1}};
    sat_u8 s {std::uint8_t{1}};
    i8 c {std::int8_t{1}};
    i32 d {1};
    i32 d2 {2};
    f32 f {1.0F};
    f32 f2 {2.0F};
    f64 g {1.0};
    bu10 x {std::uint8_t{1}};
    bu10 x2 {std::uint8_t{2}};
    bu20 y {std::uint8_t{1}};
    bi5 z {std::int8_t{1}};
    bi5 z2 {std::int8_t{2}};
    bf1 w {0.5F};
    bf1 w2 {0.25F};
    u128 q {boost::int128::uint128{1U}};
    u128 q2 {boost::int128::uint128{2U}};
    std::vector<u8> va {a, a2};
    std::vector<u16> vb {b};
    std::vector<i32> vd {d, d2};
    std::vector<f32> vf {f, f2};
    bool cond {true};
    std::optional<u8> o = 1;
}
