// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster U-01: a bounded integer built from anything but its own basis or underlying type range
// checks the argument by value, before any narrowing, and throws std::domain_error outside
// [Min, Max]. Floating and character types do not compile.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/core/lightweight_test.hpp>
#include <bitset>
#include <concepts>
#include <cstdint>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;
using signed_wide = boost::int128::int128;
using unsigned_wide = boost::int128::uint128;

// MSVC reports the tail padding of the struct below, which holds an aligned 128-bit integer
#ifdef _MSC_VER
#  pragma warning(disable : 4324)
#endif

// A value of any integer type as sign and magnitude, so that the expected result does not
// depend on the comparison under test
struct exact_value
{
    bool negative;
    unsigned_wide magnitude;
};

constexpr auto operator<(const exact_value lhs, const exact_value rhs) -> bool
{
    if (lhs.negative != rhs.negative)
    {
        return lhs.negative;
    }

    return lhs.negative ? rhs.magnitude < lhs.magnitude : lhs.magnitude < rhs.magnitude;
}

template <typename T>
constexpr bool is_signed_type {static_cast<T>(-1) < static_cast<T>(0)};

template <typename T>
auto to_exact(const T value) -> exact_value
{
    if constexpr (is_signed_type<T>)
    {
        if (value < static_cast<T>(0))
        {
            return {true, unsigned_wide{0U} - static_cast<unsigned_wide>(value)};
        }
    }

    return {false, static_cast<unsigned_wide>(value)};
}

// True when T can hold value
template <typename T>
auto representable(const exact_value value) -> bool
{
    constexpr auto value_bits {static_cast<int>(sizeof(T) * 8U) - (is_signed_type<T> ? 1 : 0)};
    const auto max_magnitude {(~unsigned_wide{0U}) >> (128 - value_bits)};

    if (value.negative)
    {
        return is_signed_type<T> && !(max_magnitude + unsigned_wide{1U} < value.magnitude);
    }

    return !(max_magnitude < value.magnitude);
}

template <typename T>
auto from_exact(const exact_value value) -> T
{
    return static_cast<T>(value.negative ? unsigned_wide{0U} - value.magnitude : value.magnitude);
}

int failures {0};

template <typename Bounded, typename Construct, typename T>
void check_form(const Construct construct, const T argument, const bool inside, const char* form)
{
    using underlying = detail::underlying_type_t<Bounded>;

    bool threw {false};
    bool preserved {false};

    try
    {
        const Bounded result {construct(argument)};
        const auto stored {static_cast<underlying>(static_cast<typename Bounded::basis_type>(result))};
        const auto before {to_exact(argument)};
        const auto after {to_exact(stored)};
        preserved = before.negative == after.negative && before.magnitude == after.magnitude;
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }

    if (inside ? !preserved : !threw)
    {
        ++failures;
        std::cerr << form << ": argument size " << sizeof(T) << (is_signed_type<T> ? " signed" : " unsigned")
                  << ", basis size " << sizeof(underlying) << ", negative " << to_exact(argument).negative
                  << ", magnitude " << static_cast<unsigned long long>(to_exact(argument).magnitude >> 64)
                  << ":" << static_cast<unsigned long long>(to_exact(argument).magnitude) << std::endl;
    }
}

template <typename Bounded, typename T>
void check_argument(const exact_value lo, const exact_value hi, const exact_value candidate)
{
    if (!representable<T>(candidate))
    {
        return;
    }

    volatile bool keep_run_time {true};
    const auto argument {keep_run_time ? from_exact<T>(candidate) : static_cast<T>(0)};
    const auto inside {!(candidate < lo) && !(hi < candidate)};

    check_form<Bounded>([](const T v) { return Bounded(v); }, argument, inside, "parentheses");
    check_form<Bounded>([](const T v) { return Bounded {v}; }, argument, inside, "braces");
    check_form<Bounded>([](const T v) { return static_cast<Bounded>(v); }, argument, inside, "static_cast");
}

