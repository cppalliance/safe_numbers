// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Unvalidated item U-01: construction of a safe integer from another integer type truncated or
// was ill-formed. It is a checked construction now: a value that the type can not hold throws
// std::domain_error on every policy. Only the underlying type itself is unchecked, and class and
// enumeration arguments are converted to one integer type first.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <array>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <utility>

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

template <typename... Ts>
struct type_list {};

#ifdef BOOST_INT128_HAS_INT128
using argument_types = type_list<signed char, short, int, long, long long, int128::int128, int128::detail::builtin_i128,
                                 unsigned char, unsigned short, unsigned, unsigned long, unsigned long long,
                                 int128::uint128, int128::detail::builtin_u128>;
#else
using argument_types = type_list<signed char, short, int, long, long long, int128::int128,
                                 unsigned char, unsigned short, unsigned, unsigned long, unsigned long long,
                                 int128::uint128>;
#endif

using plain_types = type_list<u8, u16, u32, u64, u128, i8, i16, i32, i64, i128>;

// ------------------------------
// Oracle: sign and magnitude
// ------------------------------

// MSVC reports the padding that the alignment of uint128 adds
#ifdef _MSC_VER
#  pragma warning(disable : 4324)
#endif

struct number
{
    bool negative;
    int128::uint128 magnitude;
};

// The int128 types and the built in 128-bit types are spelled out: a standard library in
// strict mode need not treat the latter as integers
template <typename T>
inline constexpr bool signed_type {std::is_same_v<T, signed char> || std::is_same_v<T, short> ||
                                   std::is_same_v<T, int> || std::is_same_v<T, long> ||
                                   std::is_same_v<T, long long> || std::is_same_v<T, int128::int128>
                                   #ifdef BOOST_INT128_HAS_INT128
                                   || std::is_same_v<T, int128::detail::builtin_i128>
                                   #endif
                                   };

template <typename T>
inline constexpr int width_of {static_cast<int>(sizeof(T)) * 8};

template <typename T>
constexpr auto max_magnitude() noexcept -> int128::uint128
{
    const auto value_bits {width_of<T> - (signed_type<T> ? 1 : 0)};
    return value_bits == 128 ? ~int128::uint128{0U} : (int128::uint128{1U} << value_bits) - int128::uint128{1U};
}

template <typename T>
constexpr auto min_magnitude() noexcept -> int128::uint128
{
    return signed_type<T> ? int128::uint128{1U} << (width_of<T> - 1) : int128::uint128{0U};
}

template <typename T>
constexpr auto holds(const number value) noexcept -> bool
{
    return value.negative ? value.magnitude <= min_magnitude<T>() : value.magnitude <= max_magnitude<T>();
}

template <typename T>
constexpr auto make(const number value) noexcept -> T
{
    const auto pattern {value.negative ? int128::uint128{0U} - value.magnitude : value.magnitude};
    return static_cast<T>(pattern);
}

template <typename Safe>
constexpr auto equals(const Safe safe, const number value) noexcept -> bool
{
    using basis = typename Safe::basis_type;
    return static_cast<basis>(safe) == make<basis>(value);
}

// Zero, one, minus one, the limits of both types, and one past each limit of the target
template <typename Target, typename Argument>
constexpr auto candidates() noexcept
{
    using basis = typename Target::basis_type;
    constexpr auto one {int128::uint128{1U}};

    return std::array<number, 9>{{
        {false, int128::uint128{0U}},
        {false, one},
        {true, one},
        {false, max_magnitude<Argument>()},
        {signed_type<Argument>, min_magnitude<Argument>()},
        {false, max_magnitude<basis>()},
        {signed_type<basis>, min_magnitude<basis>()},
        {false, max_magnitude<basis>() + one},
        {true, min_magnitude<basis>() + one}
    }};
}

// ------------------------------
// Every ordered pair
// ------------------------------

