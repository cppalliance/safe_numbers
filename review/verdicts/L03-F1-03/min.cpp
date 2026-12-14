// L03-F1-03 minimized. No harness headers.
//
// Default build: runtime conversion of the value 5 from i64 to float, int32_t and double.
//   Exit 0: all three return 5. Exit 1: VIOLATION printed.
// -DMIN_CT:   the i64 to float conversion of 5 as a constexpr initializer. If the conversion
//             has no undefined behavior this builds; today it must be rejected.
// -DMIN_CORE: the range-test subexpression alone, no library call: shows that the rejected
//             expression is core-language undefined behavior ([conv.fpint]).
// -DMIN_CTRL: the int32_t and double conversions as constexpr initializers; must build.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>

using boost::safe_numbers::i64;

#ifdef MIN_CT
constexpr float ct_float {static_cast<float>(i64 {std::int64_t {5}})};
#endif

#ifdef MIN_CORE
constexpr auto ct_limit {static_cast<std::int64_t>(std::numeric_limits<float>::max())};
#endif

#ifdef MIN_CTRL
constexpr std::int32_t ct_int32 {static_cast<std::int32_t>(i64 {std::int64_t {5}})};
constexpr double ct_double {static_cast<double>(i64 {std::int64_t {5}})};
static_assert(ct_int32 == 5);
static_assert(ct_double == 5.0);
#endif

int main()
{
    // FLT_MAX is about 3.4e38 and INT64_MAX is about 9.2e18: the cast below line 423 of
    // signed_integer_basis.hpp can not be represented in std::int64_t.
    static_assert(std::numeric_limits<float>::max() > 9.3e18F);
    static_assert(sizeof(float) < sizeof(std::int64_t));

    volatile std::int64_t src {5};
    auto bad {0};

    try
    {
        const i64 x {src};
        const auto r {static_cast<std::int32_t>(x)};
        if (r != 5)
        {
            std::printf("VIOLATION: static_cast<std::int32_t>(i64{5}) returned %d\n", static_cast<int>(r));
            bad = 1;
        }
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: static_cast<std::int32_t>(i64{5}) threw: %s\n", e.what());
        bad = 1;
    }

    try
    {
        const i64 x {src};
        const auto r {static_cast<double>(x)};
        if (r != 5.0)
        {
            std::printf("VIOLATION: static_cast<double>(i64{5}) returned %g\n", r);
            bad = 1;
        }
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: static_cast<double>(i64{5}) threw: %s\n", e.what());
        bad = 1;
    }

    try
    {
        const i64 x {src};
        const auto r {static_cast<float>(x)};
        if (r != 5.0F)
        {
            std::printf("VIOLATION: static_cast<float>(i64{5}) returned %g\n", static_cast<double>(r));
            bad = 1;
        }
        else
        {
            std::printf("static_cast<float>(i64{5}) returned 5\n");
        }
    }
    catch (const std::exception& e)
    {
        std::printf("VIOLATION: static_cast<float>(i64{5}) threw: %s\n", e.what());
        bad = 1;
    }

    std::fflush(stdout);
    return bad;
}