constexpr auto up(const exact_value v, const unsigned_wide step) -> exact_value
{
    if (v.negative)
    {
        return step < v.magnitude ? exact_value{true, v.magnitude - step} : exact_value{false, step - v.magnitude};
    }

    return {false, v.magnitude + step};
}

constexpr auto down(const exact_value v, const unsigned_wide step) -> exact_value
{
    if (v.negative)
    {
        return {true, v.magnitude + step};
    }

    return v.magnitude < step ? exact_value{true, step - v.magnitude} : exact_value{false, v.magnitude - step};
}

template <typename Bounded, typename T>
void check_type(const exact_value lo, const exact_value hi)
{
    using underlying = detail::underlying_type_t<Bounded>;
    constexpr auto one {unsigned_wide{1U}};

    const exact_value candidates[] {
        lo, up(lo, one), down(lo, one), hi, down(hi, one), up(hi, one),
        {false, unsigned_wide{0U}}, {true, one}, {true, unsigned_wide{100U}},
        // Type limits of the argument
        {false, (~unsigned_wide{0U}) >> (128 - static_cast<int>(sizeof(T) * 8U) + (is_signed_type<T> ? 1 : 0))},
        {true, one << static_cast<int>(sizeof(T) * 8U - 1U)}
    };

    for (const auto& candidate : candidates)
    {
        check_argument<Bounded, T>(lo, hi, candidate);
    }

    // Values whose low bits fall inside the domain
    if constexpr (sizeof(underlying) < sizeof(unsigned_wide))
    {
        const auto modulus {one << static_cast<int>(sizeof(underlying) * 8U)};

        for (const auto& bound : {lo, hi})
        {
            check_argument<Bounded, T>(lo, hi, up(bound, modulus));
            check_argument<Bounded, T>(lo, hi, down(bound, modulus));
        }
    }
}

template <typename Bounded, typename... Types>
void check_types(const exact_value lo, const exact_value hi)
{
    (check_type<Bounded, Types>(lo, hi), ...);
}

template <typename Bounded>
void check_all(const exact_value lo, const exact_value hi)
{
    check_types<Bounded,
        signed char, short, int, long, long long,
        unsigned char, unsigned short, unsigned int, unsigned long, unsigned long long,
        #ifdef BOOST_INT128_HAS_INT128
        boost::int128::detail::builtin_i128, boost::int128::detail::builtin_u128,
        #endif
        signed_wide, unsigned_wide>(lo, hi);
}

constexpr auto positive(const unsigned_wide magnitude) -> exact_value
{
    return {false, magnitude};
}

constexpr auto negative(const unsigned_wide magnitude) -> exact_value
{
    return {true, magnitude};
}

void test_unsigned_bases()
{
    check_all<bounded_uint<0U, 100U>>(positive(0U), positive(100U));
    check_all<bounded_uint<10U, 200U>>(positive(10U), positive(200U));
    check_all<bounded_uint<0U, 255U>>(positive(0U), positive(255U));
    check_all<bounded_uint<1000U, 60000U>>(positive(1000U), positive(60000U));
    check_all<bounded_uint<0U, 1000U>>(positive(0U), positive(1000U));
    check_all<bounded_uint<100000U, 4000000000U>>(positive(100000U), positive(4000000000U));
    check_all<bounded_uint<0U, UINT32_C(4294967295)>>(positive(0U), positive(UINT32_MAX));
    check_all<bounded_uint<UINT64_C(5000000000), UINT64_C(10000000000000000000)>>(
        positive(UINT64_C(5000000000)), positive(UINT64_C(10000000000000000000)));
    check_all<bounded_uint<0U, UINT64_MAX>>(positive(0U), positive(UINT64_MAX));
    check_all<bounded_uint<unsigned_wide{1U, 0U}, unsigned_wide{5U, 0U}>>(
        positive(unsigned_wide{1U, 0U}), positive(unsigned_wide{5U, 0U}));
    check_all<bounded_uint<unsigned_wide{0U}, unsigned_wide{UINT64_MAX, UINT64_MAX}>>(
        positive(0U), positive(unsigned_wide{UINT64_MAX, UINT64_MAX}));
}

