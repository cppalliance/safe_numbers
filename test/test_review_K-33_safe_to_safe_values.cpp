// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-33 (S3): conversion between two safe integer types. Finding L03-F4-01.
// Contract C.CONV.SAFE2SAFE.1 (Q-17): an explicit conversion between two safe integer types with
// the same policy exists in every direction, the value preserving ones are unchecked and noexcept,
// and the others throw std::domain_error on every policy. No mixed type operation appears.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <version>

// The float types need std::bit_cast
#ifdef __cpp_lib_bit_cast
#  include <boost/safe_numbers/floats.hpp>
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

template <typename... Ts>
struct type_list {};

using plain_types = type_list<u8, u16, u32, u64, u128, i8, i16, i32, i64, i128>;
using sat_types = type_list<sat_u8, sat_u16, sat_u32, sat_u64, sat_u128, sat_i8, sat_i16, sat_i32, sat_i64, sat_i128>;
using strict_types = type_list<strict_u8, strict_u16, strict_u32, strict_u64, strict_u128,
                               strict_i8, strict_i16, strict_i32, strict_i64, strict_i128>;
using handler_types = type_list<basic_u8<wrap_handler>, basic_u16<wrap_handler>, basic_u32<wrap_handler>,
                                basic_u64<wrap_handler>, basic_u128<wrap_handler>,
                                basic_i8<wrap_handler>, basic_i16<wrap_handler>, basic_i32<wrap_handler>,
                                basic_i64<wrap_handler>, basic_i128<wrap_handler>>;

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

template <typename Safe>
using basis_of = typename Safe::basis_type;

template <typename Basis>
inline constexpr bool signed_basis {std::is_same_v<Basis, std::int8_t> || std::is_same_v<Basis, std::int16_t> ||
                                    std::is_same_v<Basis, std::int32_t> || std::is_same_v<Basis, std::int64_t> ||
                                    std::is_same_v<Basis, int128::int128>};

template <typename Safe>
inline constexpr int width_of {static_cast<int>(sizeof(basis_of<Safe>)) * 8};

// The magnitudes of the largest and of the smallest value of Safe
template <typename Safe>
constexpr auto max_magnitude() noexcept -> int128::uint128
{
    const auto value_bits {width_of<Safe> - (signed_basis<basis_of<Safe>> ? 1 : 0)};
    return value_bits == 128 ? ~int128::uint128{0U} : (int128::uint128{1U} << value_bits) - int128::uint128{1U};
}

template <typename Safe>
constexpr auto min_magnitude() noexcept -> int128::uint128
{
    return signed_basis<basis_of<Safe>> ? int128::uint128{1U} << (width_of<Safe> - 1) : int128::uint128{0U};
}

template <typename Safe>
constexpr auto holds(const number value) noexcept -> bool
{
    return value.negative ? value.magnitude <= min_magnitude<Safe>() : value.magnitude <= max_magnitude<Safe>();
}

template <typename Safe>
constexpr auto make(const number value) noexcept -> Safe
{
    const auto pattern {value.negative ? int128::uint128{0U} - value.magnitude : value.magnitude};
    return Safe{static_cast<basis_of<Safe>>(pattern)};
}

template <typename Safe>
constexpr auto equals(const Safe safe, const number value) noexcept -> bool
{
    const auto raw {static_cast<basis_of<Safe>>(safe)};
    const auto expected {make<Safe>(value)};
    return raw == static_cast<basis_of<Safe>>(expected);
}

// Zero, one, minus one, the limits of both types, and one past each limit of the target
template <typename To, typename From>
constexpr auto candidates() noexcept
{
    constexpr auto one {int128::uint128{1U}};

    return std::array<number, 9>{{
        {false, int128::uint128{0U}},
        {false, one},
        {true, one},
        {false, max_magnitude<From>()},
        {signed_basis<basis_of<From>>, min_magnitude<From>()},
        {false, max_magnitude<To>()},
        {signed_basis<basis_of<To>>, min_magnitude<To>()},
        {false, max_magnitude<To>() + one},
        {true, min_magnitude<To>() + one}
    }};
}

