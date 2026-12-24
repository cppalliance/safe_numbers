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

// A JSON value converts to whatever is asked of it
struct json_like
{
    double value;

    template <typename T>
        requires std::is_arithmetic_v<T>
    constexpr operator T() const { return static_cast<T>(value); }
};

// For a non const object the narrower function ranks first and would hide the wider value
struct float_or_double
{
    constexpr operator float() { return 1.0F; }
    constexpr operator double() const { return 1e39; }
};
struct derived_float_or_double : float_or_double {};
struct lvalue_float
{
    constexpr operator float() & { return 1.0F; }
    constexpr operator double() const& { return 2.0; }
};
struct rvalue_float
{
    constexpr operator float() && { return 1.0F; }
    constexpr operator double() const& { return 2.0; }
};
struct float_or_explicit_double
{
    constexpr operator float() const { return 1.0F; }
    constexpr explicit operator double() const { return 1e39; }
};
struct double_or_long_double
{
    constexpr operator double() { return 1.0; }
    constexpr operator long double() const { return 2.0L; }
};

struct float_or_volatile_double
{
    double wide {1e39};
    constexpr operator float() { return 1.0F; }
    operator const volatile double&() const { return wide; }
};
// Harmless: the only conversion, whatever its spelling
struct volatile_float_ref
{
    float value {2.0F};
    operator const volatile float&() const { return value; }
};
struct float_or_explicit_short
{
    constexpr operator float() const { return 3.0F; }
    constexpr explicit operator short() const { return 4; }
};

// An integer conversion counts in the same way, whatever its width: no floating type is taken
// to hold the values of an integer type
struct float_or_int
{
    constexpr operator float() { return 16777216.0F; }
    constexpr operator int() const { return 16777217; }
};
struct double_or_long_long
{
    constexpr operator double() { return 1.0; }
    constexpr operator long long() const { return 2LL; }
};
struct float_or_short
{
    constexpr operator float() { return 3.0F; }
    constexpr operator short() const { return 3; }
};
struct double_or_int
{
    constexpr operator double() { return 4.0; }
    constexpr operator int() const { return 4; }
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

void test_wider_conversions()
{
    // An explicit conversion function takes no part
    const float_or_explicit_double explicit_wide {};
    float_or_explicit_short explicit_short {};
    BOOST_TEST((float_target{explicit_wide} == float_target{1.0F}));
    BOOST_TEST((float_target(explicit_short) == float_target{3.0F}));
    const volatile_float_ref reference {};
    BOOST_TEST((float_target{reference} == float_target{2.0F}));

    // Only the double function can be called on a const object, and its value is checked
    const float_or_double constant {};
    BOOST_TEST_THROWS(static_cast<void>(double_target{constant}), std::domain_error);

    const lvalue_float lvalue {};
    BOOST_TEST((double_target{lvalue} == double_target{2.0}));
}

// A class that converts to the bounded float or to its basis type keeps that conversion
template <typename Own, typename Arithmetic>
struct arithmetic_or_own
{
    Own value;

    constexpr operator Arithmetic() const { return static_cast<Arithmetic>(1.0F); }
    constexpr operator Own() const { return value; }
};

template <typename Target, typename Arithmetic, typename Own>
void check_own_conversion(const Own value, const Target expected)
{
    arithmetic_or_own<Own, Arithmetic> source {value};
    const arithmetic_or_own<Own, Arithmetic> constant {value};

    BOOST_TEST((Target(source) == expected));
    BOOST_TEST((Target(constant) == expected));
    BOOST_TEST((Target{source} == expected));
    BOOST_TEST((Target{constant} == expected));
}

// A class derived from a library type is one, so its own conversion is not used
struct derived_from_f32 : f32
{
    constexpr derived_from_f32() : f32{9.0F} {}

    constexpr operator double() const { return 44.0; }
};

struct derived_from_f64 : f64
{
    constexpr derived_from_f64() : f64{9.0} {}

    constexpr operator float() const { return 44.0F; }
};

struct derived_from_bounded_float : float_target
{
    constexpr derived_from_bounded_float() : float_target{9.0F} {}

