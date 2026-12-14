// L02-F3-01 minimized: one runtime i128 * i128 (default), or one u128 * u128 (-DMIN_U128),
// or one i64 * i64 (-DMIN_I64, control). No harness header. Expected values are literals.
// Returns 0 when the product is exact. The claimed violation is a build failure.
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;
using boost::int128::int128;
using boost::int128::uint128;

auto main() -> int
{
    // volatile words keep both halves of each operand away from the optimizer
    volatile std::int64_t minus_one {-1};
    volatile std::uint64_t zero {0U};
    volatile std::uint64_t one {1U};
    volatile std::uint64_t three {3U};
    volatile std::uint64_t six {6U};
    volatile std::uint64_t low_minus_seven {UINT64_C(0xFFFFFFFFFFFFFFF9)};

#if defined(MIN_U128)
    // 2^64 * 3 == 3 * 2^64
    const u128 lhs {uint128 {one, zero}};
    const u128 rhs {uint128 {zero, three}};
    const auto prod {lhs * rhs};
    const auto ok {static_cast<uint128>(prod) == uint128 {UINT64_C(3), UINT64_C(0)}};
#elif defined(MIN_I64)
    // -7 * 6 == -42
    const i64 lhs {static_cast<std::int64_t>(minus_one) * 7};
    const i64 rhs {static_cast<std::int64_t>(six)};
    const auto prod {lhs * rhs};
    const auto ok {static_cast<std::int64_t>(prod) == INT64_C(-42)};
#else
    // -7 * 6 == -42, with -7 built as {high = -1, low = 2^64 - 7}
    const i128 lhs {int128 {minus_one, low_minus_seven}};
    const i128 rhs {int128 {static_cast<std::int64_t>(zero), six}};
    const auto prod {lhs * rhs};
    const auto ok {static_cast<int128>(prod) == int128 {-42}};
#endif

    if (!ok)
    {
        std::printf("VIOLATION: wrong product\n");
        return 1;
    }

    std::printf("ok\n");
    return 0;
}
