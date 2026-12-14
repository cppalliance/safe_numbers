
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
    ++z; z++; --z; z--;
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
    (void)(std::ref(w) + std::ref(w2));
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
    (void)(std::cref(w) * w2);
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
    (void)(w == std::ref(w2));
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
    (void)(std::ref(w) < std::cref(w2));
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
    (void)(std::ref(w) <=> std::ref(w2));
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
    (void)std::min(w, w2); (void)std::max(w, w2); (void)std::clamp(w, w, w2); (void)std::minmax(w, w2);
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
    std::swap(w, w2); (void)std::exchange(w, w2);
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
    std::vector<bf1> v {w, w2}; std::sort(v.begin(), v.end()); std::ranges::sort(v); std::sort(v.begin(), v.end(), std::greater<>{}); (void)std::ranges::max_element(v); (void)std::ranges::min(v);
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
    std::vector<bf1> v {w, w2}; (void)std::find(v.begin(), v.end(), w); (void)std::ranges::find(v, w); (void)std::count(v.begin(), v.end(), w); (void)std::binary_search(v.begin(), v.end(), w); (void)std::ranges::lower_bound(v, w);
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
    std::vector<bf1> v {w, w2}; (void)std::accumulate(v.begin(), v.end(), w); (void)std::reduce(v.begin(), v.end(), w); (void)std::inner_product(v.begin(), v.end(), v.begin(), w);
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
    std::vector<bf1> v {w, w2}; std::vector<bf1> o {w, w2}; std::partial_sum(v.begin(), v.end(), o.begin()); std::adjacent_difference(v.begin(), v.end(), o.begin());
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
    std::set<bf1> st {w, w2}; std::map<bf1, int> m; m[w] = 1; (void)m.find(w2); (void)st.count(w);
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
    std::unordered_set<bf1> st {w, w2}; std::unordered_map<bf1, int> m; m[w] = 1; (void)st.count(w2); (void)std::hash<bf1>{}(w);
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
    std::optional<bf1> o {w}; (void)(o == w2); (void)(o < std::optional<bf1>{w2}); (void)o.value_or(w2); std::variant<bf1, int> va2 {w}; std::pair<bf1, bf1> p {w, w2}; (void)(p == p); (void)(p < p); std::tuple<bf1, int> tp {w, 1}; (void)(tp == tp); (void)(tp <=> tp);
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
    std::atomic<bf1> at {w}; at.store(w2); (void)at.load(); (void)at.exchange(w);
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
    std::function<bf1(bf1, bf1)> fu {std::plus<bf1>{}}; (void)fu(w, w2); (void)std::plus<>{}(w, w2); (void)std::less<>{}(w, w2); (void)std::equal_to<bf1>{}(w, w2); (void)std::ranges::less{}(w, w2); (void)std::compare_three_way{}(w, w2);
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
    static_assert(std::copyable<bf1>); static_assert(std::equality_comparable<bf1>); static_assert(std::totally_ordered<bf1>); static_assert(std::three_way_comparable<bf1>); static_assert(std::is_trivially_copyable_v<bf1>); static_assert(std::is_standard_layout_v<bf1>); static_assert(std::is_nothrow_move_constructible_v<bf1>); static_assert(std::is_nothrow_swappable_v<bf1>);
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
    (void)(cond ? w : w2); const auto& r1 {cond ? w : w2}; (void)r1;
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
    w += std::ref(w2);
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
    w -= std::ref(w2);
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
    w *= std::ref(w2);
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
    w /= std::ref(w2);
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
    w = std::ref(w2);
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
    bf1 n1 = std::ref(w); bf1 n2 {std::ref(w2)}; (void)n1; (void)n2;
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
    (void)(std::ref(q) + std::ref(q2));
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
    (void)(std::cref(q) * q2);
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
    (void)(q == std::ref(q2));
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
    (void)(std::ref(q) < std::cref(q2));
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
    (void)(std::ref(q) <=> std::ref(q2));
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
    (void)std::min(q, q2); (void)std::max(q, q2); (void)std::clamp(q, q, q2); (void)std::minmax(q, q2);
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
    std::swap(q, q2); (void)std::exchange(q, q2);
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
    std::vector<u128> v {q, q2}; std::sort(v.begin(), v.end()); std::ranges::sort(v); std::sort(v.begin(), v.end(), std::greater<>{}); (void)std::ranges::max_element(v); (void)std::ranges::min(v);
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
    std::vector<u128> v {q, q2}; (void)std::find(v.begin(), v.end(), q); (void)std::ranges::find(v, q); (void)std::count(v.begin(), v.end(), q); (void)std::binary_search(v.begin(), v.end(), q); (void)std::ranges::lower_bound(v, q);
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
    std::vector<u128> v {q, q2}; (void)std::accumulate(v.begin(), v.end(), q); (void)std::reduce(v.begin(), v.end(), q); (void)std::inner_product(v.begin(), v.end(), v.begin(), q);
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
    std::vector<u128> v {q, q2}; std::vector<u128> o {q, q2}; std::partial_sum(v.begin(), v.end(), o.begin()); std::adjacent_difference(v.begin(), v.end(), o.begin());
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
    std::set<u128> st {q, q2}; std::map<u128, int> m; m[q] = 1; (void)m.find(q2); (void)st.count(q);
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
    std::unordered_set<u128> st {q, q2}; std::unordered_map<u128, int> m; m[q] = 1; (void)st.count(q2); (void)std::hash<u128>{}(q);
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
    std::optional<u128> o {q}; (void)(o == q2); (void)(o < std::optional<u128>{q2}); (void)o.value_or(q2); std::variant<u128, int> va2 {q}; std::pair<u128, u128> p {q, q2}; (void)(p == p); (void)(p < p); std::tuple<u128, int> tp {q, 1}; (void)(tp == tp); (void)(tp <=> tp);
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
    std::atomic<u128> at {q}; at.store(q2); (void)at.load(); (void)at.exchange(q);
}