template <typename Target, typename Argument>
void check_values()
{
    for (const auto value : candidates<Target, Argument>())
    {
        if (!holds<Argument>(value))
        {
            continue;
        }

        const auto argument {make<Argument>(value)};

        if (holds<typename Target::basis_type>(value))
        {
            BOOST_TEST(equals(Target(argument), value));
            BOOST_TEST(equals(Target{argument}, value));
            BOOST_TEST(equals(static_cast<Target>(argument), value));
        }
        else
        {
            BOOST_TEST_THROWS(static_cast<void>(Target(argument)), std::domain_error);
            BOOST_TEST_THROWS(static_cast<void>(Target{argument}), std::domain_error);
            BOOST_TEST_THROWS(static_cast<void>(static_cast<Target>(argument)), std::domain_error);
        }
    }
}

template <typename Target, typename Argument>
consteval auto constant_values() -> bool
{
    for (const auto value : candidates<Target, Argument>())
    {
        if (holds<Argument>(value) && holds<typename Target::basis_type>(value) &&
            !equals(Target{make<Argument>(value)}, value))
        {
            return false;
        }
    }

    return true;
}

template <typename Target, typename Argument>
consteval auto check_properties() -> bool
{
    using basis = typename Target::basis_type;
    constexpr auto preserving {signed_type<Argument> == signed_type<basis> ? width_of<Argument> <= width_of<basis>
                                   : signed_type<basis> && width_of<Argument> < width_of<basis>};

    static_assert(std::is_constructible_v<Target, Argument>);
    static_assert(std::is_nothrow_constructible_v<Target, Argument> == preserving);
    static_assert(std::is_nothrow_constructible_v<Target, const Argument&> == preserving);
    static_assert(!std::is_convertible_v<Argument, Target>);
    static_assert(constant_values<Target, Argument>());

    return true;
}

template <typename Target, typename... Arguments>
void check_target(type_list<Arguments...>)
{
    static_assert((check_properties<Target, Arguments>() && ...));
    (check_values<Target, Arguments>(), ...);
}

template <typename... Targets, typename Arguments>
void check_all(type_list<Targets...>, Arguments arguments)
{
    (check_target<Targets>(arguments), ...);
}

// ------------------------------
// An invalid value is not a constant expression
// ------------------------------

template <typename Target, auto Source>
concept constant_construction = requires { typename std::bool_constant<(static_cast<void>(Target{Source()}), true)>; };

static_assert(constant_construction<u8, [] { return 255; }>);
static_assert(!constant_construction<u8, [] { return 256; }>);
static_assert(!constant_construction<u8, [] { return -1; }>);
static_assert(!constant_construction<i8, [] { return 128U; }>);
static_assert(!constant_construction<i8, [] { return -129; }>);
static_assert(!constant_construction<u128, [] { return -1; }>);
static_assert(!constant_construction<u64, [] { return int128::uint128{1U, 0U}; }>);
static_assert(!constant_construction<sat_u8, [] { return 256; }>);
static_assert(!constant_construction<strict_u8, [] { return 256; }>);

// ------------------------------
// The underlying type itself
// ------------------------------

void check_basis_forms()
{
    constexpr auto empty {u8({})};
    constexpr u8 value_initialized {};
    constexpr u128 wide({});
    constexpr std::uint8_t five {5U};
    constexpr u8 from_variable {five};

    static_assert(empty == value_initialized);
    static_assert(wide == u128{int128::uint128{0U}});
    static_assert(noexcept(u8{five}));
    static_assert(noexcept(u128{int128::uint128{5U}}));
    static_assert(noexcept(i32{std::int32_t{-5}}));

    const auto copy {from_variable};
    auto source {from_variable};
    const auto moved {std::move(source)};

    BOOST_TEST(copy == u8{five});
    BOOST_TEST(moved == u8{five});

    // A wrapped safe integer still copies
    u8 wrapped {five};
    const u8 from_wrapper {std::ref(wrapped)};
    BOOST_TEST(from_wrapper == u8{five});
}

// ------------------------------
// Policy types
// ------------------------------

