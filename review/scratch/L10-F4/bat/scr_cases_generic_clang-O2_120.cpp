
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
    auto la {[]() -> u8 { return 1; }}; (void)la();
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
    auto la {[&]() -> u8 { return b; }}; (void)la();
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
    auto la {[&]() -> int { return a; }}; (void)la();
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
    auto la {[]() -> u8 { return {1}; }}; (void)la();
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
    auto la {[](u8 v) { return v; }}; (void)la(1);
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
    auto la {[](u16 v) { return v; }}; (void)la(a);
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
    auto la {[](int v) { return v; }}; (void)la(a);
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
    auto la {[](double v) { return v; }}; (void)la(f);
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
    auto la {[](f64 v) { return v; }}; (void)la(f);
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
    auto la {[](f32 v) { return v; }}; (void)la(1.0F);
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
    auto la {[](u8 v) { return v; }}; (void)la({});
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
    auto la {[](u8 v) { return v; }}; (void)la({1});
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
    auto la {[](bu10 v) { return v; }}; (void)la(a);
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
    auto la {[](u8 v) { return v; }}; (void)la(x);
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
    auto la {[](bu20 v) { return v; }}; (void)la(x);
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
    u8 a3 = b;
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
    u16 b3 = a;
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
    u8 a3 {b};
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
    u8 a3 {s};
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
    u8 a3 {c};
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
    bu10 x3 = a;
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
    u8 a3 = x;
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
    bu20 y3 = x;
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
    bu10 x3 = 1;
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
    bu10 x3 = {1};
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
    bu10 x3 {};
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
    std::uint8_t raw = x;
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
    bf1 w3 = 0.5F;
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
    bf1 w3 = f;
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
    f32 f3 = w;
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
    float raw = w;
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
    float raw = f;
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
    double raw = f;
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
    f32 f3 = g;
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
    f64 g3 = f;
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
    f64 g3 {f};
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
    i32 d3 {f};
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
    f32 f3 {d};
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
    (void)static_cast<f64>(f);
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
    (void)static_cast<f32>(d);
}
