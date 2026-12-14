// Validator exploration: which shapes of "guard, then operate" fail to build with the checks on.
// One variant per build: -DV=<n>. Each prints the value and returns 0 when it builds and runs.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;
using boost::int128::int128;
using boost::int128::uint128;

#if V == 1
// i128, constants and guard in one body, no helper
[[gnu::noinline]] bool run()
{
    const i128 a {int128 {INT64_C(1) << 62, 0U}};
    const i128 b {int128 {3}};
    auto r {std::numeric_limits<i128>::max()};
    if (a <= std::numeric_limits<i128>::max() / b)
    {
        r = a * b;
    }
    return r == std::numeric_limits<i128>::max();
}
#elif V == 2
// i128, ordinary function template helper, no inlining attribute
template <class T>
T mul_or_max(const T a, const T b)
{
    if (b == T {} || a <= std::numeric_limits<T>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<T>::max();
}
[[gnu::noinline]] bool run()
{
    return mul_or_max(i128 {int128 {INT64_C(1) << 62, 0U}}, i128 {int128 {3}}) == std::numeric_limits<i128>::max();
}
#elif V == 3
// i128, constexpr non-template helper, no inlining attribute
constexpr i128 mul_or_max(const i128 a, const i128 b)
{
    if (b == i128 {} || a <= std::numeric_limits<i128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<i128>::max();
}
[[gnu::noinline]] bool run()
{
    return mul_or_max(i128 {int128 {INT64_C(1) << 62, 0U}}, i128 {int128 {3}}) == std::numeric_limits<i128>::max();
}
#elif V == 4
// u128, constants and guard in one body, no helper
[[gnu::noinline]] bool run()
{
    const u128 a {uint128 {UINT64_C(1) << 40, 0U}};
    const u128 b {uint128 {UINT64_C(1) << 40, 0U}};
    auto r {std::numeric_limits<u128>::max()};
    if (a <= std::numeric_limits<u128>::max() / b)
    {
        r = a * b;
    }
    return r == std::numeric_limits<u128>::max();
}
#elif V == 5
// u128, ordinary non-template inline helper, no inlining attribute
inline u128 mul_or_max(const u128 a, const u128 b)
{
    if (b == u128 {} || a <= std::numeric_limits<u128>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<u128>::max();
}
[[gnu::noinline]] bool run()
{
    return mul_or_max(u128 {uint128 {UINT64_C(1) << 40, 0U}}, u128 {uint128 {UINT64_C(1) << 40, 0U}}) == std::numeric_limits<u128>::max();
}
#elif V == 6
// u64 behind an opaque guard: the general shape, no 128-bit type involved
[[gnu::noinline]] bool product_fits(const u64 a, const u64 b)
{
    return b == u64 {} || a <= std::numeric_limits<u64>::max() / b;
}
[[gnu::noinline]] bool run()
{
    const u64 a {UINT64_C(1) << 40};
    const u64 b {UINT64_C(1) << 40};
    auto r {std::numeric_limits<u64>::max()};
    if (product_fits(a, b))
    {
        r = a * b;
    }
    return r == std::numeric_limits<u64>::max();
}
#elif V == 7
// u8 behind a runtime flag: the operation is reachable and fails when reached
[[gnu::noinline]] u8 flagged(const bool c)
{
    if (c)
    {
        return u8 {std::uint8_t {200}} + u8 {std::uint8_t {100}};
    }
    return u8 {};
}
[[gnu::noinline]] bool run()
{
    volatile bool c {false};
    return flagged(c) == u8 {};
}
#elif V == 8
// i128 guarded by checked_mul
[[gnu::noinline]] bool run()
{
    const i128 a {int128 {INT64_C(1) << 62, 0U}};
    const i128 b {int128 {3}};
    auto r {std::numeric_limits<i128>::max()};
    if (checked_mul(a, b))
    {
        r = a * b;
    }
    return r == std::numeric_limits<i128>::max();
}
#elif V == 9
// i64 twin of V1
[[gnu::noinline]] bool run()
{
    const i64 a {INT64_C(1) << 62};
    const i64 b {INT64_C(3)};
    auto r {std::numeric_limits<i64>::max()};
    if (a <= std::numeric_limits<i64>::max() / b)
    {
        r = a * b;
    }
    return r == std::numeric_limits<i64>::max();
}
#elif V == 10
// i128 addition behind a subtraction guard: no division involved
[[gnu::noinline]] bool run()
{
    const i128 a {std::numeric_limits<i128>::max()};
    const i128 b {int128 {1}};
    auto r {std::numeric_limits<i128>::max()};
    if (a <= std::numeric_limits<i128>::max() - b)
    {
        r = a + b;
    }
    return r == std::numeric_limits<i128>::max();
}
#else
#  error "V"
#endif

int main()
{
    try
    {
        const bool ok {run()};
        std::printf("V%d: ran, no exception, guarded value %s\n", V, ok ? "as expected" : "WRONG");
        return ok ? 0 : 3;
    }
    catch (const std::exception& e)
    {
        std::printf("V%d: exception %s\n", V, e.what());
        return 4;
    }
}
