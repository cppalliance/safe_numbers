// L10-F4-02: the arithmetic compound assignments of the safe integer types (+= -= *= /= %=) reject
// an operand that converts implicitly to the same safe type, although `x op y` accepts it.
// One build per form (-DSN_FORM=n). SN_FORM 0 is the positive control: the binary operators, the
// bitwise compound assignments and the bounded compound assignments with the same operands.
// A form that builds checks `x op= y` against `x op y` and returns 0 when they agree.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>

using namespace boost::safe_numbers;

// A user type that converts implicitly to u32
struct sensor
{
    u32 reading {7U};
    operator u32() const noexcept { return reading; }
};

#ifndef SN_FORM
#define SN_FORM 0
#endif

int main()
{
    u32 a {10U};
    u32 b {3U};
    const std::atomic<u32> shared {b};
    const sensor s {};

#if SN_FORM == 0
    // The same operands are accepted by the binary operators
    const auto sum {a + std::ref(b)};
    const auto diff {a - std::cref(b)};
    const auto prod {a * shared};
    const auto quot {a / s};
    if (sum != u32 {13U} || diff != u32 {7U} || prod != u32 {30U} || quot != u32 {1U})
    {
        std::printf("control failed: binary operators\n");
        return 2;
    }

    // ... by the bitwise compound assignments of the same type
    u32 c {12U};
    c &= std::ref(b);
    c |= std::cref(a);
    c ^= shared;
    c <<= std::ref(b);
    c >>= s;
    if (c != u32 {0U})
    {
        std::printf("control failed: bitwise compound assignments\n");
        return 2;
    }

    // ... and by the compound assignments of the bounded types
    bounded_uint<0U, 100U> x {std::uint8_t {10}};
    bounded_uint<0U, 100U> y {std::uint8_t {3}};
    x += std::ref(y);
    x -= std::cref(y);
    x *= std::ref(y);
    x /= std::ref(y);
    if (x != bounded_uint<0U, 100U> {std::uint8_t {10}})
    {
        std::printf("control failed: bounded compound assignments\n");
        return 2;
    }

    return 0;
#elif SN_FORM == 1
    const auto expected {a + std::ref(b)};
    a += std::ref(b);
    return a == expected ? 0 : 3;
#elif SN_FORM == 2
    const auto expected {a - std::cref(b)};
    a -= std::cref(b);
    return a == expected ? 0 : 3;
#elif SN_FORM == 3
    const auto expected {a * std::ref(b)};
    a *= std::ref(b);
    return a == expected ? 0 : 3;
#elif SN_FORM == 4
    const auto expected {a / std::ref(b)};
    a /= std::ref(b);
    return a == expected ? 0 : 3;
#elif SN_FORM == 5
    const auto expected {a % std::ref(b)};
    a %= std::ref(b);
    return a == expected ? 0 : 3;
#elif SN_FORM == 6
    const auto expected {a + shared};
    a += shared;
    return a == expected ? 0 : 3;
#elif SN_FORM == 7
    const auto expected {a * s};
    a *= s;
    return a == expected ? 0 : 3;
#elif SN_FORM == 8
    i64 c {-17};
    i64 d {5};
    const auto expected {c % std::ref(d)};
    c %= std::ref(d);
    return c == expected ? 0 : 3;
#elif SN_FORM == 9
    sat_u8 c {std::uint8_t {200}};
    sat_u8 d {std::uint8_t {100}};
    const auto expected {c + std::ref(d)};
    c += std::ref(d);
    return c == expected ? 0 : 3;
#elif SN_FORM == 10
    u128 c {boost::int128::uint128 {10U}};
    u128 d {boost::int128::uint128 {3U}};
    const auto expected {c - std::ref(d)};
    c -= std::ref(d);
    return c == expected ? 0 : 3;
#else
#error "unknown SN_FORM"
#endif
}
