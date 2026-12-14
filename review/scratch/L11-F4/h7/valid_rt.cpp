// Valid frontier operations on constants, evaluated at runtime (the intrinsic paths), all integer
// types. Must build with the macro and print "ok".
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>
using namespace boost::safe_numbers;
using boost::int128::uint128;
using boost::int128::int128;

template <class T, class B>
[[gnu::noinline]] bool unsigned_ok()
{
    const T mx {std::numeric_limits<B>::max()};
    const T one {static_cast<B>(1)};
    const T two {static_cast<B>(2)};
    const T zero {static_cast<B>(0)};
    const T half {static_cast<B>(std::numeric_limits<B>::max() / static_cast<B>(2))};
    bool ok {true};
    ok = ok && (mx - one) + one == mx;
    ok = ok && mx + zero == mx;
    ok = ok && mx / one == mx;
    ok = ok && mx % two == one;
    ok = ok && (mx - mx) == zero;
    ok = ok && half * two == mx - one;
    ok = ok && half + half == mx - one;
    ok = ok && (one << one) == two;
    ok = ok && (mx >> one) == half;
    ok = ok && div_ceil(mx, two) == half + one;
    ok = ok && next_multiple_of(mx - one, two) == mx - one;
    ok = ok && abs_diff(zero, mx) == mx;
    ok = ok && abs_diff(mx, zero) == mx;
    T v {mx};
    v -= one; v += one; v /= one; v *= one; v %= mx;
    ok = ok && v == zero;
    ok = ok && saturating_add(mx, one) == mx && !checked_add(mx, one).has_value() && overflowing_add(mx, one).second;
    ok = ok && !checked_div(one, zero).has_value() && saturating_mul(mx, two) == mx && saturating_sub(zero, one) == zero;
    return ok;
}

template <class T, class B>
[[gnu::noinline]] bool signed_ok()
{
    const T mx {std::numeric_limits<B>::max()};
    const T mn {std::numeric_limits<B>::min()};
    const T one {static_cast<B>(1)};
    const T neg {static_cast<B>(-1)};
    const T zero {static_cast<B>(0)};
    const T two {static_cast<B>(2)};
    bool ok {true};
    ok = ok && mx + mn == neg;
    ok = ok && mn / one == mn;
    ok = ok && mx / neg == mn + one;
    ok = ok && (mn + one) % neg == zero;
    ok = ok && (mn + one) / neg == mx;
    ok = ok && mn % one == zero;
    ok = ok && mn % two == zero;
    ok = ok && mx * neg == mn + one;
    ok = ok && mn * one == mn;
    ok = ok && (mn / two) * two == mn;
    ok = ok && mn - neg == mn + one;
    ok = ok && mx - mx == zero;
    ok = ok && mn - mn == zero;
    ok = ok && zero - mx == mn + one;
    T v {mn};
    v += one; v -= one; v /= one; v *= one; v %= mx;
    ok = ok && v == neg;
    ok = ok && saturating_div(mn, neg) == mx && !checked_div(mn, neg).has_value() && overflowing_div(mn, neg).second;
    ok = ok && !checked_mod(mn, neg).has_value() && !checked_div(one, zero).has_value() && saturating_add(mx, one) == mx && saturating_sub(mn, one) == mn;
    return ok;
}

int main()
{
    bool ok {true};
    ok = ok && unsigned_ok<u8, std::uint8_t>() && unsigned_ok<u16, std::uint16_t>() && unsigned_ok<u32, std::uint32_t>() && unsigned_ok<u64, std::uint64_t>();
    ok = ok && unsigned_ok<u128, uint128>();
    ok = ok && unsigned_ok<strict_u8, std::uint8_t>() && unsigned_ok<strict_u64, std::uint64_t>() && unsigned_ok<strict_u128, uint128>();
    ok = ok && signed_ok<i8, std::int8_t>() && signed_ok<i16, std::int16_t>() && signed_ok<i32, std::int32_t>() && signed_ok<i64, std::int64_t>();
    ok = ok && signed_ok<i128, int128>();
    ok = ok && signed_ok<strict_i8, std::int8_t>() && signed_ok<strict_i64, std::int64_t>() && signed_ok<strict_i128, int128>();
    std::printf(ok ? "ok\n" : "WRONG\n");
    return ok ? 0 : 1;
}