// ------------------------------
// Every ordered pair of one policy
// ------------------------------

template <typename To, typename From>
void check_values()
{
    for (const auto value : candidates<To, From>())
    {
        if (!holds<From>(value))
        {
            continue;
        }

        const auto from {make<From>(value)};

        if (holds<To>(value))
        {
            BOOST_TEST(equals(static_cast<To>(from), value));
            BOOST_TEST(equals(To{from}, value));
        }
        else
        {
            BOOST_TEST_THROWS(static_cast<void>(static_cast<To>(from)), std::domain_error);
        }
    }
}

// Every valid value converts in a constant expression too
template <typename To, typename From>
consteval auto constant_values() -> bool
{
    for (const auto value : candidates<To, From>())
    {
        if (holds<From>(value) && holds<To>(value) && !equals(static_cast<To>(make<From>(value)), value))
        {
            return false;
        }
    }

    return true;
}

template <typename To, typename From>
consteval auto check_properties() -> bool
{
    constexpr auto from_signed {signed_basis<basis_of<From>>};
    constexpr auto to_signed {signed_basis<basis_of<To>>};
    constexpr auto preserving {from_signed == to_signed ? width_of<From> <= width_of<To>
                                                        : to_signed && width_of<From> < width_of<To>};

    static_assert(std::is_constructible_v<To, From>);
    static_assert(std::is_nothrow_constructible_v<To, From> == preserving);
    static_assert(std::is_same_v<To, From> || !std::is_convertible_v<From, To>);
    static_assert(noexcept(static_cast<To>(std::declval<From>())) == preserving);
    static_assert(constant_values<To, From>());

    static_assert(std::is_trivially_copyable_v<To>);
    static_assert(std::is_trivially_copy_constructible_v<To>);
    static_assert(std::is_trivially_move_constructible_v<To>);

    return true;
}

template <typename To, typename... From>
void check_target(type_list<From...>)
{
    static_assert((check_properties<To, From>() && ...));
    (check_values<To, From>(), ...);
}

template <typename... To>
void check_all(type_list<To...> types)
{
    (check_target<To>(types), ...);
}

// ------------------------------
// An invalid value is not a constant expression
// ------------------------------

template <typename To, auto Source>
concept constant_conversion = requires { typename std::bool_constant<(static_cast<void>(To{Source()}), true)>; };

static_assert(constant_conversion<u8, [] { return u16{static_cast<std::uint16_t>(255U)}; }>);
static_assert(!constant_conversion<u8, [] { return u16{static_cast<std::uint16_t>(256U)}; }>);
static_assert(!constant_conversion<u8, [] { return i8{static_cast<std::int8_t>(-1)}; }>);
static_assert(!constant_conversion<i8, [] { return u8{static_cast<std::uint8_t>(128U)}; }>);
static_assert(!constant_conversion<i8, [] { return i16{static_cast<std::int16_t>(-129)}; }>);
static_assert(!constant_conversion<u64, [] { return i64{std::int64_t{-1}}; }>);
static_assert(!constant_conversion<i64, [] { return u64{UINT64_MAX}; }>);
static_assert(!constant_conversion<u128, [] { return i8{static_cast<std::int8_t>(-1)}; }>);
static_assert(!constant_conversion<i128, [] { return u128{~int128::uint128{0U}}; }>);
static_assert(!constant_conversion<sat_u8, [] { return sat_u16{static_cast<std::uint16_t>(256U)}; }>);
static_assert(!constant_conversion<strict_u8, [] { return strict_u16{static_cast<std::uint16_t>(256U)}; }>);

// ------------------------------
// Only the same policy, and only the safe integer types
// ------------------------------

template <typename To, typename From>
inline constexpr bool rejected {!std::is_constructible_v<To, From> && !std::is_convertible_v<From, To>};