    constexpr operator double() const { return 44.0; }
};

struct derived_from_f64_with_int : f64
{
    constexpr derived_from_f64_with_int() : f64{9.0} {}

    constexpr operator int() const { return 44; }
};

// No conversion of its own: the value of the base is what arrives
struct plain_from_f64 : f64
{
    constexpr plain_from_f64() : f64{9.0} {}
};

struct plain_from_bounded_float : float_target
{
    constexpr plain_from_bounded_float() : float_target{9.0F} {}
};

static_assert(!std::is_constructible_v<double_target, derived_from_f32>);
static_assert(!std::is_constructible_v<double_target, const derived_from_f32&>);
static_assert(!std::is_constructible_v<float_target, derived_from_f64>);
static_assert(!std::is_constructible_v<float_target, const derived_from_f64&>);
static_assert(!std::is_constructible_v<u8, derived_from_f64_with_int>);
static_assert(!std::is_constructible_v<bounded_uint<0U, 100U>, derived_from_f64_with_int&>);

void test_derived_classes()
{
    derived_from_bounded_float source {};
    const derived_from_bounded_float constant {};

    BOOST_TEST((double_target(source) == double_target{9.0}));
    BOOST_TEST((double_target(constant) == double_target{9.0}));
    BOOST_TEST((double_target{source} == double_target{9.0}));
    BOOST_TEST((double_target{derived_from_bounded_float{}} == double_target{9.0}));
    // Named objects: for a temporary, MSVC takes the deleted float_basis(T)
    const derived_from_f64 derived {};
    const plain_from_f64 plain {};
    BOOST_TEST((double_target{derived} == double_target{9.0}));
    BOOST_TEST((double_target{plain} == double_target{9.0}));
    BOOST_TEST((double_target{plain_from_bounded_float{}} == double_target{9.0}));
}

// An explicit conversion function to the bounded float itself is used through the copy constructor
template <typename Own, typename Arithmetic>
struct arithmetic_or_explicit
{
    Own value;

    constexpr operator Arithmetic() const { return static_cast<Arithmetic>(1.0F); }
    constexpr explicit operator Own() const { return value; }
};

template <typename Own, typename Arithmetic>
struct arithmetic_or_explicit_nonconst
{
    Own value;

