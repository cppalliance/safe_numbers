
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
    std::optional<bu10> o {x}; (void)(o == x2); (void)(o < std::optional<bu10>{x2}); (void)o.value_or(x2); std::variant<bu10, int> va2 {x}; std::pair<bu10, bu10> p {x, x2}; (void)(p == p); (void)(p < p); std::tuple<bu10, int> tp {x, 1}; (void)(tp == tp); (void)(tp <=> tp);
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
    std::atomic<bu10> at {x}; at.store(x2); (void)at.load(); (void)at.exchange(x);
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
    std::function<bu10(bu10, bu10)> fu {std::plus<bu10>{}}; (void)fu(x, x2); (void)std::plus<>{}(x, x2); (void)std::less<>{}(x, x2); (void)std::equal_to<bu10>{}(x, x2); (void)std::ranges::less{}(x, x2); (void)std::compare_three_way{}(x, x2);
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
    static_assert(std::copyable<bu10>); static_assert(std::equality_comparable<bu10>); static_assert(std::totally_ordered<bu10>); static_assert(std::three_way_comparable<bu10>); static_assert(std::is_trivially_copyable_v<bu10>); static_assert(std::is_standard_layout_v<bu10>); static_assert(std::is_nothrow_move_constructible_v<bu10>); static_assert(std::is_nothrow_swappable_v<bu10>);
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
    (void)(cond ? x : x2); const auto& r1 {cond ? x : x2}; (void)r1;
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
    x += std::ref(x2);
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
    x -= std::ref(x2);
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
    x *= std::ref(x2);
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
    x /= std::ref(x2);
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
    x = std::ref(x2);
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
    bu10 n1 = std::ref(x); bu10 n2 {std::ref(x2)}; (void)n1; (void)n2;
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
    x %= std::ref(x2);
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
    std::vector<bu10> v {x, x2}; std::iota(v.begin(), v.end(), x);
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
    ++x; x++; --x; x--;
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
    (void)(std::ref(z) + std::ref(z2));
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
    (void)(std::cref(z) * z2);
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
    (void)(z == std::ref(z2));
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
    (void)(std::ref(z) < std::cref(z2));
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
    (void)(std::ref(z) <=> std::ref(z2));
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
    (void)std::min(z, z2); (void)std::max(z, z2); (void)std::clamp(z, z, z2); (void)std::minmax(z, z2);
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
    std::swap(z, z2); (void)std::exchange(z, z2);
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
    std::vector<bi5> v {z, z2}; std::sort(v.begin(), v.end()); std::ranges::sort(v); std::sort(v.begin(), v.end(), std::greater<>{}); (void)std::ranges::max_element(v); (void)std::ranges::min(v);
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
    std::vector<bi5> v {z, z2}; (void)std::find(v.begin(), v.end(), z); (void)std::ranges::find(v, z); (void)std::count(v.begin(), v.end(), z); (void)std::binary_search(v.begin(), v.end(), z); (void)std::ranges::lower_bound(v, z);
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
    std::vector<bi5> v {z, z2}; (void)std::accumulate(v.begin(), v.end(), z); (void)std::reduce(v.begin(), v.end(), z); (void)std::inner_product(v.begin(), v.end(), v.begin(), z);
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
    std::vector<bi5> v {z, z2}; std::vector<bi5> o {z, z2}; std::partial_sum(v.begin(), v.end(), o.begin()); std::adjacent_difference(v.begin(), v.end(), o.begin());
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
    std::set<bi5> st {z, z2}; std::map<bi5, int> m; m[z] = 1; (void)m.find(z2); (void)st.count(z);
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
    std::unordered_set<bi5> st {z, z2}; std::unordered_map<bi5, int> m; m[z] = 1; (void)st.count(z2); (void)std::hash<bi5>{}(z);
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
    std::optional<bi5> o {z}; (void)(o == z2); (void)(o < std::optional<bi5>{z2}); (void)o.value_or(z2); std::variant<bi5, int> va2 {z}; std::pair<bi5, bi5> p {z, z2}; (void)(p == p); (void)(p < p); std::tuple<bi5, int> tp {z, 1}; (void)(tp == tp); (void)(tp <=> tp);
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
    std::atomic<bi5> at {z}; at.store(z2); (void)at.load(); (void)at.exchange(z);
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
    std::function<bi5(bi5, bi5)> fu {std::plus<bi5>{}}; (void)fu(z, z2); (void)std::plus<>{}(z, z2); (void)std::less<>{}(z, z2); (void)std::equal_to<bi5>{}(z, z2); (void)std::ranges::less{}(z, z2); (void)std::compare_three_way{}(z, z2);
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
    static_assert(std::copyable<bi5>); static_assert(std::equality_comparable<bi5>); static_assert(std::totally_ordered<bi5>); static_assert(std::three_way_comparable<bi5>); static_assert(std::is_trivially_copyable_v<bi5>); static_assert(std::is_standard_layout_v<bi5>); static_assert(std::is_nothrow_move_constructible_v<bi5>); static_assert(std::is_nothrow_swappable_v<bi5>);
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
    (void)(cond ? z : z2); const auto& r1 {cond ? z : z2}; (void)r1;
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
    z += std::ref(z2);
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
    z -= std::ref(z2);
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
    z *= std::ref(z2);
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
    z /= std::ref(z2);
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
    z = std::ref(z2);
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
    bi5 n1 = std::ref(z); bi5 n2 {std::ref(z2)}; (void)n1; (void)n2;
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
    z %= std::ref(z2);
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
    std::vector<bi5> v {z, z2}; std::iota(v.begin(), v.end(), z);
}