static_assert(rejected<sat_u8, u16>);
static_assert(rejected<u8, sat_u8>);
static_assert(rejected<u16, sat_u8>);
static_assert(rejected<sat_u8, i8>);
static_assert(rejected<i32, strict_u8>);
static_assert(rejected<strict_i8, sat_i8>);
static_assert(rejected<u8, basic_u16<wrap_handler>>);
static_assert(rejected<basic_i64<wrap_handler>, u8>);
#ifdef __cpp_lib_bit_cast
static_assert(rejected<u32, f32>);
static_assert(rejected<i32, f64>);
#endif
static_assert(rejected<u32, bounded_int<-1, 1>>);
static_assert(rejected<i32, bounded_uint<0U, 1U>>);
static_assert(rejected<u32, std::reference_wrapper<u16>>);
static_assert(std::is_constructible_v<u32, std::reference_wrapper<u32>>);
static_assert(std::is_constructible_v<u32, bounded_uint<0U, 1'000U>>);

// ------------------------------
// No mixed type operation appears
// ------------------------------

#define BOOST_SAFE_NUMBERS_TEST_OPERATION(NAME, ...)                  \
template <typename L, typename R>                                     \
concept NAME = requires (L lhs, const R rhs) { __VA_ARGS__; };

BOOST_SAFE_NUMBERS_TEST_OPERATION(has_add, lhs + rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_sub, lhs - rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_mul, lhs * rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_div, lhs / rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_mod, lhs % rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_and, lhs & rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_or, lhs | rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_xor, lhs ^ rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_shl, lhs << rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_shr, lhs >> rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_equal, lhs == rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_not_equal, lhs != rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_less, lhs < rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_three_way, lhs <=> rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_add_assign, lhs += rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_sub_assign, lhs -= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_mul_assign, lhs *= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_div_assign, lhs /= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_mod_assign, lhs %= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_and_assign, lhs &= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_or_assign, lhs |= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_xor_assign, lhs ^= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_shl_assign, lhs <<= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_shr_assign, lhs >>= rhs)
BOOST_SAFE_NUMBERS_TEST_OPERATION(has_plain_assign, lhs = rhs)

template <typename L, typename R>
concept has_common_type = requires { typename std::common_type_t<L, R>; };

// The operators that a different operand type removes from overload resolution
template <typename L, typename R>
inline constexpr bool no_bit_operation {!has_and<L, R> && !has_or<L, R> && !has_xor<L, R> && !has_shl<L, R> &&
                                        !has_shr<L, R> && !has_and_assign<L, R> && !has_or_assign<L, R> &&
                                        !has_xor_assign<L, R> && !has_shl_assign<L, R> && !has_shr_assign<L, R> &&
                                        !has_plain_assign<L, R> && !has_common_type<L, R>};

template <typename L, typename R>
inline constexpr bool no_operation {no_bit_operation<L, R> && !has_add<L, R> && !has_sub<L, R> && !has_mul<L, R> &&
                                    !has_div<L, R> && !has_mod<L, R> && !has_equal<L, R> && !has_not_equal<L, R> &&
                                    !has_less<L, R> && !has_three_way<L, R> && !has_add_assign<L, R> &&
                                    !has_sub_assign<L, R> && !has_mul_assign<L, R> && !has_div_assign<L, R> &&
                                    !has_mod_assign<L, R>};

// Between two safe integers of one signedness the arithmetic and comparison operators are
// templates that reject in their body, which the compile_fail_review_K-33 tests cover
template <typename L, typename R>
consteval auto check_mixed() -> bool
{
    if constexpr (std::is_same_v<L, R>)
    {
        return true;
    }
    else if constexpr (signed_basis<basis_of<L>> == signed_basis<basis_of<R>>)
    {
        static_assert(no_bit_operation<L, R>);
        return true;
    }
    else
    {
        static_assert(no_operation<L, R>);
        return true;
    }
}

template <typename L, typename... R>
consteval auto check_mixed_row(type_list<R...>) -> bool
{
    return (check_mixed<L, R>() && ...);
}

template <typename... L, typename Rights>
consteval auto check_mixed_table(type_list<L...>, Rights rights) -> bool
{
    return (check_mixed_row<L>(rights) && ...);
}

static_assert(check_mixed_table(plain_types{}, plain_types{}));
static_assert(check_mixed_table(plain_types{}, sat_types{}));
static_assert(check_mixed_table(plain_types{}, strict_types{}));
static_assert(check_mixed_table(plain_types{}, handler_types{}));
static_assert(check_mixed_table(sat_types{}, sat_types{}));
static_assert(check_mixed_table(strict_types{}, strict_types{}));
static_assert(check_mixed_table(handler_types{}, handler_types{}));

template <typename Safe, typename Builtin>
consteval auto check_builtin() -> bool
{
    static_assert(no_operation<Safe, Builtin>);
    static_assert(!has_add<Builtin, Safe> && !has_sub<Builtin, Safe> && !has_mul<Builtin, Safe>);
    static_assert(!has_div<Builtin, Safe> && !has_mod<Builtin, Safe> && !has_equal<Builtin, Safe>);
    static_assert(!has_less<Builtin, Safe> && !has_add_assign<Builtin, Safe> && !has_and<Builtin, Safe>);
    static_assert(!std::is_convertible_v<Safe, Builtin> && !std::is_convertible_v<Builtin, Safe>);

    return true;
}

template <typename Safe>
consteval auto check_builtins() -> bool
{
    return check_builtin<Safe, int>() && check_builtin<Safe, unsigned>() && check_builtin<Safe, long long>() &&
           check_builtin<Safe, unsigned long long>() && check_builtin<Safe, std::uint8_t>() &&
           check_builtin<Safe, std::int8_t>() && check_builtin<Safe, bool>() && check_builtin<Safe, double>();
}

template <typename... Safes>
consteval auto check_builtin_table(type_list<Safes...>) -> bool
{
    return (check_builtins<Safes>() && ...);
}

// The int128 types have operators of their own for the built in integers, which is not at issue
static_assert(check_builtin_table(type_list<u8, u16, u32, u64, i8, i16, i32, i64,
                                            sat_u8, sat_i64, strict_u32, basic_i16<wrap_handler>>{}));

// Same type operations still work through a std::reference_wrapper
static_assert(has_add<std::reference_wrapper<u32>, u32> && has_equal<std::reference_wrapper<u32>, u32>);
static_assert(!has_and<std::reference_wrapper<u16>, u32>);

// ------------------------------
// Messages and bounded sources
// ------------------------------

template <typename To, typename From>
void check_message(const From from, const char* message)
{
    try
    {
        static_cast<void>(static_cast<To>(from));
        BOOST_TEST(false);
    }
    catch (const std::domain_error& e)
    {
        BOOST_TEST_CSTR_EQ(e.what(), message);
    }
}

void check_messages()
{
    check_message<u8>(u16{static_cast<std::uint16_t>(256U)}, "Overflow in u16 to u8 conversion");
    check_message<u32>(i32{-1}, "Underflow in i32 to u32 conversion");
    check_message<i8>(i16{static_cast<std::int16_t>(-129)}, "Underflow in i16 to i8 conversion");
    check_message<i64>(u64{UINT64_MAX}, "Overflow in u64 to i64 conversion");
    check_message<sat_i128>(sat_u128{~int128::uint128{0U}}, "Overflow in u128 to i128 conversion");
    check_message<strict_u64>(strict_i128{int128::int128{-1}}, "Underflow in i128 to u64 conversion");
}

// A bounded value still converts through the conversion operator of the bounded type
void check_bounded()
{
    const bounded_uint<0U, 1'000U> value {u16{static_cast<std::uint16_t>(1000U)}};

    BOOST_TEST(static_cast<u32>(value) == u32{1000U});
    BOOST_TEST(static_cast<u16>(value) == u16{static_cast<std::uint16_t>(1000U)});
    BOOST_TEST_THROWS(static_cast<void>(static_cast<u8>(value)), std::domain_error);
}

int main()
{
    check_all(plain_types{});
    check_all(sat_types{});
    check_all(strict_types{});
    check_all(handler_types{});

    check_messages();
    check_bounded();

    return boost::report_errors();
}
