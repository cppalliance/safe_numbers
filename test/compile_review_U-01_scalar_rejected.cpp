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
#include <boost/safe_numbers/bounded_integers.hpp>
#include <bitset>
#include <concepts>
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

// Several conversions and no one natural type: the class may truncate before the value is checked
struct to_any_integer { template <std::integral T> operator T() const; };
struct to_int_and_wide { operator int() const; operator boost::int128::uint128() const; };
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
    to_double, to_int_and_long, to_int_and_bool, explicit_to_int, to_any_arithmetic, to_any_integer, to_int_and_wide,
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

// The function these call depends on how the object is passed, and for some objects it is narrower
// than what the class gives otherwise, so it may truncate before the value is checked. long long,
// since long is as wide as int on some platforms
struct nonconst_int_const_long { operator int(); operator long long() const; };
struct lref_int_const_long { operator int() &; operator long long() const; };
struct rref_int_clref_long { operator int() &&; operator long long() const&; };
struct short_and_const_llong { operator short(); operator long long() const; };
struct intref_and_long { operator int&(); operator long long() const; };
struct nonconst_int_const_longref { operator int(); operator const long long&() const; };
struct short_and_const_double { operator short(); operator double() const; };
struct unsigned_and_const_int { operator unsigned(); operator int() const; };
struct volatile_result { operator int(); operator const volatile long long&() const; };
enum wide_enum : long long {};
struct int_and_const_enum { operator int(); operator wide_enum() const; };
struct lvalue_int_rvalue_long { operator int() &; operator long long() &&; };
struct base_long { operator long long() const; };
struct derived_int : base_long { operator int(); };
struct base_int { operator int(); };
struct derived_long : base_int { operator long long() const; };

// The natural type is the wider one, or the only one. An explicit function takes no part
struct nonconst_int_explicit_long { operator int(); explicit operator long long() const; };
struct long_and_const_short { operator long long(); operator short() const; };
struct int_and_explicit_bool { operator int() const; explicit operator bool() const; };

template <typename Argument>
consteval auto check_argument() -> bool
{
    static_assert(!std::is_constructible_v<u8, Argument> && !std::is_constructible_v<u32, Argument>);
    static_assert(!std::is_constructible_v<i32, Argument> && !std::is_constructible_v<i64, Argument>);
    static_assert(!std::is_constructible_v<u64, Argument> && !std::is_constructible_v<i16, Argument>);
    static_assert(!std::is_constructible_v<u128, Argument> && !std::is_constructible_v<i128, Argument>);

    return true;
}

template <typename... Arguments>
consteval auto check_arguments() -> bool
{
    return (check_argument<Arguments>() && ...);
}

static_assert(check_arguments<nonconst_int_const_long&, nonconst_int_const_long, lref_int_const_long&,
                              rref_int_clref_long, short_and_const_llong&, short_and_const_llong,
                              intref_and_long&, nonconst_int_const_longref&, short_and_const_double&>());
static_assert(check_arguments<unsigned_and_const_int&, unsigned_and_const_int, const unsigned_and_const_int&,
                              volatile_result&, int_and_const_enum&, lvalue_int_rvalue_long&, derived_int&, derived_long&>());

// Two conversions tie on the const object, so no one type stands for it
struct short_long_unsigned { operator short(); operator long long() const; operator unsigned() const; };
struct int_llong_double { operator int(); operator long long() const; operator double() const; };

