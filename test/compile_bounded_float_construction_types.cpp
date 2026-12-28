// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// bounded_float is constructible from its underlying type, its basis and another bounded_float,
// and from no other arithmetic or enumeration type.

#include <boost/safe_numbers/detail/config.hpp>

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

#include <boost/safe_numbers.hpp>
#include <functional>
#include <type_traits>

using namespace boost::safe_numbers;

enum unscoped
{
    zero
};

template <typename T, typename... Sources>
constexpr auto constructible_from_none() -> bool
{
    return (!std::is_constructible_v<T, Sources> && ...);
}

using narrow = bounded_float<0.0F, 10.0F>;
using wide = bounded_float<0.0, 10.0>;

static_assert(std::is_constructible_v<narrow, float>);
static_assert(std::is_constructible_v<narrow, f32>);
static_assert(std::is_constructible_v<narrow, std::reference_wrapper<float>>);
static_assert(std::is_constructible_v<narrow, narrow>);
static_assert(std::is_constructible_v<narrow, bounded_float<1.0F, 2.0F>>);
static_assert(std::is_constructible_v<wide, double>);
static_assert(std::is_constructible_v<wide, f64>);
static_assert(std::is_constructible_v<wide, wide>);
static_assert(std::is_constructible_v<wide, narrow>);

// The int128 types convert implicitly to the floating types
static_assert(constructible_from_none<narrow, boost::int128::int128, boost::int128::uint128>());
static_assert(constructible_from_none<wide, boost::int128::int128, boost::int128::uint128>());
static_assert(constructible_from_none<narrow, boost::int128::uint128&, std::reference_wrapper<boost::int128::uint128>>());

// A union converts as a class does
union float_union
{
    float value;
    constexpr operator float() const { return value; }
};

static_assert(std::is_constructible_v<narrow, float_union>);
static_assert(!std::is_constructible_v<wide, float_union>);

// A class that converts to the basis itself, and no other basis
static_assert(std::is_constructible_v<narrow, std::reference_wrapper<f32>>);
static_assert(std::is_constructible_v<wide, std::reference_wrapper<f64>>);
static_assert(!std::is_constructible_v<narrow, std::reference_wrapper<f64>>);
static_assert(!std::is_constructible_v<wide, std::reference_wrapper<f32>>);

static_assert(constructible_from_none<narrow, bool, char, signed char, unsigned char, wchar_t, char8_t, char16_t,
                                      char32_t, short, unsigned short, int, unsigned, long, unsigned long, long long,
                                      unsigned long long, double, long double, unscoped, f64>());
static_assert(constructible_from_none<wide, bool, char, int, unsigned long long, float, long double, unscoped, f32>());

#ifdef __SIZEOF_INT128__
static_assert(constructible_from_none<narrow, __int128, unsigned __int128>());
static_assert(constructible_from_none<wide, __int128, unsigned __int128>());
#endif

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

int main()
{
    return 0;
}
