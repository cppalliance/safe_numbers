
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
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    std::ostringstream os; os << v;
}
void test_1()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    std::istringstream is {"1"}; is >> v;
}
void test_2()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    std::wostringstream os; os << v;
}
void test_3()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    std::wistringstream is {L"1"}; is >> v;
}
void test_4()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)std::format("{}", v);
}
void test_5()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)std::format("{:>8}", v);
}
void test_6()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)std::hash<T>{}(v); std::unordered_set<T> s; s.insert(v);
}
void test_7()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    static_assert(std::numeric_limits<T>::is_specialized); (void)std::numeric_limits<T>::max(); (void)std::numeric_limits<T>::lowest();
}
void test_8()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    char buf[200] {}; (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v); (void)boost::charconv::to_chars(buf, buf + sizeof(buf), v, 16);
}
void test_9()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    const char buf[] {"1"}; (void)boost::charconv::from_chars(buf, buf + 1, v); (void)boost::charconv::from_chars(buf, buf + 1, v, 16);
}
void test_10()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)std::format("{:x}", v);
}
void test_11()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    std::mt19937 rng {1}; boost::random::uniform_int_distribution<T> d; (void)d(rng);
}
void test_12()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)abs_diff(v, v);
}
void test_13()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)div_ceil(v, v);
}
void test_14()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)next_multiple_of(v, v);
}
void test_15()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)gcd(v, v);
}
void test_16()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)lcm(v, v);
}
void test_17()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)midpoint(v, v);
}
void test_18()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)saturating_add(v, v);
}
void test_19()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)overflowing_sub(v, v);
}
void test_20()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)checked_mul(v, v);
}
void test_21()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)strict_div(v, v);
}
void test_22()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)saturating_mod(v, v);
}
void test_23()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)add<overflow_policy::throw_exception>(v, v);
}
void test_24()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)sub<overflow_policy::saturate>(v, v);
}
void test_25()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)mul<overflow_policy::checked>(v, v);
}
void test_26()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)div<overflow_policy::overflow_tuple>(v, v);
}
void test_27()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)mod<overflow_policy::strict>(v, v);
}
void test_28()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)byteswap(v);
}
void test_29()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)bitswap(v);
}
void test_30()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)to_be(v);
}
void test_31()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)from_be(v);
}
void test_32()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)to_le(v);
}
void test_33()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)from_le(v);
}
void test_34()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)to_be_bytes(v);
}
void test_35()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)to_le_bytes(v);
}
void test_36()
{
    auto v {sat_i128{boost::int128::int128{1}}};
    using T = decltype(v);
    (void)to_ne_bytes(v);
}
