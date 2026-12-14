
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

#include <boost/safe_numbers/random.hpp>
#include <iostream>
#include <sstream>
#include <format>
#include <random>
#include <string>
using b128 = bounded_uint<boost::int128::uint128{0U}, boost::int128::uint128{1U, 0U}>;
using bi128 = bounded_int<boost::int128::int128{-1, 0U}, boost::int128::int128{1, 0U}>;
using hi8 = basic_i8<wh>;

void test_0()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    std::ostringstream os; os << v;
}
void test_1()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    std::istringstream is {"1"}; is >> v;
}
void test_2()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    std::wostringstream os; os << v;
}
void test_3()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    std::wistringstream is {L"1"}; is >> v;
}
void test_4()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    (void)std::format("{}", v);
}
void test_5()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    (void)std::format("{:>8}", v);
}
void test_6()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    (void)std::hash<T>{}(v); std::unordered_set<T> s; s.insert(v);
}
void test_7()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    static_assert(std::numeric_limits<T>::is_specialized); (void)std::numeric_limits<T>::max(); (void)std::numeric_limits<T>::lowest();
}
void test_8()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    char buf[200] {}; (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v); (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v, boost::charconv::chars_format::scientific);
}
void test_9()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    const char buf[] {"1"}; (void)boost::charconv::from_chars(buf, buf + 1, v);
}
void test_10()
{
    auto v {bf1{1.0F}};
    using T = decltype(v);
    (void)std::format("{:.3f}", v);
}