void test_signed_bases()
{
    check_all<bounded_int<-100, 100>>(negative(100U), positive(100U));
    check_all<bounded_int<10, 100>>(positive(10U), positive(100U));
    check_all<bounded_int<-128, 127>>(negative(128U), positive(127U));
    check_all<bounded_int<-1000, 1000>>(negative(1000U), positive(1000U));
    check_all<bounded_int<-100000, 100000>>(negative(100000U), positive(100000U));
    check_all<bounded_int<INT32_MIN, INT32_MAX>>(negative(UINT64_C(2147483648)), positive(INT32_MAX));
    check_all<bounded_int<INT64_C(-5000000000), INT64_C(5000000000)>>(
        negative(UINT64_C(5000000000)), positive(UINT64_C(5000000000)));
    check_all<bounded_int<INT64_MIN, INT64_MAX>>(negative(UINT64_C(9223372036854775808)), positive(INT64_MAX));
    check_all<bounded_int<signed_wide{-64, 0U}, signed_wide{64, 0U}>>(
        negative(unsigned_wide{64U, 0U}), positive(unsigned_wide{64U, 0U}));
}

// A conversion to a wider type keeps the value
void test_conversion_to_wider_types()
{
    BOOST_TEST((static_cast<u16>(bounded_uint<0U, 200U>{200}) == u16{std::uint16_t{200}}));
    BOOST_TEST((static_cast<u64>(bounded_uint<0U, 1000U>{1000}) == u64{UINT64_C(1000)}));
    BOOST_TEST((static_cast<i32>(bounded_int<-100, 100>{-100}) == i32{-100}));
    BOOST_TEST((static_cast<i128>(bounded_int<-1000, 1000>{-1000}) == i128{signed_wide{-1000}}));
}

// Enumerations and class types that convert implicitly to an integer type
enum plain_enum { plain_small = 50, plain_large = 300, plain_negative = -1 };
enum byte_enum : std::uint8_t { byte_small = 50, byte_large = 200 };
enum class scoped_enum { value = 1 };
enum bool_enum : bool { bool_value = true };

struct to_int
{
    int value;
    constexpr operator int() const { return value; }
};

struct to_u8
{
    std::uint8_t value;
    constexpr operator std::uint8_t() const { return value; }
};

struct to_wide
{
    constexpr operator unsigned_wide() const { return unsigned_wide{1U, 50U}; }
};

struct counting
{
    mutable int calls {0};
    operator int() const { ++calls; return 50; }
};

struct rvalue_only
{
    constexpr operator int() && { return 50; }
};

struct to_bool { constexpr operator bool() const { return true; } };
struct to_char { constexpr operator char() const { return 'a'; } };
struct to_double { constexpr operator double() const { return 2.5; } };
struct to_float { constexpr operator float() const { return 2.5F; } };
struct int_and_bool
{
    constexpr operator int() const { return 1; }
    constexpr operator bool() const { return true; }
};
struct explicit_int { constexpr explicit operator int() const { return 1; } };
struct two_integers
{
    constexpr operator int() const { return 1; }
    constexpr operator long() const { return 1; }
};
struct byte_and_int
{
    constexpr operator std::uint8_t() const { return 1; }
    constexpr operator int() const { return 1; }
};
struct integral_template
{
    template <std::integral T>
    constexpr operator T() const { return T{1}; }
};

// A JSON value converts to whatever is asked of it
struct json_like
{
    long long value;

    template <typename T>
        requires std::is_arithmetic_v<T>
    constexpr operator T() const { return static_cast<T>(value); }
};

// For a non const object the narrower function ranks first and would truncate the wider value
// before the check, so these are rejected wherever it can be picked
struct int_or_long_long
{
    long long value;
    constexpr operator int() { return static_cast<int>(value); }
    constexpr operator long long() const { return value; }
};
struct short_or_long_long
{
    long long value;
    constexpr operator short() { return static_cast<short>(value); }
    constexpr operator long long() const { return value; }
};
struct derived_int_or_long_long : int_or_long_long {};
struct lvalue_int
{
    long long value;
    constexpr operator int() & { return static_cast<int>(value); }
    constexpr operator long long() const& { return value; }
};
struct rvalue_int
{
    long long value;
    constexpr operator int() && { return static_cast<int>(value); }
    constexpr operator long long() const& { return value; }
};