    constexpr operator Arithmetic() const { return static_cast<Arithmetic>(1.0F); }
    constexpr explicit operator Own() { return value; }
};

template <typename Target, typename Arithmetic>
void check_explicit_conversion(const Target expected)
{
    arithmetic_or_explicit<Target, Arithmetic> source {expected};
    const arithmetic_or_explicit<Target, Arithmetic> constant {expected};
    arithmetic_or_explicit_nonconst<Target, Arithmetic> mutable_source {expected};
    const arithmetic_or_explicit_nonconst<Target, Arithmetic> fixed_source {expected};

    BOOST_TEST((Target(source) == expected));
    BOOST_TEST((Target{source} == expected));
    BOOST_TEST((Target(constant) == expected));
    BOOST_TEST((Target{constant} == expected));
    BOOST_TEST((Target{mutable_source} == expected));
    BOOST_TEST((Target{fixed_source} == Target{static_cast<Arithmetic>(1.0F)}));
}

void test_explicit_conversions()
{
    check_explicit_conversion<float_target, float>(float_target{2.0F});
    check_explicit_conversion<double_target, double>(double_target{2.0});

    // An explicit conversion to basis_type is not one the basis_type constructor can use
    const arithmetic_or_explicit<f64, double> basis {f64{2.0}};
    BOOST_TEST((double_target{basis} == double_target{1.0}));
}

void test_own_conversions()
{
    check_own_conversion<float_target, float>(float_target{2.0F}, float_target{2.0F});
    check_own_conversion<float_target, float>(f32{2.0F}, float_target{2.0F});
    check_own_conversion<double_target, double>(double_target{2.0}, double_target{2.0});
    check_own_conversion<double_target, double>(f64{2.0}, double_target{2.0});
}

static_assert(double_target{to_double{3.0}} == double_target{3.0});
static_assert(!std::is_convertible_v<double, double_target>);
static_assert(!std::is_convertible_v<to_double, double_target>);
static_assert(!std::is_convertible_v<std::reference_wrapper<double>, double_target>);
static_assert(std::is_copy_constructible_v<double_target>);

template <typename Argument>
constexpr bool rejected {!std::is_constructible_v<double_target, Argument> &&
                         !std::is_constructible_v<float_target, Argument>};

// Only a volatile object selects the wider function
struct float_or_cv_double
{
    operator float() const;
    operator double() const volatile;
};

struct float_or_volatile_member_double
{
    operator float();
    operator double() volatile;
};

static_assert(rejected<float_or_cv_double&> && rejected<float_or_cv_double> && rejected<const float_or_cv_double&>);
static_assert(rejected<float_or_volatile_member_double&> && rejected<float_or_volatile_member_double>);

// A class with several conversions may round before the range check, so the caller names the type
static_assert(rejected<float_or_double&>);
static_assert(rejected<float_or_double>);
static_assert(rejected<derived_float_or_double&>);
static_assert(rejected<derived_float_or_double>);
static_assert(!std::is_constructible_v<float_target, const float_or_double&>);
static_assert(!std::is_constructible_v<float_target, const float_or_double&&>);
static_assert(!std::is_constructible_v<float_target, const derived_float_or_double&>);
static_assert(std::is_constructible_v<double_target, const float_or_double&>);
static_assert(rejected<lvalue_float&>);
static_assert(std::is_constructible_v<double_target, lvalue_float>);
static_assert(std::is_constructible_v<double_target, const lvalue_float&>);
static_assert(!std::is_constructible_v<float_target, lvalue_float>);
static_assert(rejected<rvalue_float>);
static_assert(std::is_constructible_v<double_target, rvalue_float&>);
static_assert(std::is_constructible_v<float_target, float_or_explicit_double&>);
static_assert(std::is_constructible_v<float_target, float_or_explicit_double>);
static_assert(!std::is_constructible_v<double_target, float_or_explicit_double&>);
static_assert(std::is_constructible_v<float_target, const float_or_explicit_short&>);
static_assert(rejected<float_or_volatile_double&>);
static_assert(rejected<float_or_volatile_double>);
static_assert(!std::is_constructible_v<float_target, const float_or_volatile_double&>);
static_assert(rejected<volatile float_or_double&>);

// A conversion to a class derived from the basis type can not build the basis type, whose deleted
// constructor takes it, but the plain float conversion beside it must not be used either
struct f32_child : f32
{
    explicit constexpr f32_child(const f32 value) noexcept : f32 {value} {}
};

struct float_or_f32_child
{
    constexpr operator float() const noexcept { return 44.0F; }
    constexpr operator f32_child() const noexcept { return f32_child{f32{9.0F}}; }
};

// MSVC does build the basis type from f32_child, so there the class works, with that value
#if defined(_MSC_VER) && !defined(__clang__)
static_assert(float_target{float_or_f32_child{}} == float_target{9.0F});
#else
static_assert(!std::is_constructible_v<float_target, float_or_f32_child>);
static_assert(!std::is_constructible_v<float_target, const float_or_f32_child&>);
#endif
static_assert(rejected<double_or_long_double&>);
static_assert(rejected<double_or_long_double>);
static_assert(rejected<float_or_int&>);
static_assert(rejected<float_or_int>);
static_assert(rejected<double_or_long_long&>);
static_assert(rejected<double_or_long_long>);
static_assert(rejected<float_or_short&>);
static_assert(rejected<float_or_short>);
static_assert(rejected<const float_or_short&>);
static_assert(rejected<double_or_int&>);
static_assert(rejected<double_or_int>);
static_assert(rejected<const double_or_int&>);
static_assert(rejected<templated>);
static_assert(rejected<json_like>);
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
// The same: several conversions
static_assert(rejected<double_and_int>);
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

int main()
{
    test_explicit_conversions();
    test_derived_classes();
    test_own_conversions();
    test_accepted();
    test_wider_conversions();

    return boost::report_errors();
}

#else

// Clang before 18 has no floating point template arguments
int main() {}

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
