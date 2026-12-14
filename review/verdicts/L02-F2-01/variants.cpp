// L02-F2-01 validator: other spellings of a constant zero u128 / i128 divisor.
// Build with -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DV=<1..7>. Each must be a build error
// per C.CA.DIAG.1 (a); V=7 is the u64 control for the runtime-dividend form.

#include <boost/safe_numbers.hpp>
#include <cstdio>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
using boost::int128::uint128;
using boost::int128::int128;

#ifndef V
#  define V 1
#endif

#if V == 1
// literal operator
auto f() { return 10_u128 / 0_u128; }
#elif V == 2
// constexpr locals
auto f()
{
    constexpr u128 a {uint128 {10U}};
    constexpr u128 z {uint128 {0U}};
    return a / z;
}
#elif V == 3
// runtime dividend, constant zero divisor (the doc CAUTION form x / u32{0})
auto f(u128 x) { return x / u128 {uint128 {0U}}; }
#elif V == 4
// uint128 built from (high, low)
auto f() { return u128 {uint128 {0U, 10U}} / u128 {uint128 {0U, 0U}}; }
#elif V == 5
// signed, literal operator
auto f() { return 10_i128 / 0_i128; }
#elif V == 6
// compound assignment
auto f()
{
    u128 a {uint128 {10U}};
    a /= u128 {uint128 {0U}};
    return a;
}
#elif V == 7
// control: runtime dividend on u64
auto f(u64 x) { return x / u64 {0U}; }
#else
#  error "V must be 1..7"
#endif

int main()
{
    static_cast<void>(&f);
    std::printf("VIOLATION: V=%d built with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT\n", V);
    return 1;
}
