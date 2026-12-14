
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
    std::optional<u8> o {a}; (void)o.value_or(1);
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
    std::optional<u8> o {a}; std::optional<u16> p {o};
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
    std::pair<u8, u8> p {a, a}; std::pair<u16, u16> r {b, b}; (void)(p == r);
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
    std::pair<u8, u8> p {a, a}; std::pair<u16, u16> r {b, b}; (void)(p < r);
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
    std::pair<u8, u8> p {a, a}; std::pair<u16, u16> r = p;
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
    std::pair<u8, u8> p = {1, 2};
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
    std::pair<u8, u8> p {a, a}; p = std::pair<int, int>{1, 2};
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
    std::tuple<u8> p {a}; std::tuple<u16> r {b}; (void)(p == r);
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
    std::tuple<u8> p {a}; std::tuple<int> r {1}; (void)(p == r);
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
    std::tuple<u8, u8> p = {1, 2};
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
    std::variant<u8, u16> v {a}; v = 1;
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
    std::variant<u8> v = 1;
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
    va.push_back(1);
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
    va.insert(va.begin(), 1);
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
    va.assign(3, 1);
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
    std::vector<u8> v {1, 2};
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
    std::vector<u8> v(3, 1);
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
    std::vector<int> vi {1, 2}; std::vector<u8> v(vi.begin(), vi.end());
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
    std::vector<u16> v(va.begin(), va.end());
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
    std::copy(va.begin(), va.end(), vb.begin());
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
    std::vector<int> vi {1, 2}; std::copy(vi.begin(), vi.end(), va.begin());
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
    std::vector<int> vi {1, 2}; std::copy(va.begin(), va.end(), vi.begin());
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
    std::array<u8, 2> v {1, 2};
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
    std::map<u8, int> m; m[1] = 2;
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
    std::map<u8, int> m; (void)m.find(1);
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
    std::map<u8, int, std::less<>> m; (void)m.find(1);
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
    std::map<u8, int, std::less<>> m; (void)m.find(b);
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
    std::set<u8> m; m.insert(1);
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
    std::set<u8> m; (void)m.count(std::uint8_t{1});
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
    std::unordered_set<u8> m; (void)m.count(1);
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
    std::swap(a, b);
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
    std::swap(a, s);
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
    (void)std::exchange(a, 1);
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
    std::atomic<u8> at {a}; at = 1;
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
    std::atomic<u8> at {a}; at.store(1);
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
    std::function<u8(u8)> fu {[](u8) { return 1; }};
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
    std::function<int(u8)> fu {[](u8 v) { return v; }};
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
    std::function<u8(u8)> fu {[](u8 v) { return v; }}; (void)fu(1);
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
    std::function<u16(u8)> fu {[](u8 v) { return v; }};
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
    std::function<u8()> fu {[]() { return 1; }};
}
