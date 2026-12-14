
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
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)fmax(l, r);
}
void test_1()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)copysign(l, r);
}
void test_2()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)nextafter(l, r);
}
void test_3()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)isunordered(l, r);
}
void test_4()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)isgreater(l, r);
}
void test_5()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)isgreaterequal(l, r);
}
void test_6()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)isless(l, r);
}
void test_7()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)islessequal(l, r);
}
void test_8()
{
    auto l {f32{1.0F}};
    auto r {f32{1.0F}};
    (void)islessgreater(l, r);
}
