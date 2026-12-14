// L02-F3-01: a program that multiplies two i128 values must build and return the exact product.
// With Clang 18 on Linux aarch64 (libgcc) it does not link, and with Clang 18 on s390x it does
// not compile; run.sh turns that build failure into exit 1. Where the program builds, it checks
// the values and returns 0.
// Controls (one of): -DSN_CONTROL_U128 multiplies u128 only, -DSN_CONTROL_I64 multiplies i64 only,
// -DSN_CONTROL_CHECKED uses only checked_mul and overflowing_mul on i128.
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;
using boost::int128::int128;
using boost::int128::uint128;

// Keeps the operands away from the constant folder (no harness header needed).
template <typename T>
[[gnu::noinline]] auto hide(T v) -> T
{
    volatile int zero {0};
    return zero == 0 ? v : T {};
}

#if defined(SN_CONTROL_U128)

auto main() -> int
{
    const uint128 two_100 {UINT64_C(1) << 36, 0};
    const uint128 two_20 {0, UINT64_C(1) << 20};
    const uint128 two_120 {UINT64_C(1) << 56, 0};
    const uint128 two_30 {0, UINT64_C(1) << 30};
    int violations {0};

    const u128 q {hide(u128 {two_100}) * hide(u128 {two_20})};
    if (static_cast<uint128>(q) != two_120)
    {
        std::printf("VIOLATION: u128{2^100} * u128{2^20} != 2^120\n");
        ++violations;
    }

    bool threw {false};
    try
    {
        const u128 r {hide(u128 {two_100}) * hide(u128 {two_30})};
        static_cast<void>(r);
    }
    catch (const std::overflow_error&)
    {
        threw = true;
    }
    if (!threw)
    {
        std::printf("VIOLATION: u128{2^100} * u128{2^30} did not throw std::overflow_error\n");
        ++violations;
    }

    if (violations == 0)
    {
        std::printf("ok: u128 multiplication builds and returns the exact results\n");
    }

    return violations == 0 ? 0 : 1;
}

#elif defined(SN_CONTROL_CHECKED)

auto main() -> int
{
    const int128 two_100 {INT64_C(1) << 36, 0};
    const int128 two_20 {0, UINT64_C(1) << 20};
    const int128 two_120 {INT64_C(1) << 56, 0};
    const int128 two_30 {0, UINT64_C(1) << 30};
    int violations {0};

    const auto c {checked_mul(hide(i128 {two_100}), hide(i128 {two_20}))};
    if (!c.has_value() || static_cast<int128>(*c) != two_120)
    {
        std::printf("VIOLATION: checked_mul(i128{2^100}, i128{2^20}) != 2^120\n");
        ++violations;
    }

    if (checked_mul(hide(i128 {two_100}), hide(i128 {two_30})).has_value())
    {
        std::printf("VIOLATION: checked_mul(i128{2^100}, i128{2^30}) is engaged\n");
        ++violations;
    }

    const auto o {overflowing_mul(hide(i128 {two_100}), hide(i128 {two_30}))};
    if (!o.second || static_cast<int128>(o.first) != int128 {0})
    {
        std::printf("VIOLATION: overflowing_mul(i128{2^100}, i128{2^30}) != (0, true)\n");
        ++violations;
    }

    if (violations == 0)
    {
        std::printf("ok: checked_mul and overflowing_mul of i128 build and return the exact results\n");
    }

    return violations == 0 ? 0 : 1;
}

#elif defined(SN_CONTROL_I64)

auto main() -> int
{
    int violations {0};

    const i64 q {hide(i64 {INT64_C(1) << 40}) * hide(i64 {INT64_C(-1) << 20})};
    if (static_cast<std::int64_t>(q) != -(INT64_C(1) << 60))
    {
        std::printf("VIOLATION: i64{2^40} * i64{-2^20} != -2^60\n");
        ++violations;
    }

    bool threw {false};
    try
    {
        const i64 r {hide(i64 {INT64_C(1) << 40}) * hide(i64 {INT64_C(1) << 30})};
        static_cast<void>(r);
    }
    catch (const std::overflow_error&)
    {
        threw = true;
    }
    if (!threw)
    {
        std::printf("VIOLATION: i64{2^40} * i64{2^30} did not throw std::overflow_error\n");
        ++violations;
    }

    if (violations == 0)
    {
        std::printf("ok: i64 multiplication builds and returns the exact results\n");
    }

    return violations == 0 ? 0 : 1;
}

#else

struct wrapping_handler
{
    constexpr auto on_error(error_kind, const int128 fallback, const char*) const noexcept -> int128
    {
        return fallback;
    }
};

auto main() -> int
{
    int violations {0};

    const int128 two_100 {INT64_C(1) << 36, 0};     // 2^100
    const int128 two_20 {0, UINT64_C(1) << 20};     // 2^20
    const int128 two_120 {INT64_C(1) << 56, 0};     // 2^120
    const int128 two_30 {0, UINT64_C(1) << 30};     // 2^30: 2^100 * 2^30 = 2^130 does not fit
    const int128 max_i128 {INT64_MAX, UINT64_MAX};  // 2^127 - 1

    // Throwing operator: exact product, and std::overflow_error past the range
    const i128 p {hide(i128 {int128 {-7}}) * hide(i128 {int128 {6}})};
    if (static_cast<int128>(p) != int128 {-42})
    {
        std::printf("VIOLATION: i128{-7} * i128{6} != -42\n");
        ++violations;
    }

    const i128 q {hide(i128 {two_100}) * hide(i128 {two_20})};
    if (static_cast<int128>(q) != two_120)
    {
        std::printf("VIOLATION: i128{2^100} * i128{2^20} != 2^120\n");
        ++violations;
    }

    bool threw {false};
    try
    {
        const i128 r {hide(i128 {two_100}) * hide(i128 {two_30})};
        static_cast<void>(r);
    }
    catch (const std::overflow_error&)
    {
        threw = true;
    }
    if (!threw)
    {
        std::printf("VIOLATION: i128{2^100} * i128{2^30} did not throw std::overflow_error\n");
        ++violations;
    }

    // Saturating type and named function
    const sat_i128 s {hide(sat_i128 {two_100}) * hide(sat_i128 {two_30})};
    if (static_cast<int128>(s) != max_i128)
    {
        std::printf("VIOLATION: sat_i128{2^100} * sat_i128{2^30} != MAX\n");
        ++violations;
    }

    const i128 t {saturating_mul(hide(i128 {two_100}), hide(i128 {two_30}))};
    if (static_cast<int128>(t) != max_i128)
    {
        std::printf("VIOLATION: saturating_mul(i128{2^100}, i128{2^30}) != MAX\n");
        ++violations;
    }

    // Handler type: the fallback is the wrapped product, 2^130 mod 2^128 = 0
    using wrap_i128 = basic_i128<wrapping_handler>;
    const wrap_i128 w {hide(wrap_i128 {two_100}) * hide(wrap_i128 {two_30})};
    if (static_cast<int128>(w) != int128 {0})
    {
        std::printf("VIOLATION: wrapping handler product of 2^100 and 2^30 != 0\n");
        ++violations;
    }

    // Strict type on a success input
    const strict_i128 u {hide(strict_i128 {two_100}) * hide(strict_i128 {two_20})};
    if (static_cast<int128>(u) != two_120)
    {
        std::printf("VIOLATION: strict_i128{2^100} * strict_i128{2^20} != 2^120\n");
        ++violations;
    }

    if (violations == 0)
    {
        std::printf("ok: i128 multiplication builds and returns the exact results\n");
    }

    return violations == 0 ? 0 : 1;
}

#endif
