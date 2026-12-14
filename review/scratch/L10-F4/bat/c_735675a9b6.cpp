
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

struct stateful { int state; template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct nonconst { template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) noexcept -> T { return value; } };
struct ret_int { template <typename T> constexpr auto on_error(const error_kind, const T, const char*) const noexcept -> int { return 0; } };
struct ret_void { template <typename T> constexpr auto on_error(const error_kind, const T, const char*) const noexcept -> void { } };
struct two_args { template <typename T> constexpr auto on_error(const error_kind, const T value) const noexcept -> T { return value; } };
struct no_member { };
struct only8 { constexpr auto on_error(const error_kind, const std::uint8_t value, const char*) const noexcept -> std::uint8_t { return value; } };
struct only32 { constexpr auto on_error(const error_kind, const std::uint32_t value, const char*) const noexcept -> std::uint32_t { return value; } };
struct thrower { template <typename T> auto on_error(const error_kind, const T, const char*) const -> T { throw 1; } };
struct base_h { template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct derived_h : base_h { };
struct static_h { template <typename T> static constexpr auto on_error(const error_kind, const T value, const char*) noexcept -> T { return value; } };
struct virt_h { virtual ~virt_h() = default; template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct private_h { private: template <typename T> constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; } };
struct ref_h { template <typename T> auto on_error(const error_kind, const T& value, const char*) const noexcept -> const T& { return value; } };

void test()
{
    static_assert(std::is_same_v<decltype(widening_add(u8{}, u8{})), u16>); static_assert(std::is_same_v<decltype(widening_mul(u64{}, u64{})), u128>); static_assert(std::is_same_v<decltype(widening_mul(i32{}, i32{})), i64>);
    static_assert(std::is_same_v<decltype(widening_add(sat_u8{}, sat_u8{})), sat_u16>); static_assert(std::is_same_v<decltype(widening_add(i64{}, i64{})), i128>); static_assert(noexcept(widening_add(u8{}, u8{})));
}

