// L05-F2-02 minimized (validator). No harness headers.
// Build: -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DCASE=n
// C.CA.DIAG.1 requires a build error on GCC for every CASE below.
//   CASE 0, 10, 11     64-bit controls (documented example shapes)
//   CASE 1 to 8        128-bit forms under test
//   CASE 20, 21        128-bit forms that do fire (show the feature covers 128-bit types)
// If the TU builds, main() shows that the operation fails at runtime.

#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
using ub = boost::int128::uint128;
using sb = boost::int128::int128;

#if CASE == 0
auto f() { return u64{10U} / u64{0U}; }
#elif CASE == 10
auto f() { return i64{std::numeric_limits<std::int64_t>::min()} / i64{-1}; }
#elif CASE == 11
auto f() { return u64{std::numeric_limits<std::uint64_t>::max()} + u64{1U}; }
#elif CASE == 1
auto f() { return u128{ub{10U}} / u128{ub{0U}}; }
#elif CASE == 2
auto f() { return u128{ub{10U}} % u128{ub{0U}}; }
#elif CASE == 3
auto f() { return i128{sb{10}} / i128{sb{0}}; }
#elif CASE == 4
auto f() { return i128{sb{10}} % i128{sb{0}}; }
#elif CASE == 5
auto f() { return i128{std::numeric_limits<sb>::min()} / i128{sb{-1}}; }
#elif CASE == 6
auto f() { return i128{std::numeric_limits<sb>::min()} % i128{sb{-1}}; }
#elif CASE == 7
auto f() { return u128{std::numeric_limits<ub>::max()} + u128{ub{1U}}; }
#elif CASE == 8
auto f() { return 10_u128 / 0_u128; }
#elif CASE == 20
auto f() { return u128{ub{0U}} - u128{ub{1U}}; }
#elif CASE == 21
auto f() { return i128{std::numeric_limits<sb>::max()} + i128{sb{1}}; }
#else
#  error "define CASE"
#endif

int main()
{
    try
    {
        static_cast<void>(f());
        std::printf("CASE %d built and returned a value\n", CASE);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: CASE %d built; at runtime it throws \"%s\"\n", CASE, e.what());
        return 1;
    }
}
