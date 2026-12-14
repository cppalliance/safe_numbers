// Valid constant expressions must stay constant with the macro defined (both compilers).
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdint>
#include <limits>
using namespace boost::safe_numbers;
using boost::int128::uint128;
using boost::int128::int128;

template <class T, class B>
constexpr bool unsigned_ok()
{
    const T mx {std::numeric_limits<B>::max()};
    const T one {static_cast<B>(1)};
    const T two {static_cast<B>(2)};
    const T zero {static_cast<B>(0)};
    return (mx - one) + one == mx && mx / one == mx && mx % two == one && (mx - mx) == zero && (mx / two) * two == mx - one
        && (one << one) == two && (mx >> one) == mx / two && div_ceil(mx, two) == mx / two + one && next_multiple_of(mx - one, two) == mx - one
        && abs_diff(zero, mx) == mx && saturating_add(mx, one) == mx && !checked_add(mx, one).has_value() && overflowing_add(mx, one).second
        && !checked_div(one, zero).has_value() && saturating_mul(mx, two) == mx && saturating_sub(zero, one) == zero;
}

template <class T, class B>
constexpr bool signed_ok()
{
    const T mx {std::numeric_limits<B>::max()};
    const T mn {std::numeric_limits<B>::min()};
    const T one {static_cast<B>(1)};
    const T neg {static_cast<B>(-1)};
    const T zero {static_cast<B>(0)};
    return mx + mn == neg && mn / one == mn && mx / neg == mn + one && (mn + one) % neg == zero && mn % one == zero && mx * neg == mn + one
        && mn - neg == mn + one && saturating_div(mn, neg) == mx && !checked_div(mn, neg).has_value() && overflowing_div(mn, neg).second
        && !checked_mod(mn, neg).has_value() && !checked_div(one, zero).has_value() && saturating_add(mx, one) == mx && saturating_sub(mn, one) == mn;
}

static_assert(unsigned_ok<u8, std::uint8_t>());
static_assert(unsigned_ok<u16, std::uint16_t>());
static_assert(unsigned_ok<u32, std::uint32_t>());
static_assert(unsigned_ok<u64, std::uint64_t>());
static_assert(unsigned_ok<u128, uint128>());
static_assert(unsigned_ok<strict_u32, std::uint32_t>());
static_assert(signed_ok<i8, std::int8_t>());
static_assert(signed_ok<i16, std::int16_t>());
static_assert(signed_ok<i32, std::int32_t>());
static_assert(signed_ok<i64, std::int64_t>());
static_assert(signed_ok<i128, int128>());
static_assert(signed_ok<strict_i32, std::int32_t>());
static_assert(SN_IS_CONSTANT(sat_u8 {static_cast<std::uint8_t>(200)} + sat_u8 {static_cast<std::uint8_t>(100)}));
static_assert(SN_IS_CONSTANT(sat_i8 {static_cast<std::int8_t>(-128)} / sat_i8 {static_cast<std::int8_t>(-1)}));
static_assert(!SN_IS_CONSTANT(u32 {10U} / u32 {0U}));
static_assert(!SN_IS_CONSTANT(i32 {INT32_MIN} / i32 {-1}));
static_assert(!SN_IS_CONSTANT(u8 {static_cast<std::uint8_t>(200)} + u8 {static_cast<std::uint8_t>(100)}));
static_assert(!SN_IS_CONSTANT(sat_u32 {10U} / sat_u32 {0U}));
int main() { return 0; }