struct int_or_volatile_long_long
{
    long long value;
    constexpr operator int() { return static_cast<int>(value); }
    operator const volatile long long&() const { return value; }
};

// Harmless: the explicit function takes no part
struct long_long_or_explicit_double
{
    long long value;
    constexpr operator long long() const { return value; }
    constexpr explicit operator double() const { return 0.5; }
};

// Harmless: every form picks the int128 base
struct derived_signed_wide : signed_wide
{
    using signed_wide::signed_wide;
    constexpr derived_signed_wide(const signed_wide v) : signed_wide {v} {}
};

// The exact underlying type path also converts once
struct counting_byte
{
    mutable int calls {0};
    operator std::uint8_t() const { ++calls; return std::uint8_t{50}; }
};

using byte_target = bounded_uint<0U, 100U>;
using signed_target = bounded_int<-100, 100>;
using wide_target = bounded_uint<unsigned_wide{0U}, unsigned_wide{2U, 0U}>;

void test_indirect_arguments()
{
    BOOST_TEST((byte_target{plain_small} == byte_target{50}));
    BOOST_TEST((byte_target(byte_small) == byte_target{50}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{plain_large}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target(plain_negative)), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<byte_target>(byte_large)), std::domain_error);
    BOOST_TEST((signed_target{plain_negative} == signed_target{-1}));
    BOOST_TEST_THROWS(static_cast<void>(signed_target{byte_large}), std::domain_error);

    BOOST_TEST((byte_target{to_int{100}} == byte_target{100}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target(to_int{300})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target(to_int{-1})), std::domain_error);
    BOOST_TEST((byte_target{to_u8{100}} == byte_target{100}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{to_u8{101}}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target{to_wide{}}), std::domain_error);
    BOOST_TEST((wide_target{to_wide{}} == wide_target{unsigned_wide{1U, 50U}}));

    const counting counter {};
    BOOST_TEST((byte_target{counter} == byte_target{50}));
    BOOST_TEST_EQ(counter.calls, 1);
    BOOST_TEST((signed_target(counter) == signed_target{50}));
    BOOST_TEST_EQ(counter.calls, 2);

    const counting_byte byte_counter {};
    BOOST_TEST((byte_target{byte_counter} == byte_target{50}));
    BOOST_TEST_EQ(byte_counter.calls, 1);

    BOOST_TEST((byte_target{rvalue_only{}} == byte_target{50}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{std::integral_constant<int, 300>{}}), std::domain_error);

    int referenced {300};
    BOOST_TEST_THROWS(static_cast<void>(byte_target(std::ref(referenced))), std::domain_error);
    referenced = 44;
    BOOST_TEST((byte_target{std::cref(referenced)} == byte_target{44}));

    u8 safe_value {std::uint8_t{44}};
    BOOST_TEST((byte_target{std::ref(safe_value)} == byte_target{44}));

    static_assert(!std::is_constructible_v<byte_target, rvalue_only&>);
}

// A bit-field of an integer or enumeration type, const or not, is an argument like any other
struct bit_fields
{
    int wide : 16;
    unsigned narrow : 8;
    std::uint8_t exact : 7;
    std::int8_t signed_exact : 8;
    plain_enum plain : 16;
    byte_enum byte : 8;
};