template <typename Target>
void check_policy()
{
    BOOST_TEST(Target{5} == Target{static_cast<typename Target::basis_type>(5)});
    BOOST_TEST_THROWS(static_cast<void>(Target{int128::uint128{1U, 0U}}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(Target{INT64_MIN + 1LL}), std::domain_error);
}

void check_policies()
{
    check_policy<sat_u8>();
    check_policy<sat_u64>();
    check_policy<sat_i16>();
    check_policy<strict_u32>();
    check_policy<strict_i8>();
    check_policy<basic_u16<wrap_handler>>();
    check_policy<basic_i32<wrap_handler>>();

    BOOST_TEST_THROWS(static_cast<void>(u128{-1}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(sat_u128{-1}), std::domain_error);
}

// ------------------------------
// Classes and enumerations
// ------------------------------

enum plain_enum
{
    plain_value = 300
};

enum byte_enum : std::uint8_t
{
    byte_value = 200
};

struct counting
{
    int* count;

    operator long() const noexcept
    {
        ++*count;
        return 7L;
    }
};

struct may_throw
{
    bool armed;

    operator std::uint8_t() const
    {
        if (armed)
        {
            throw std::runtime_error("conversion");
        }

        return std::uint8_t{3U};
    }
};

struct rvalue_only
{
    constexpr operator int() && noexcept { return 9; }
};

void check_indirect()
{
    std::uint32_t wide {65580U};

    BOOST_TEST_THROWS(static_cast<void>(u8{std::ref(wide)}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(u16(std::cref(wide))), std::domain_error);
    BOOST_TEST(u32{std::ref(wide)} == u32{65580U});
    BOOST_TEST(static_cast<u64>(std::ref(wide)) == u64{65580U});
    static_assert(std::is_nothrow_constructible_v<u32, std::reference_wrapper<std::uint32_t>>);
    static_assert(!std::is_nothrow_constructible_v<u16, std::reference_wrapper<std::uint32_t>>);

    BOOST_TEST(u8{byte_value} == u8{static_cast<std::uint8_t>(200U)});
    BOOST_TEST_THROWS(static_cast<void>(i8{byte_value}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(u8(plain_value)), std::domain_error);
    BOOST_TEST(u16{plain_value} == u16{static_cast<std::uint16_t>(300U)});
    static_assert(noexcept(u8{byte_value}));
    static_assert(u16{plain_value} == u16{static_cast<std::uint16_t>(300U)});

    static_assert(u8{std::integral_constant<int, 5>{}} == u8{static_cast<std::uint8_t>(5U)});
    static_assert(!noexcept(u8{std::integral_constant<int, 5>{}}));
    BOOST_TEST_THROWS(static_cast<void>(u8{std::integral_constant<int, 300>{}}), std::domain_error);

    // Converted exactly once
    int count {0};
    BOOST_TEST(u8{counting{&count}} == u8{static_cast<std::uint8_t>(7U)});
    BOOST_TEST_EQ(count, 1);

    // A conversion operator that may throw keeps the constructor from being noexcept
    static_assert(!std::is_nothrow_constructible_v<u8, may_throw>);
    static_assert(!noexcept(u8{std::declval<may_throw>()}));
    BOOST_TEST(u8{may_throw{false}} == u8{static_cast<std::uint8_t>(3U)});
    BOOST_TEST_THROWS(static_cast<void>(u8{may_throw{true}}), std::runtime_error);

    static_assert(std::is_constructible_v<i32, rvalue_only>);
    static_assert(!std::is_constructible_v<i32, rvalue_only&>);
    BOOST_TEST(i32{rvalue_only{}} == i32{9});

    const std::atomic<std::uint32_t> atomic_value {40U};
    BOOST_TEST(u32{atomic_value} == u32{40U});

    int128::uint128 big {1U, 0U};
    BOOST_TEST(u128{std::ref(big)} == u128{big});
    BOOST_TEST_THROWS(static_cast<void>(u64{std::ref(big)}), std::domain_error);

    static_assert(!std::is_convertible_v<std::reference_wrapper<std::uint32_t>, u32>);
    static_assert(!std::is_convertible_v<byte_enum, u8>);
    static_assert(!std::is_convertible_v<std::integral_constant<int, 5>, u8>);
}

// ------------------------------
// Several conversions and no one natural type
// ------------------------------

// These do not construct: the class may truncate before the value is checked
struct int_and_long
{
    constexpr operator int() const noexcept { return 7; }
    constexpr operator long() const noexcept { return 8L; }
};

struct integral_template
{
    template <std::integral T>
    constexpr operator T() const noexcept
    {
        return T{5};
    }
};

struct json_like
{
    int number;

    template <typename T>
        requires std::is_arithmetic_v<T>
    operator T() const
    {
        return static_cast<T>(number);
    }
};

struct bool_and_int
{
    constexpr operator bool() const noexcept { return true; }
    constexpr operator int() const noexcept { return 9; }
};

struct wide_and_int
{
    constexpr operator int128::uint128() const noexcept { return int128::uint128{1U, 0U}; }
    constexpr operator int() const noexcept { return 5; }
};

struct int_source
{
    constexpr operator int() const noexcept { return 3; }
};

struct public_source : int_source
{
    constexpr operator long() const noexcept { return 5L; }
};

struct private_source : private int_source {};

struct other_int_source
{
    constexpr operator int() const noexcept { return 4; }
};

struct ambiguous_source : int_source, other_int_source {};

template <typename Argument>
consteval auto constructs_nothing() -> bool
{
    static_assert(!std::is_constructible_v<u8, Argument> && !std::is_constructible_v<u32, Argument>);
    static_assert(!std::is_constructible_v<i32, Argument> && !std::is_constructible_v<i64, Argument>);
    static_assert(!std::is_constructible_v<u64, Argument> && !std::is_constructible_v<u128, Argument>);
    static_assert(!std::is_constructible_v<i128, Argument> && !std::is_constructible_v<sat_u16, Argument>);

    return true;
}

static_assert(constructs_nothing<int_and_long>() && constructs_nothing<integral_template>());
static_assert(constructs_nothing<json_like>() && constructs_nothing<bool_and_int>());
static_assert(constructs_nothing<wide_and_int>() && constructs_nothing<public_source>());
static_assert(constructs_nothing<private_source>() && constructs_nothing<ambiguous_source>());

// An unconstrained template is asked for the safe type itself, which its own constructor checks
struct anything
{
    template <typename T>
    constexpr operator T() const noexcept
    {
        return T{};
    }
};

static_assert(u8{anything{}} == u8{});

// A deleted function is not replaced by another one
struct deleted_exact
{
    operator int() const = delete;
    operator long() const;
};

struct deleted_only
{
    operator int() const = delete;
};

static_assert(constructs_nothing<deleted_exact>() && constructs_nothing<deleted_only>());

// ------------------------------
// One natural type: value category and const choose the function
// ------------------------------

struct by_value_category
{
    constexpr operator int() & noexcept { return 1; }
    constexpr operator int() && noexcept { return 2; }
    constexpr operator long() const noexcept { return 3L; }
};

struct lvalue_exact
{
    constexpr operator int() & noexcept { return 1; }
};

struct rvalue_exact
{
    constexpr operator int() && noexcept { return 2; }
};

struct const_rvalue_exact
{
    constexpr operator int() const&& noexcept { return 3; }
};

struct non_const_exact
{
    constexpr operator int() noexcept { return 4; }
};

// Only the long function is callable on a const lvalue
static_assert(std::is_constructible_v<i32, const by_value_category&>);

static_assert(std::is_constructible_v<i32, lvalue_exact&>);
static_assert(!std::is_constructible_v<i32, lvalue_exact> && !std::is_constructible_v<i32, const lvalue_exact&>);
static_assert(std::is_constructible_v<i32, rvalue_exact>);
static_assert(!std::is_constructible_v<i32, rvalue_exact&>);
static_assert(std::is_constructible_v<i32, const_rvalue_exact> && std::is_constructible_v<i32, const const_rvalue_exact>);
static_assert(!std::is_constructible_v<i32, const_rvalue_exact&>);
static_assert(std::is_constructible_v<i32, non_const_exact&> && std::is_constructible_v<i32, non_const_exact>);
static_assert(!std::is_constructible_v<i32, const non_const_exact&>);

// ------------------------------
// The conversion does not depend on how the object is passed
// ------------------------------

struct derived_int128 : int128::int128
{
    constexpr derived_int128() noexcept : boost::int128::int128 {70000} {}
};

struct derived_uint128 : int128::uint128
{
    constexpr derived_uint128() noexcept : boost::int128::uint128 {70000U} {}
};

// Explicit conversion functions take no part
struct long_long_explicit_double
{
    constexpr operator long long() const noexcept { return 70000LL; }
    constexpr explicit operator double() const noexcept { return 0.5; }
};

struct size_explicit_int
{
    constexpr operator std::size_t() const noexcept { return 70000U; }
    constexpr explicit operator int() const noexcept { return 1; }
};

struct int_explicit_long_long
{
    constexpr operator int() noexcept { return 70000; }
    constexpr explicit operator long long() const noexcept { return 1LL; }
};

// A class that also converts to the safe type itself keeps that route when the others are refused
struct safe_and_ambiguous
{
    constexpr operator u8() const noexcept { return u8{static_cast<std::uint8_t>(7U)}; }
    constexpr operator int() noexcept { return 9; }
    constexpr operator long long() const noexcept { return 9LL; }
};

template <typename Argument>
void check_stable_conversion()
{
    Argument source {};
    const u32 expected {std::uint32_t{70000U}};

    BOOST_TEST(u32{source} == expected);
    BOOST_TEST(u32{Argument{}} == expected);
    BOOST_TEST(u64{source} == u64{std::uint64_t{70000U}});
    BOOST_TEST_THROWS(static_cast<void>(u16{source}), std::domain_error);
}

void check_stable_conversions()
{
    check_stable_conversion<derived_int128>();
    check_stable_conversion<derived_uint128>();
    check_stable_conversion<long_long_explicit_double>();
    check_stable_conversion<size_explicit_int>();
    check_stable_conversion<int_explicit_long_long>();

    safe_and_ambiguous ambiguous {};
    BOOST_TEST(u8{ambiguous} == u8{static_cast<std::uint8_t>(7U)});
    static_assert(!std::is_constructible_v<u16, safe_and_ambiguous&>);

    BOOST_TEST(i128{derived_int128{}} == i128{int128::int128{70000}});
    BOOST_TEST(u128{derived_uint128{}} == u128{int128::uint128{70000U}});
}

// Neither an in class constant without a definition nor a packed member can bind to a reference
struct settings
{
    static const byte_enum mode {byte_value};
    static const std::uint32_t limit {70000U};
};

#pragma pack(push, 1)
struct packed_record
{
    char tag;
    plain_enum plain;
    std::uint32_t number;
};
#pragma pack(pop)

void check_unbound_arguments()
{
    const by_value_category constant {};
    BOOST_TEST(i32{constant} == i32{3});

    const packed_record record {'a', plain_value, 70000U};
    BOOST_TEST(u32{record.plain} == u32{std::uint32_t{300U}});
    BOOST_TEST(u32{record.number} == u32{std::uint32_t{70000U}});
    BOOST_TEST_THROWS(static_cast<void>(u8{record.plain}), std::domain_error);
    BOOST_TEST(u32(settings::mode) == u32{std::uint32_t{200U}});
    BOOST_TEST(u32{settings::limit} == u32{std::uint32_t{70000U}});
}

// ------------------------------
// A class that converts to the target itself keeps that conversion
// ------------------------------

// The arithmetic conversion gives another value, so it must not be the one that is used
template <typename Target>
struct int_or_target
{
    Target value;

    constexpr operator int() const noexcept { return 44; }
    constexpr operator Target() const noexcept { return value; }
};

struct derived_from_u8 : u8
{
    constexpr derived_from_u8() noexcept : u8{static_cast<std::uint8_t>(200U)} {}

    constexpr operator int() const noexcept { return 44; }
};

struct derived_from_i64 : i64
{
    constexpr derived_from_i64() noexcept : i64{std::int64_t{4294967340LL}} {}

    constexpr operator int() const noexcept { return 44; }
};

// An i64 is built by the explicit conversion to i64, every other type from int
struct int_explicit_i64
{
    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator i64() const noexcept { return i64{std::int64_t{4294967340LL}}; }
};

struct int_or_other_safe
{
    constexpr operator int() const noexcept { return 44; }
    constexpr operator u16() const noexcept { return u16{static_cast<std::uint16_t>(200U)}; }
};

template <typename Target, typename Argument>
void check_own_conversion(const Argument& argument, const Target expected)
{
    Argument source {argument};

    BOOST_TEST(Target(source) == expected);
    BOOST_TEST(Target(argument) == expected);
    BOOST_TEST(Target{source} == expected);
    BOOST_TEST(Target{argument} == expected);
    BOOST_TEST(static_cast<Target>(Argument{argument}) == expected);
}

template <typename Target>
void check_int_or_target(const typename Target::basis_type value)
{
    check_own_conversion(int_or_target<Target>{Target{value}}, Target{value});
}

void check_own_conversions()
{
    check_int_or_target<u8>(static_cast<std::uint8_t>(200U));
    check_int_or_target<u16>(static_cast<std::uint16_t>(60000U));
    check_int_or_target<u64>(std::uint64_t{4294967340U});
    check_int_or_target<u128>(int128::uint128{1U, 44U});
    check_int_or_target<i8>(static_cast<std::int8_t>(-100));
    check_int_or_target<i64>(std::int64_t{4294967340LL});
    check_int_or_target<sat_u8>(static_cast<std::uint8_t>(200U));

    check_own_conversion(derived_from_u8{}, u8{static_cast<std::uint8_t>(200U)});
    check_own_conversion(derived_from_i64{}, i64{std::int64_t{4294967340LL}});

    std::uint8_t raw {200U};
    u8 wrapped {raw};
    BOOST_TEST(u8{std::ref(wrapped)} == wrapped);
    BOOST_TEST(u8(std::cref(wrapped)) == wrapped);

    BOOST_TEST(i64{int_explicit_i64{}} == i64{std::int64_t{4294967340LL}});
    BOOST_TEST(u8{int_or_other_safe{}} == u8{static_cast<std::uint8_t>(44U)});
}

// ------------------------------
// An explicit conversion function to the target is used through the copy constructor
// ------------------------------

template <typename Target>
struct int_or_explicit
{
    Target value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator Target() const noexcept { return value; }
};

template <typename Target>
struct int_or_explicit_nonconst
{
    Target value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator Target() noexcept { return value; }
};

template <typename Target>
struct int_or_explicit_lvalue
{
    Target value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator Target() & noexcept { return value; }
};

template <typename Target>
struct int_or_explicit_rvalue
{
    Target value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator Target() && noexcept { return value; }
};

template <typename Target>
struct int_or_explicit_reference
{
    Target value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator const Target&() const noexcept { return value; }
};

template <typename Target>
struct int_or_explicit_template
{
    Target value;

    constexpr operator int() const noexcept { return 44; }

    template <typename U>
    constexpr explicit operator U() const noexcept { return U{value}; }
};

// These have no conversion function to the target that can be called, so int is used
struct int_or_deleted_i64
{
    constexpr operator int() const noexcept { return 44; }
    explicit operator i64() const = delete;
};

struct int_or_explicit_other
{
    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator u16() const noexcept { return u16{static_cast<std::uint16_t>(200U)}; }
};

// The expected values for a non-const lvalue, a const lvalue and an rvalue
template <typename Target, typename Argument>
void check_by_form(const Argument& prototype, const Target lvalue, const Target constant, const Target rvalue)
{
    Argument source {prototype};
    const Argument fixed {prototype};

    BOOST_TEST(Target(source) == lvalue);
    BOOST_TEST(Target{source} == lvalue);
    BOOST_TEST(static_cast<Target>(source) == lvalue);
    BOOST_TEST(Target(fixed) == constant);
    BOOST_TEST(Target{fixed} == constant);
    BOOST_TEST(static_cast<Target>(fixed) == constant);
    BOOST_TEST(Target(Argument{prototype}) == rvalue);
    BOOST_TEST(Target{Argument{prototype}} == rvalue);
    BOOST_TEST(static_cast<Target>(Argument{prototype}) == rvalue);
}

template <typename Target>
void check_explicit_target(const typename Target::basis_type raw)
{
    const Target value {raw};
    const Target from_int {static_cast<typename Target::basis_type>(44)};

    check_by_form(int_or_explicit<Target>{value}, value, value, value);
    check_by_form(int_or_explicit_nonconst<Target>{value}, value, from_int, value);
    check_by_form(int_or_explicit_lvalue<Target>{value}, value, from_int, from_int);
    check_by_form(int_or_explicit_rvalue<Target>{value}, from_int, from_int, value);
    check_by_form(int_or_explicit_reference<Target>{value}, value, value, value);
    check_by_form(int_or_explicit_template<Target>{value}, value, value, value);
}

void check_explicit_targets()
{
    check_explicit_target<u32>(std::uint32_t{100U});
    check_explicit_target<i32>(std::int32_t{-100});
    check_explicit_target<u64>(std::uint64_t{4294967340U});
    check_explicit_target<i64>(std::int64_t{4294967340LL});
    check_explicit_target<u128>(int128::uint128{1U, 44U});
    check_explicit_target<i128>(int128::int128{4294967340LL});
    check_explicit_target<sat_u32>(std::uint32_t{100U});
    check_explicit_target<basic_u16<wrap_handler>>(static_cast<std::uint16_t>(100U));

    BOOST_TEST(i64{int_or_deleted_i64{}} == i64{std::int64_t{44}});
    BOOST_TEST(u8{int_or_explicit_other{}} == u8{static_cast<std::uint8_t>(44U)});
}

// ------------------------------
// A class derived from a library type is one, so its own conversion is not used
// ------------------------------

struct derived_from_i8 : i8
{
    constexpr derived_from_i8() noexcept : i8{static_cast<std::int8_t>(-100)} {}

    constexpr operator int() const noexcept { return 44; }
};

struct final_from_u8 final : u8
{
    constexpr final_from_u8() noexcept : u8{static_cast<std::uint8_t>(200U)} {}

    constexpr operator int() const noexcept { return 44; }
};

struct derived_from_percent : bounded_uint<0U, 100U>
{
    constexpr derived_from_percent() : bounded_uint<0U, 100U>{u8{static_cast<std::uint8_t>(90U)}} {}

    constexpr operator int() const noexcept { return 44; }
};

struct derived_from_signed_percent : bounded_int<-100, 100>
{
    constexpr derived_from_signed_percent() : bounded_int<-100, 100>{i8{static_cast<std::int8_t>(-90)}} {}

    constexpr operator int() const noexcept { return 44; }
};

// The template arguments of these bases are class types
struct derived_from_handler_u8 : basic_u8<wrap_handler>
{
    constexpr derived_from_handler_u8() noexcept : basic_u8<wrap_handler>{static_cast<std::uint8_t>(200U)} {}

    constexpr operator int() const noexcept { return 44; }
};

using safe_type_bounds = bounded_uint<u8{static_cast<std::uint8_t>(0U)}, u8{static_cast<std::uint8_t>(100U)}>;

struct derived_from_safe_bounds : safe_type_bounds
{
    constexpr derived_from_safe_bounds() : safe_type_bounds{u8{static_cast<std::uint8_t>(90U)}} {}

    constexpr operator int() const noexcept { return 44; }
};

static_assert(!std::is_constructible_v<u16, derived_from_handler_u8>);

// A strong typedef by inheritance, with no conversion of its own
struct meters : u32
{
    using u32::u32;
};

static_assert(!std::is_convertible_v<meters, u64>);

void check_derived_classes()
{
    const u8 byte {static_cast<std::uint8_t>(200U)};

    check_own_conversion(derived_from_u8{}, byte);
    check_own_conversion(derived_from_u8{}, u16{static_cast<std::uint16_t>(200U)});
    check_own_conversion(derived_from_u8{}, u64{std::uint64_t{200U}});
    check_own_conversion(derived_from_u8{}, i32{200});
    check_own_conversion(final_from_u8{}, u16{static_cast<std::uint16_t>(200U)});
    check_own_conversion(derived_from_i8{}, i32{-100});
    check_own_conversion(derived_from_i64{}, u64{std::uint64_t{4294967340U}});
    BOOST_TEST_THROWS(static_cast<void>(i32{derived_from_i64{}}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(u32{derived_from_i8{}}), std::domain_error);

    // From a bounded type, through the explicit operators of the base
    check_own_conversion(derived_from_percent{}, u8{static_cast<std::uint8_t>(90U)});
    check_own_conversion(derived_from_percent{}, u32{std::uint32_t{90U}});
    check_own_conversion(derived_from_signed_percent{}, i8{static_cast<std::int8_t>(-90)});
    check_own_conversion(derived_from_signed_percent{}, i64{std::int64_t{-90}});

    check_own_conversion(derived_from_handler_u8{}, basic_u16<wrap_handler>{static_cast<std::uint16_t>(200U)});
    check_own_conversion(derived_from_safe_bounds{}, u32{std::uint32_t{90U}});

    const meters length {std::uint32_t{200U}};
    BOOST_TEST(u32{length} == u32{std::uint32_t{200U}});
    BOOST_TEST(u64{length} == u64{std::uint64_t{200U}});
    BOOST_TEST_EQ(static_cast<std::uint32_t>(length), std::uint32_t{200U});
    BOOST_TEST(static_cast<u8>(length) == byte);
}

// ------------------------------
// Bit-fields, which only bind to a parameter taken by value or a const reference
// ------------------------------

struct bit_fields
{
    int number : 10;
    unsigned small : 4;
    plain_enum plain : 10;
    byte_enum byte : 8;
};

template <typename Safe, typename Fields>
void check_bit_field(Fields& fields)
{
    using basis = typename Safe::basis_type;

    BOOST_TEST(Safe{fields.number} == Safe{static_cast<basis>(100)});
    BOOST_TEST(Safe(fields.small) == Safe{static_cast<basis>(9)});
    BOOST_TEST(Safe{fields.byte} == Safe{static_cast<basis>(100)});
    BOOST_TEST(static_cast<Safe>(fields.plain) == Safe{static_cast<basis>(100)});
}

void check_bit_fields()
{
    bit_fields fields {100, 9U, static_cast<plain_enum>(100), static_cast<byte_enum>(100U)};
    const bit_fields constant {fields};

    check_bit_field<u8>(fields);
    check_bit_field<u8>(constant);
    check_bit_field<i8>(fields);
    check_bit_field<i8>(constant);
    check_bit_field<u128>(fields);
    check_bit_field<i64>(constant);

    bit_fields large {300, 9U, plain_value, byte_value};

    BOOST_TEST_THROWS(static_cast<void>(u8{large.number}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(u8{large.plain}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(i8{large.byte}), std::domain_error);
    BOOST_TEST(u16{large.plain} == u16{static_cast<std::uint16_t>(300U)});
    BOOST_TEST(u8{large.byte} == u8{static_cast<std::uint8_t>(200U)});

    static_assert(noexcept(u8{large.byte}));
    static_assert(!noexcept(u8{large.plain}));
}

// ------------------------------
// Messages: a type that is not a fixed width alias uses the name of that size
// ------------------------------

template <typename Target, typename Argument>
void check_message(const Argument argument, const char* const message)
{
    try
    {
        static_cast<void>(Target{argument});
        BOOST_TEST(false);
    }
    catch (const std::domain_error& e)
    {
        BOOST_TEST_CSTR_EQ(e.what(), message);
    }
}

void check_messages()
{
    constexpr auto long_is_wide {sizeof(long) == 8U};
    constexpr auto size_is_wide {sizeof(std::size_t) == 8U};

    check_message<u8>(300L, long_is_wide ? "Overflow in i64 to u8 conversion" : "Overflow in i32 to u8 conversion");
    check_message<u8>(300UL, long_is_wide ? "Overflow in u64 to u8 conversion" : "Overflow in u32 to u8 conversion");
    check_message<u8>(300LL, "Overflow in i64 to u8 conversion");
    check_message<u8>(300ULL, "Overflow in u64 to u8 conversion");
    check_message<u8>(std::size_t{300U}, size_is_wide ? "Overflow in u64 to u8 conversion" : "Overflow in u32 to u8 conversion");
    check_message<u32>(-1LL, "Underflow in i64 to u32 conversion");
    check_message<i8>(std::ptrdiff_t{-300}, size_is_wide ? "Underflow in i64 to i8 conversion" : "Underflow in i32 to i8 conversion");
    check_message<u8>(int128::uint128{300U}, "Overflow in u128 to u8 conversion");

    #ifdef BOOST_INT128_HAS_INT128
    check_message<u8>(static_cast<int128::detail::builtin_i128>(300), "Overflow in i128 to u8 conversion");
    check_message<u64>(static_cast<int128::detail::builtin_u128>(1) << 64, "Overflow in u128 to u64 conversion");
    #endif
}

int main()
{
    check_all(plain_types{}, argument_types{});
    check_basis_forms();
    check_policies();
    check_indirect();
    check_stable_conversions();
    check_unbound_arguments();
    check_own_conversions();
    check_derived_classes();
    check_explicit_targets();
    check_bit_fields();
    check_messages();

    return boost::report_errors();
}
