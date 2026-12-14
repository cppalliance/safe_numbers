#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <limits>
using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;
[[gnu::always_inline]] inline u128 guarded_sub(const u128 a, const u128 b)
{
    if (a >= b)
    {
        return a - b;
    }
    return b - a;
}
[[gnu::always_inline]] inline i128 guarded_add(const i128 a, const i128 b)
{
    if (b > i128 {} && a > std::numeric_limits<i128>::max() - b)
    {
        return std::numeric_limits<i128>::max();
    }
    return a + b;
}
[[gnu::noinline]] u128 t1() { return guarded_sub(u128 {U {1U}}, u128 {U {2U}}); }
[[gnu::noinline]] i128 t5() { return guarded_add(std::numeric_limits<i128>::max(), i128 {I {1}}); }
[[gnu::noinline]] u128 t7()
{
    const u128 a {U {UINT64_C(1) << 40, 0U}};
    if (const auto p {checked_mul(a, a)})
    {
        return a * a;
    }
    return std::numeric_limits<u128>::max();
}
[[maybe_unused]] static u128 unused_t8()
{
    u128 f {U {1U}};
    for (unsigned i {2}; i <= 33; ++i)
    {
        f *= u128 {U {i}};
    }
    return f;
}
[[gnu::noinline]] u128 t10()
{
    u128 n {U {10U}};
    while (n != u128 {})
    {
        n -= u128 {U {1U}};
    }
    return n;
}
int main()
{
    const bool ok {t1() == u128 {U {1U}} && t5() == std::numeric_limits<i128>::max() && t7() == std::numeric_limits<u128>::max() &&
                   t8() == u128 {U {UINT64_C(0x688589cc0e9505e), UINT64_C(0x2f2fee5580000000)}} && t10() == u128 {}};
    std::printf(ok ? "all valid\n" : "VALUE MISMATCH\n");
    return ok ? 0 : 1;
}
