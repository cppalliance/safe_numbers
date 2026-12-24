// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster U-01: f32 and f64 take exactly float and double. Nothing converts to the basis type on
// the way in, in any spelling: ({x}) and {{x}} included.

#include <boost/safe_numbers/floats.hpp>
#include <boost/core/lightweight_test.hpp>
#include <functional>
#include <type_traits>

using namespace boost::safe_numbers;

struct to_float { constexpr operator float() const { return 2.5F; } };
struct to_double { constexpr operator double() const { return 2.5; } };

enum unscoped { unscoped_value = 1 };

// is_constructible cannot express a braced argument
template <typename Target, typename Argument>
concept braced_paren_constructible = requires(Argument argument) { Target({argument}); };

template <typename Target, typename Argument>
concept nested_brace_constructible = requires(Argument argument) { Target {{argument}}; };

template <typename Argument>
constexpr bool rejected {!std::is_constructible_v<f32, Argument> && !std::is_constructible_v<f64, Argument> &&
                         !braced_paren_constructible<f32, Argument> && !braced_paren_constructible<f64, Argument> &&
                         !nested_brace_constructible<f32, Argument> && !nested_brace_constructible<f64, Argument>};

static_assert(rejected<bool>);
static_assert(rejected<char>);
static_assert(rejected<int>);
static_assert(rejected<long long>);
static_assert(rejected<long double>);
static_assert(rejected<unscoped>);
static_assert(rejected<boost::int128::int128>);
static_assert(rejected<boost::int128::uint128>);
static_assert(rejected<std::true_type>);
static_assert(rejected<std::integral_constant<int, 1>>);
static_assert(rejected<to_float>);
static_assert(rejected<to_double>);
static_assert(rejected<std::reference_wrapper<float>>);
static_assert(rejected<std::reference_wrapper<double>>);

// Each type takes only its own basis
template <typename Target, typename Argument>
constexpr bool rejects {!std::is_constructible_v<Target, Argument> &&
                        !braced_paren_constructible<Target, Argument> &&
                        !nested_brace_constructible<Target, Argument>};

static_assert(rejects<f32, double>);
static_assert(rejects<f64, float>);

static_assert(std::is_constructible_v<f32, float>);
static_assert(std::is_constructible_v<f64, double>);
static_assert(std::is_constructible_v<f32, const float&>);
static_assert(std::is_constructible_v<f64, volatile double&>);
static_assert(!std::is_convertible_v<float, f32>);
static_assert(!std::is_convertible_v<double, f64>);
static_assert(std::is_nothrow_constructible_v<f32, float>);
static_assert(static_cast<float>(f32 {1.5F}) <= 1.5F && static_cast<float>(f32 {1.5F}) >= 1.5F);

int main()
{
    const float narrow {1.5F};
    double wide {2.5};

    BOOST_TEST((f32 {narrow} == f32(narrow)));
    BOOST_TEST((f64 {wide} == static_cast<f64>(wide)));
    BOOST_TEST((f32 {} == f32 {0.0F}));
    BOOST_TEST((f64 {} == f64 {0.0}));
    BOOST_TEST((f32({}) == f32 {0.0F}));
    BOOST_TEST((f64({}) == f64 {0.0}));

    return boost::report_errors();
}