template <typename Fields>
void check_bit_fields(Fields& inside, Fields& outside)
{
    BOOST_TEST((byte_target{inside.wide} == byte_target{50}));
    BOOST_TEST((byte_target(inside.narrow) == byte_target{50}));
    BOOST_TEST((byte_target{inside.exact} == byte_target{50}));
    BOOST_TEST((signed_target{inside.signed_exact} == signed_target{-50}));
    BOOST_TEST((byte_target{inside.plain} == byte_target{50}));
    BOOST_TEST((byte_target(inside.byte) == byte_target{50}));
    BOOST_TEST((static_cast<signed_target>(inside.plain) == signed_target{50}));
    BOOST_TEST((wide_target{inside.plain} == wide_target{50}));

    BOOST_TEST_THROWS(static_cast<void>(byte_target{outside.wide}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target(outside.narrow)), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target{outside.exact}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(signed_target{outside.signed_exact}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target{outside.plain}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(byte_target(outside.byte)), std::domain_error);
}

void test_bit_field_arguments()
{
    bit_fields inside {50, 50U, 50U, -50, plain_small, byte_small};
    bit_fields outside {300, 200U, 101U, -101, plain_large, byte_large};
    const bit_fields const_inside {inside};
    const bit_fields const_outside {outside};

    check_bit_fields(inside, outside);
    check_bit_fields(const_inside, const_outside);
}

// Members that cannot bind to a reference: an enumeration argument is taken by value
#pragma pack(push, 1)
struct packed_fields
{
    char padding;
    plain_enum member;
};
#pragma pack(pop)

struct class_constant
{
    static const plain_enum value = plain_small;
};

void test_unbindable_members()
{
    const packed_fields packed {'x', plain_small};
    BOOST_TEST((byte_target{packed.member} == byte_target{50}));
    BOOST_TEST((signed_target(packed.member) == signed_target{50}));
    BOOST_TEST((byte_target{class_constant::value} == byte_target{50}));
    BOOST_TEST((signed_target(class_constant::value) == signed_target{50}));
}

// Where only the wider function can be called, its value is the one checked
template <typename Wide>
void check_const_source()
{
    const Wide inside {{50}};
    const Wide outside {{(1LL << 32) + 50}};

    BOOST_TEST((byte_target{inside} == byte_target{50}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{outside}), std::domain_error);
}

void test_wider_conversions()
{
    check_const_source<int_or_long_long>();
    check_const_source<short_or_long_long>();

    const long_long_or_explicit_double harmless {50};
    BOOST_TEST((byte_target{harmless} == byte_target{50}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{long_long_or_explicit_double{(1LL << 32) + 50}}), std::domain_error);

    const derived_signed_wide derived {signed_wide{50}};
    BOOST_TEST((byte_target{derived} == byte_target{50}));
    BOOST_TEST((signed_target(derived) == signed_target{50}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{derived_signed_wide{signed_wide{1, 50U}}}), std::domain_error);

    const lvalue_int inside {50};
    const rvalue_int outside {(1LL << 32) + 50};
    BOOST_TEST((byte_target{inside} == byte_target{50}));
    BOOST_TEST_THROWS(static_cast<void>(byte_target{outside}), std::domain_error);
}

// Constant evaluation: inside the domain it converts, outside it is not a constant expression
template <typename Bounded, auto Value>
struct construction_probe
{
    static constexpr auto call() -> int
    {
        static_cast<void>(Bounded{Value});
        return 0;
    }
};

template <typename Bounded, auto Value>
concept constant_evaluable = requires { typename std::integral_constant<int, (construction_probe<Bounded, Value>::call())>; };

static_assert(constant_evaluable<byte_target, 100>);
static_assert(constant_evaluable<byte_target, 0LL>);
static_assert(!constant_evaluable<byte_target, 101>);
static_assert(!constant_evaluable<byte_target, 300>);
static_assert(!constant_evaluable<byte_target, -1>);
static_assert(!constant_evaluable<byte_target, UINT64_C(4294967297)>);
static_assert(!constant_evaluable<bounded_uint<0U, 1000U>, 65636>);
static_assert(!constant_evaluable<bounded_uint<0U, 255U>, -1>);
static_assert(constant_evaluable<signed_target, -100>);
static_assert(constant_evaluable<signed_target, 100U>);
static_assert(!constant_evaluable<signed_target, 101U>);
static_assert(!constant_evaluable<signed_target, 200>);
static_assert(!constant_evaluable<signed_target, UINT64_MAX>);
static_assert(constant_evaluable<byte_target, plain_small>);
static_assert(!constant_evaluable<byte_target, plain_large>);
static_assert(constant_evaluable<byte_target, std::integral_constant<int, 7>{}>);
static_assert(!constant_evaluable<byte_target, to_int{-1}>);
static_assert(byte_target{100U} == byte_target{std::uint8_t{100}});

// Explicit only, and never noexcept when the value has to be checked
template <typename Target, typename Argument>
constexpr bool explicit_only {std::is_constructible_v<Target, Argument> && !std::is_convertible_v<Argument, Target> &&
                              !std::is_nothrow_constructible_v<Target, Argument>};

static_assert(explicit_only<byte_target, std::uint8_t>);
static_assert(explicit_only<byte_target, int>);
static_assert(explicit_only<byte_target, long long>);
static_assert(explicit_only<byte_target, unsigned_wide>);
static_assert(explicit_only<byte_target, signed_wide>);
static_assert(explicit_only<byte_target, plain_enum>);
static_assert(explicit_only<byte_target, to_int>);
static_assert(explicit_only<signed_target, unsigned>);
static_assert(explicit_only<signed_target, byte_enum>);
static_assert(explicit_only<wide_target, int>);
static_assert(explicit_only<wide_target, to_int>);

// Rejected arguments
template <typename Argument>
constexpr bool rejected {!std::is_constructible_v<byte_target, Argument> &&
                         !std::is_constructible_v<signed_target, Argument> &&
                         !std::is_constructible_v<wide_target, Argument>};

static_assert(rejected<float>);
static_assert(rejected<double>);
static_assert(rejected<long double>);
static_assert(rejected<char>);
static_assert(rejected<const char>);
static_assert(rejected<wchar_t>);
static_assert(rejected<char8_t>);
static_assert(rejected<char16_t>);
static_assert(rejected<char32_t>);
static_assert(rejected<to_bool>);
static_assert(rejected<to_char>);
static_assert(rejected<to_double>);
static_assert(rejected<to_float>);
static_assert(rejected<int_and_bool>);
static_assert(rejected<explicit_int>);
static_assert(rejected<two_integers>);
// Such a class may truncate its value before the range check sees it, so the caller names the type
static_assert(rejected<byte_and_int>);
static_assert(rejected<integral_template>);
static_assert(rejected<json_like>);
static_assert(rejected<std::reference_wrapper<float>>);
static_assert(rejected<scoped_enum>);
static_assert(rejected<bool_enum>);
static_assert(rejected<std::integral_constant<bool, true>>);
static_assert(rejected<std::integral_constant<char, 'a'>>);
static_assert(rejected<std::reference_wrapper<bool>>);
static_assert(rejected<std::reference_wrapper<double>>);
static_assert(rejected<std::reference_wrapper<char>>);
static_assert(rejected<std::bitset<8>::reference>);
static_assert(rejected<std::vector<bool>::reference>);
static_assert(rejected<f32>);
static_assert(rejected<f64>);
static_assert(rejected<int*>);

// Offering a wider conversion: rejected where the narrower function can be picked, checked where
// only the wider one can be called
template <typename Argument>
constexpr bool all_targets {std::is_constructible_v<byte_target, Argument> &&
                            std::is_constructible_v<signed_target, Argument> &&
                            std::is_constructible_v<wide_target, Argument>};

static_assert(rejected<int_or_long_long&>);
static_assert(rejected<int_or_long_long>);
static_assert(all_targets<const int_or_long_long&>);
static_assert(rejected<short_or_long_long&>);
static_assert(rejected<short_or_long_long>);
static_assert(all_targets<const short_or_long_long&>);
static_assert(rejected<derived_int_or_long_long&>);
static_assert(rejected<derived_int_or_long_long>);
static_assert(all_targets<const derived_int_or_long_long&>);
static_assert(rejected<int_or_volatile_long_long&>);
static_assert(rejected<int_or_volatile_long_long>);
static_assert(all_targets<long_long_or_explicit_double&>);
static_assert(all_targets<derived_signed_wide&>);
static_assert(rejected<lvalue_int&>);
static_assert(all_targets<lvalue_int>);
static_assert(all_targets<const lvalue_int&>);
static_assert(all_targets<rvalue_int&>);
static_assert(rejected<rvalue_int>);
static_assert(all_targets<const rvalue_int&>);

#if defined(__clang__) && defined(__BITINT_MAXWIDTH__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wbit-int-extension"
static_assert(rejected<_BitInt(8)>);
static_assert(rejected<unsigned _BitInt(8)>);
#  pragma clang diagnostic pop
#endif

// Nested braces do not convert to the underlying type
template <typename Target, typename Argument>
concept nested_brace_constructible = requires(Argument argument) { Target {{argument}}; };

static_assert(!nested_brace_constructible<byte_target, bool>);
static_assert(!nested_brace_constructible<byte_target, char>);
static_assert(!nested_brace_constructible<byte_target, int>);
static_assert(!nested_brace_constructible<byte_target, std::reference_wrapper<bool>>);
static_assert(!nested_brace_constructible<signed_target, bool>);
static_assert(!nested_brace_constructible<signed_target, std::vector<bool>::reference>);

// Construction from another scalar safe type is what it was: only the basis type of the target
static_assert(std::is_constructible_v<byte_target, u8>);
static_assert(!std::is_constructible_v<byte_target, u16>);
static_assert(!std::is_constructible_v<byte_target, u32>);
static_assert(!std::is_constructible_v<byte_target, i8>);
static_assert(std::is_constructible_v<signed_target, i8>);
static_assert(!std::is_constructible_v<signed_target, i16>);
static_assert(!std::is_constructible_v<signed_target, u8>);
static_assert(std::is_copy_constructible_v<byte_target>);

// A class that converts to the bounded type or to its basis type keeps that conversion
template <typename Own>
struct int_or_own
{
    Own value;

    constexpr operator int() const noexcept { return 44; }
    constexpr operator Own() const noexcept { return value; }
};

struct derived_from_basis : u8
{
    constexpr derived_from_basis() noexcept : u8{static_cast<std::uint8_t>(90U)} {}

    constexpr operator int() const noexcept { return 44; }
};

template <typename Bounded, typename Own>
void check_own_conversion(const Own value, const Bounded expected)
{
    int_or_own<Own> source {value};
    const int_or_own<Own> constant {value};

    BOOST_TEST(Bounded(source) == expected);
    BOOST_TEST(Bounded(constant) == expected);
    BOOST_TEST(Bounded{source} == expected);
    BOOST_TEST(Bounded{constant} == expected);
    BOOST_TEST(static_cast<Bounded>(int_or_own<Own>{value}) == expected);
}

// The bounds of the base are not the bounds of the target
struct derived_from_percent : bounded_uint<0U, 100U>
{
    constexpr derived_from_percent() : bounded_uint<0U, 100U>{u8{static_cast<std::uint8_t>(90U)}} {}

    constexpr operator int() const noexcept { return 44; }
};

// An explicit conversion function to the bounded type itself is used through the copy constructor
template <typename Own>
struct int_or_explicit
{
    Own value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator Own() const noexcept { return value; }
};

template <typename Own>
struct int_or_explicit_nonconst
{
    Own value;

    constexpr operator int() const noexcept { return 44; }
    constexpr explicit operator Own() noexcept { return value; }
};

template <typename Own>
struct int_or_explicit_template
{
    Own value;

    constexpr operator int() const noexcept { return 44; }

    template <typename U>
        requires std::is_same_v<U, Own>
    constexpr explicit operator U() const noexcept { return value; }
};

using wide_bounds = bounded_uint<unsigned_wide{0U}, unsigned_wide{2U, 0U}>;

struct derived_from_wide_bounds : wide_bounds
{
    constexpr derived_from_wide_bounds() : wide_bounds{u128{unsigned_wide{90U}}} {}

    constexpr operator int() const noexcept { return 44; }
};

template <typename Bounded>
void check_explicit_conversion(const Bounded expected, const Bounded from_int)
{
    int_or_explicit<Bounded> source {expected};
    const int_or_explicit<Bounded> constant {expected};
    int_or_explicit_nonconst<Bounded> mutable_source {expected};
    const int_or_explicit_nonconst<Bounded> fixed_source {expected};

    BOOST_TEST(Bounded(source) == expected);
    BOOST_TEST(Bounded{source} == expected);
    BOOST_TEST(Bounded(constant) == expected);
    BOOST_TEST(Bounded{constant} == expected);
    BOOST_TEST(static_cast<Bounded>(int_or_explicit<Bounded>{expected}) == expected);

    BOOST_TEST(Bounded{mutable_source} == expected);
    BOOST_TEST(Bounded{fixed_source} == from_int);

    BOOST_TEST(Bounded{int_or_explicit_template<Bounded>{expected}} == expected);
}

struct stored_int_or_explicit_u8
{
    int number;
    u8 value;

    constexpr operator int() const noexcept { return number; }
    constexpr explicit operator u8() const noexcept { return value; }
};

// An explicit conversion to basis_type is not one the basis_type constructor can use
void test_explicit_conversions()
{
    using percent = bounded_uint<0U, 100U>;
    using wide_signed = bounded_int<-5'000'000'000LL, 5'000'000'000LL>;

    check_explicit_conversion(percent{u8{static_cast<std::uint8_t>(90U)}},
                              percent{u8{static_cast<std::uint8_t>(44U)}});
    check_explicit_conversion(wide_signed{i64{std::int64_t{4294967340LL}}}, wide_signed{i64{std::int64_t{44}}});

    const u8 ninety {static_cast<std::uint8_t>(90U)};
    BOOST_TEST(percent{int_or_explicit<u8>{ninety}} == percent{u8{static_cast<std::uint8_t>(44U)}});
    // Read through volatile, so that MSVC does not see that the construction always throws (C4702)
    const volatile int below {44};
    const stored_int_or_explicit_u8 under {below, ninety};
    BOOST_TEST_THROWS(static_cast<void>(bounded_uint<50U, 100U>{under}), std::domain_error);
}

void test_own_conversions()
{
    using percent = bounded_uint<0U, 100U>;
    using wide_signed = bounded_int<-5'000'000'000LL, 5'000'000'000LL>;
    using small_signed = bounded_int<-100, 100>;

    const percent ninety {u8{static_cast<std::uint8_t>(90U)}};
    const wide_signed large {i64{std::int64_t{4294967340LL}}};
    const small_signed low {i8{static_cast<std::int8_t>(-90)}};

    check_own_conversion(ninety, ninety);
    check_own_conversion(u8{static_cast<std::uint8_t>(90U)}, ninety);
    check_own_conversion(large, large);
    check_own_conversion(i64{std::int64_t{4294967340LL}}, large);
    check_own_conversion(low, low);
    check_own_conversion(i8{static_cast<std::int8_t>(-90)}, low);

    BOOST_TEST(percent{derived_from_basis{}} == ninety);
    BOOST_TEST((bounded_uint<0U, 1'000U>{derived_from_percent{}} ==
                bounded_uint<0U, 1'000U>{u16{static_cast<std::uint16_t>(90U)}}));
    BOOST_TEST((u128{derived_from_wide_bounds{}} == u128{unsigned_wide{90U}}));
    BOOST_TEST((u32{derived_from_wide_bounds{}} == u32{std::uint32_t{90U}}));

    // The basis type is still checked against the bounds
    const int_or_own<u8> over {u8{static_cast<std::uint8_t>(200U)}};
    BOOST_TEST_THROWS(static_cast<void>(percent{over}), std::domain_error);

    std::uint8_t raw {90U};
    u8 wrapped {raw};
    BOOST_TEST(percent{std::ref(wrapped)} == ninety);
    BOOST_TEST(percent(std::cref(wrapped)) == ninety);
    static_assert(!std::is_constructible_v<bounded_uint<0U, 1'000U>, std::reference_wrapper<u8>>);
}

int main()
{
    test_unsigned_bases();
    test_signed_bases();
    test_conversion_to_wider_types();
    test_indirect_arguments();
    test_bit_field_arguments();
    test_unbindable_members();
    test_wider_conversions();
    test_own_conversions();
    test_explicit_conversions();

    BOOST_TEST_EQ(failures, 0);

    return boost::report_errors();
}
