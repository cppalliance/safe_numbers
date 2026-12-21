// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster U-01: a bounded_float takes its basis type, its underlying type, or a class type whose
// implicit conversion is to exactly one of the two. Nothing else converts on the way in.

#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/core/lightweight_test.hpp>

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

#include <bitset>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <vector>

using namespace boost::safe_numbers;

using double_target = bounded_float<0.0, 500.0>;
using float_target = bounded_float<0.0F, 500.0F>;

struct to_double
{
    double value;
    constexpr operator double() const { return value; }
};

struct to_float { constexpr operator float() const { return 2.5F; } };
struct to_long_double { constexpr operator long double() const { return 2.5L; } };
struct to_int { constexpr operator int() const { return 2; } };
struct to_bool { constexpr operator bool() const { return true; } };
struct to_char { constexpr operator char() const { return 'a'; } };
struct double_and_int
{
    constexpr operator double() const { return 1.0; }
    constexpr operator int() const { return 1; }
};
struct explicit_double { constexpr explicit operator double() const { return 1.0; } };

union float_union
{
    float value;
    constexpr operator float() const { return value; }
};

// A conversion operator runs once per construction
struct counting
{
    mutable int calls {0};
    operator double() const { ++calls; return 2.0; }
};

struct templated
{
    template <typename T>
        requires std::is_arithmetic_v<T>
    constexpr operator T() const { return T{}; }
};

enum plain_enum { plain_value = 1 };
enum byte_enum : unsigned char { byte_value = 1 };
enum class scoped_enum { value = 1 };

void test_accepted()
{
    double wide {2.5};
    float narrow {2.5F};

    BOOST_TEST((double_target{2.5} == double_target{f64{2.5}}));
    BOOST_TEST((float_target{2.5F} == float_target{f32{2.5F}}));
    BOOST_TEST((double_target{std::ref(wide)} == double_target{2.5}));
    BOOST_TEST((double_target(std::cref(wide)) == double_target{2.5}));
    BOOST_TEST((float_target{std::ref(narrow)} == float_target{2.5F}));
    BOOST_TEST((double_target{to_double{3.0}} == double_target{3.0}));
    BOOST_TEST((float_target{to_float{}} == float_target{2.5F}));

    wide = 501.0;
    BOOST_TEST_THROWS(static_cast<void>(double_target{std::ref(wide)}), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(double_target{to_double{-1.0}}), std::domain_error);

    BOOST_TEST((float_target{float_union{2.5F}} == float_target{2.5F}));

    const counting counter {};
    BOOST_TEST((double_target{counter} == double_target{2.0}));
    BOOST_TEST_EQ(counter.calls, 1);

    // A conversion function to exactly the underlying type is used, whatever else the class has
    BOOST_TEST((double_target{double_and_int{}} == double_target{1.0}));
    BOOST_TEST((double_target{templated{}} == double_target{0.0}));
    BOOST_TEST((float_target(templated{}) == float_target{0.0F}));

    // A class that converts to the basis itself
    f64 safe_value {2.5};
    f32 narrow_value {2.5F};
    BOOST_TEST((double_target{std::ref(safe_value)} == double_target{2.5}));
    BOOST_TEST((double_target(std::cref(safe_value)) == double_target{2.5}));
    BOOST_TEST((float_target{std::ref(narrow_value)} == float_target{2.5F}));

    safe_value = f64{501.0};
    BOOST_TEST_THROWS(static_cast<void>(double_target{std::ref(safe_value)}), std::domain_error);

    // The bounded integers treat a wrapper of their basis type in the same way
    u8 byte_value {std::uint8_t{44}};
    BOOST_TEST((bounded_uint<0U, 100U>{std::ref(byte_value)} == bounded_uint<0U, 100U>{44}));
}

static_assert(double_target{to_double{3.0}} == double_target{3.0});
static_assert(!std::is_convertible_v<double, double_target>);
static_assert(!std::is_convertible_v<to_double, double_target>);
static_assert(!std::is_convertible_v<std::reference_wrapper<double>, double_target>);
static_assert(std::is_copy_constructible_v<double_target>);

template <typename Argument>
constexpr bool rejected {!std::is_constructible_v<double_target, Argument> &&
                         !std::is_constructible_v<float_target, Argument>};

static_assert(std::is_constructible_v<double_target, templated>);
static_assert(std::is_constructible_v<float_target, templated>);
static_assert(rejected<boost::int128::int128>);
static_assert(rejected<boost::int128::uint128>);
static_assert(rejected<std::reference_wrapper<boost::int128::uint128>>);
static_assert(rejected<bool>);
static_assert(rejected<char>);
static_assert(rejected<int>);
static_assert(rejected<long double>);
static_assert(rejected<plain_enum>);
static_assert(rejected<byte_enum>);
static_assert(rejected<scoped_enum>);
static_assert(rejected<to_long_double>);
static_assert(rejected<to_int>);
static_assert(rejected<to_bool>);
static_assert(rejected<to_char>);
static_assert(std::is_constructible_v<double_target, double_and_int>);
static_assert(!std::is_constructible_v<float_target, double_and_int>);
static_assert(rejected<explicit_double>);
static_assert(rejected<std::reference_wrapper<bool>>);
static_assert(rejected<std::reference_wrapper<int>>);
static_assert(rejected<std::bitset<8>::reference>);
static_assert(rejected<std::vector<bool>::reference>);

// Nested braces do not convert to the underlying type
template <typename Target, typename Argument>
concept nested_brace_constructible = requires(Argument argument) { Target {{argument}}; };

static_assert(!nested_brace_constructible<double_target, bool>);
static_assert(!nested_brace_constructible<double_target, int>);
static_assert(!nested_brace_constructible<double_target, std::reference_wrapper<bool>>);
static_assert(!nested_brace_constructible<float_target, double>);

// Each target takes only its own floating type
static_assert(!std::is_constructible_v<double_target, float>);
static_assert(!std::is_constructible_v<double_target, to_float>);
static_assert(!std::is_constructible_v<double_target, std::reference_wrapper<float>>);
static_assert(!std::is_constructible_v<float_target, double>);
static_assert(!std::is_constructible_v<float_target, to_double>);
static_assert(!std::is_constructible_v<float_target, std::reference_wrapper<double>>);
static_assert(!std::is_constructible_v<double_target, std::reference_wrapper<f32>>);
static_assert(!std::is_constructible_v<float_target, std::reference_wrapper<f64>>);
static_assert(!std::is_constructible_v<double_target, f32>);
static_assert(!std::is_constructible_v<float_target, f64>);

#else

void test_accepted() {}

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

int main()
{
    test_accepted();

    return boost::report_errors();
}
