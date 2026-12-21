// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Unvalidated item U-01: floating, character and _BitInt values, and the classes and
// enumerations that do not convert to exactly one integer type, do not construct a safe integer,
// neither through the new constructors nor through an implicit conversion to the underlying type.
// A braced list does not convert its element either.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <vector>

// _BitInt is an extension before C++23
#if defined(__clang__) && defined(__BITINT_MAXWIDTH__)
#  define TEST_HAS_BITINT
#  if defined(__has_warning)
#    if __has_warning("-Wbit-int-extension")
#      pragma clang diagnostic ignored "-Wbit-int-extension"
#    endif
#  endif
#endif

using namespace boost::safe_numbers;
namespace int128 = boost::int128;

struct wrap_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

enum class scoped_enum : std::uint8_t {};
enum bool_enum : bool { bool_enum_value };
enum char_enum : char { char_enum_value };

struct to_double { operator double() const; };
struct to_int_and_long { operator int() const; operator long() const; };
struct to_int_and_bool { operator int() const; operator bool() const; };
struct explicit_to_int { explicit operator int() const; };
struct to_any_arithmetic { template <typename T> requires std::is_arithmetic_v<T> operator T() const; };
enum byte_enum : std::uint8_t { byte_enum_value };

template <typename... Ts>
struct type_list {};

using rejected_types = type_list<
    char, wchar_t, char8_t, char16_t, char32_t, float, double, long double,
    scoped_enum, bool_enum, char_enum, std::byte,
    std::vector<bool>::reference, std::bitset<8>::reference, std::true_type, std::false_type,
    std::reference_wrapper<bool>, std::reference_wrapper<char>, std::reference_wrapper<float>,
    std::reference_wrapper<double>,
    std::integral_constant<char, 'a'>, std::integral_constant<bool, true>,
    to_double, explicit_to_int,
    int*, std::nullptr_t
    #ifdef TEST_HAS_BITINT
    , _BitInt(8), unsigned _BitInt(8), _BitInt(64), unsigned _BitInt(128)
    #endif
    >;

// The template arguments of a failed assertion name the pair
template <typename Target, typename Argument>
struct expect_rejected
{
    static_assert(!std::is_constructible_v<Target, Argument>);
    static_assert(!std::is_constructible_v<Target, Argument&>);
    static_assert(!std::is_constructible_v<Target, const Argument&>);
    static_assert(!std::is_convertible_v<Argument, Target>);
};

template <typename Target, typename... Arguments>
consteval auto check_target(type_list<Arguments...>) -> bool
{
    static_cast<void>((sizeof(expect_rejected<Target, Arguments>) + ...));
    return true;
}

template <typename... Targets>
consteval auto check_all() -> bool
{
    return (check_target<Targets>(rejected_types{}) && ...);
}

// These construct with parentheses but never from a list nested in the parentheses or braces
using converted_types = type_list<int, unsigned, std::uint8_t, std::int64_t, byte_enum,
                                  std::reference_wrapper<std::uint8_t>, std::reference_wrapper<std::uint32_t>,
                                  std::integral_constant<int, 5>>;

template <typename Target, typename Argument>
concept braced_in_parentheses = requires { Target({std::declval<Argument>()}); };

template <typename Target, typename Argument>
concept braced_twice = requires { Target{{std::declval<Argument>()}}; };

template <typename Target, typename Argument>
struct expect_no_list
{
    static_assert(!braced_in_parentheses<Target, Argument>);
    static_assert(!braced_twice<Target, Argument>);
};

template <typename Target, typename... Arguments>
consteval auto check_lists(type_list<Arguments...>) -> bool
{
    static_cast<void>((sizeof(expect_no_list<Target, Arguments>) + ...));
    return true;
}

template <typename... Targets>
consteval auto check_all_lists() -> bool
{
    return ((check_lists<Targets>(rejected_types{}) && check_lists<Targets>(converted_types{})) && ...);
}

// u8 itself has no conversion to check, so the targets differ from std::uint8_t
static_assert(check_all_lists<u16, u32, u64, i16, i64, sat_i64, basic_u16<wrap_handler>>());
static_assert(!braced_in_parentheses<u8, std::vector<bool>::reference> && !braced_twice<u8, bool_enum>);
static_assert(!braced_in_parentheses<u8, std::reference_wrapper<std::uint32_t>>);

// These have a conversion function to exactly some underlying types, which the run test covers, and
// are rejected by the others
static_assert(check_target<u8>(type_list<to_int_and_long, to_int_and_bool>{}));
static_assert(check_target<u32>(type_list<to_int_and_long, to_int_and_bool>{}));
static_assert(check_target<u64>(type_list<to_int_and_long, to_int_and_bool>{}));
static_assert(check_target<i16>(type_list<to_int_and_long, to_int_and_bool>{}));
static_assert(check_target<u128>(type_list<to_int_and_long, to_int_and_bool, to_any_arithmetic>{}));
static_assert(check_target<i128>(type_list<to_int_and_long, to_int_and_bool, to_any_arithmetic>{}));

static_assert(check_all<u8, u16, u32, u64, u128, i8, i16, i32, i64, i128>());
static_assert(check_all<sat_u8, sat_i64, strict_u32, strict_i128, basic_u16<wrap_handler>, basic_i8<wrap_handler>>());
