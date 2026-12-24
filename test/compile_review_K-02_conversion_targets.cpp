// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// This test MUST COMPILE.
//
// Cluster K-02 (S1): the conversion targets and the bound types of the safe integers are the
// standard integer types of the matching signedness and the 128-bit types, by type. bool, the
// character types, the floating types and _BitInt are not among them. Findings L03-F1-03,
// L06-F3-02, L03-F4-02, L10-F4-01, L03-F4-05. Contract C.CONV.TARGETS.1 (Q-05).

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <type_traits>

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
namespace detail = boost::safe_numbers::detail;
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

using excluded_types = type_list<bool, char, wchar_t, char8_t, char16_t, char32_t, float, double, long double
    #ifdef TEST_HAS_BITINT
    , unsigned _BitInt(7), _BitInt(7), unsigned _BitInt(32), _BitInt(32)
    #endif
    >;

#ifdef BOOST_INT128_HAS_INT128
using unsigned_types = type_list<unsigned char, unsigned short, unsigned, unsigned long, unsigned long long,
                                 int128::uint128, int128::detail::builtin_u128>;
using signed_types = type_list<signed char, short, int, long, long long, int128::int128, int128::detail::builtin_i128>;
#else
using unsigned_types = type_list<unsigned char, unsigned short, unsigned, unsigned long, unsigned long long, int128::uint128>;
using signed_types = type_list<signed char, short, int, long, long long, int128::int128>;
#endif

// The template arguments of a failed assertion name the pair
template <typename Target, typename Source>
struct expect_rejected
{
    static_assert(!std::is_constructible_v<Target, Source>);
    static_assert(!std::is_convertible_v<Source, Target>);
};

template <typename Target, typename Source>
struct expect_explicit
{
    static_assert(std::is_constructible_v<Target, Source>);
    static_assert(!std::is_convertible_v<Source, Target>);
};

template <typename Source, typename... Targets>
consteval auto check_rejected(type_list<Targets...>) -> bool
{
    static_cast<void>((sizeof(expect_rejected<Targets, Source>) + ...));
    return true;
}

template <typename Source, typename... Targets>
consteval auto check_explicit(type_list<Targets...>) -> bool
{
    static_cast<void>((sizeof(expect_explicit<Targets, Source>) + ...));
    return true;
}

// The contextual conversions to bool
template <typename T>
concept usable_as_condition = requires (T x) { x ? 1 : 0; };

template <typename T>
concept usable_with_not = requires (T x) { !x; };

template <typename T>
concept usable_with_and = requires (T x) { x && true; };

template <typename Source, typename Own, typename Other>
consteval auto check_source(Own own, Other other) -> bool
{
    static_assert(!usable_as_condition<Source>);
    static_assert(!usable_with_not<Source>);
    static_assert(!usable_with_and<Source>);

    return check_rejected<Source>(excluded_types{}) && check_explicit<Source>(own) && check_rejected<Source>(other);
}

template <typename... Sources>
consteval auto check_unsigned() -> bool
{
    return (check_source<Sources>(unsigned_types{}, signed_types{}) && ...);
}

template <typename... Sources>
consteval auto check_signed() -> bool
{
    return (check_source<Sources>(signed_types{}, unsigned_types{}) && ...);
}

static_assert(check_unsigned<u8, u16, u32, u64, u128>());
static_assert(check_unsigned<sat_u8, sat_u16, sat_u32, sat_u64, sat_u128>());
static_assert(check_unsigned<strict_u8, strict_u16, strict_u32, strict_u64, strict_u128>());
static_assert(check_unsigned<basic_u8<wrap_handler>, basic_u16<wrap_handler>, basic_u32<wrap_handler>,
                             basic_u64<wrap_handler>, basic_u128<wrap_handler>>());

static_assert(check_signed<i8, i16, i32, i64, i128>());
static_assert(check_signed<sat_i8, sat_i16, sat_i32, sat_i64, sat_i128>());
static_assert(check_signed<strict_i8, strict_i16, strict_i32, strict_i64, strict_i128>());
static_assert(check_signed<basic_i8<wrap_handler>, basic_i16<wrap_handler>, basic_i32<wrap_handler>,
                           basic_i64<wrap_handler>, basic_i128<wrap_handler>>());

// Bounded types have the same targets, one row per basis
static_assert(check_unsigned<bounded_uint<0U, 100U>, bounded_uint<0U, 1'000U>, bounded_uint<0U, 100'000U>,
                             bounded_uint<0ULL, 5'000'000'000ULL>>());
static_assert(check_signed<bounded_int<-100, 100>, bounded_int<-1'000, 1'000>, bounded_int<-100'000, 100'000>,
                           bounded_int<-5'000'000'000LL, 5'000'000'000LL>>());

// The traits themselves, including the cv-qualified forms
static_assert(detail::fundamental_unsigned_integral<const volatile unsigned>);
static_assert(detail::fundamental_signed_integral<const volatile int>);
static_assert(!detail::fundamental_unsigned_integral<const bool>);
static_assert(!detail::fundamental_signed_integral<const char>);
static_assert(!detail::fundamental_unsigned_integral<unsigned&>);
static_assert(!detail::fundamental_signed_integral<float>);
static_assert(!detail::fundamental_unsigned_integral<int> && !detail::fundamental_signed_integral<unsigned>);

// Bound types
template <auto Min, auto Max>
concept unsigned_bounds = requires { typename bounded_uint<Min, Max>; };

template <auto Min, auto Max>
concept signed_bounds = requires { typename bounded_int<Min, Max>; };

static_assert(unsigned_bounds<0U, 100U>);
static_assert(unsigned_bounds<static_cast<unsigned char>(1), static_cast<unsigned short>(100)>);
static_assert(unsigned_bounds<0UL, 100ULL>);
static_assert(signed_bounds<-1, 100>);
static_assert(signed_bounds<static_cast<signed char>(-1), static_cast<short>(100)>);
static_assert(signed_bounds<-1L, 100LL>);

static_assert(!unsigned_bounds<false, true>);
static_assert(!unsigned_bounds<true, 100U>);
static_assert(!unsigned_bounds<'a', 'z'>);
static_assert(!unsigned_bounds<u8'a', u8'z'>);
static_assert(!unsigned_bounds<u'a', u'z'>);
static_assert(!unsigned_bounds<U'a', U'z'>);
static_assert(!unsigned_bounds<L'a', L'z'>);
static_assert(!signed_bounds<false, true>);
static_assert(!signed_bounds<'a', 'z'>);
static_assert(!signed_bounds<L'a', L'z'>);

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

static_assert(!signed_bounds<0.5, 1.5>);
static_assert(!signed_bounds<-1.5F, 1.5F>);
static_assert(!unsigned_bounds<0.5, 1.5>);

#endif