template <typename Argument>
consteval auto check_bounded() -> bool
{
    static_assert(!std::is_constructible_v<bounded_uint<0U, 100U>, Argument>);
    static_assert(!std::is_constructible_v<bounded_int<-100, 100>, Argument>);
    static_assert(!std::is_constructible_v<bounded_uint<0ULL, 5'000'000'000ULL>, Argument>);

    return true;
}

static_assert(check_arguments<short_long_unsigned&, short_long_unsigned, int_llong_double&, int_llong_double>());
static_assert(check_bounded<short_long_unsigned&>() && check_bounded<short_long_unsigned>());
static_assert(check_bounded<int_llong_double&>() && check_bounded<int_llong_double>());

// Only a volatile object selects the wider function, and one of the eight forms is volatile
struct int_and_cv_long { operator int() const; operator long long() const volatile; };
struct int_and_volatile_long { operator int(); operator long long() volatile; };

static_assert(check_arguments<int_and_cv_long&, int_and_cv_long, const int_and_cv_long&,
                              int_and_volatile_long&, int_and_volatile_long, const int_and_volatile_long&>());
static_assert(check_bounded<int_and_cv_long&>() && check_bounded<int_and_cv_long>());
static_assert(check_bounded<int_and_volatile_long&>() && check_bounded<int_and_volatile_long>());

// Accepted by design: the one implicit arithmetic conversion truncates by itself. A wider one that
// is explicit, deleted, private, protected, ambiguous through two bases, or to another safe type
// is not an implicit arithmetic conversion. An explicit one to the target type itself is used
struct deleted_wider { operator int(); operator long long() const = delete; };
class private_wider { operator long long() const; public: operator int(); };
class protected_wider { protected: operator long long() const; public: operator int(); };
struct first_wide_base { operator long long() const; };
struct second_wide_base { operator long long() const; };
struct ambiguous_wider : first_wide_base, second_wide_base { operator int(); };
struct wider_safe_type { operator int(); operator i64() const; };

static_assert(std::is_constructible_v<i64, deleted_wider&> && std::is_constructible_v<i64, private_wider&>);
static_assert(std::is_constructible_v<i64, protected_wider&>);
static_assert(std::is_constructible_v<i32, deleted_wider&> && std::is_constructible_v<i32, private_wider&>);
static_assert(std::is_constructible_v<i32, protected_wider&> && std::is_constructible_v<i32, ambiguous_wider&>);
static_assert(std::is_constructible_v<i32, wider_safe_type&> && std::is_constructible_v<u32, wider_safe_type&>);

// A class derived from a library type is one: its own conversion is not used, so only what
// the base allows compiles
struct u8_with_int : u8 { operator int() const; };
struct sat_u8_with_int : sat_u8 { operator int() const; };
struct percent_with_int : bounded_uint<0U, 100U> { operator int() const; };
struct private_u8_with_int : private u8 { operator int() const; };
struct left_u8 : u8 {};
struct right_u8 : u8 {};
struct two_paths_with_int : left_u8, right_u8 { operator int() const; };
struct both_signs_with_int : u8, i8 { operator int() const; };
// Two bases of one template are not seen as a base, so the class is like any other
struct two_widths_with_int : u8, u16 { operator int() const; };

template <typename Argument, typename... Targets>
inline constexpr bool none_from {((!std::is_constructible_v<Targets, Argument> &&
                                   !std::is_constructible_v<Targets, const Argument&>) && ...)};

static_assert(none_from<sat_u8_with_int, u8, u16, i32>);
static_assert(none_from<u8_with_int, sat_u8, bounded_uint<0U, 1'000U>>);
static_assert(none_from<percent_with_int, i32, bounded_int<-100, 100>>);
static_assert(none_from<private_u8_with_int, u8, u16, i32, bounded_uint<0U, 100U>>);
static_assert(none_from<two_paths_with_int, u8, u16, i32, bounded_uint<0U, 100U>>);
static_assert(none_from<both_signs_with_int, u32, i32>);
static_assert(std::is_constructible_v<u32, two_widths_with_int>);

// Where only the wider function is callable, it is the natural type
static_assert(std::is_constructible_v<i64, const nonconst_int_const_long&>);
static_assert(std::is_constructible_v<i64, lref_int_const_long>);
static_assert(std::is_constructible_v<i64, rref_int_clref_long&>);
static_assert(std::is_constructible_v<i64, lvalue_int_rvalue_long>);
static_assert(std::is_constructible_v<u8, long_and_const_short&>);
static_assert(std::is_constructible_v<u8, int_and_explicit_bool>);
static_assert(std::is_constructible_v<u8, nonconst_int_explicit_long&>);
static_assert(std::is_constructible_v<i64, const volatile_result&>);

static_assert(check_all<u8, u16, u32, u64, u128, i8, i16, i32, i64, i128>());
static_assert(check_all<sat_u8, sat_i64, strict_u32, strict_i128, basic_u16<wrap_handler>, basic_i8<wrap_handler>>());
