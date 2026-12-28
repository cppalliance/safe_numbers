// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-23 (S2): on the Windows intrinsic branch an overflowing i64 multiplication on a handler
// type passes 0 to on_error instead of the wrapped product. Finding L05-F1-01
// (needs-msvc-confirmation); reproducer review/verdicts/L05-F1-01/min.cpp.
// Contract C.HANDLER.FALLBACK.1 (a): the fallback handed to on_error for an overflowing
// multiplication is the wrapped product. Passes with GCC and Clang (builtin branch); meant to be
// run with cl.exe x64 and x86, where the intrinsic branch is compiled.
// The same is checked for every overflow of add, sub and mul on every width.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <array>
#include <cstddef>
#include <cstdint>

using namespace boost::safe_numbers;
namespace int128 = boost::int128;

struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_i64 = basic_i64<wrapping_handler>;

// ------------------------------
// What the handler was given
// ------------------------------

int calls {0};
error_kind last_kind {};
int128::uint128 last_value {0U};

struct recording_handler
{
    template <typename T>
    auto on_error(const error_kind kind, const T value, const char*) const noexcept -> T
    {
        ++calls;
        last_kind = kind;
        last_value = static_cast<int128::uint128>(value);
        return value;
    }
};

// ------------------------------
// Model: the low bits of the result, and the side of the range it left
// ------------------------------

enum class side
{
    none,
    above,
    below
};

// MSVC reports the padding that the alignment of uint128 adds
#ifdef _MSC_VER
#  pragma warning(disable : 4324)
#endif

struct outcome
{
    int128::uint128 wrapped;
    side left;
};

template <typename Basis>
inline constexpr int width_of {static_cast<int>(sizeof(Basis)) * 8};

template <typename Basis>
constexpr auto mask() noexcept -> int128::uint128
{
    return ~int128::uint128{0U} >> (128 - width_of<Basis>);
}

// Sign extension of the low bits is what makes a pattern compare with a converted basis value
template <typename Basis>
constexpr auto extend(const int128::uint128 pattern) noexcept -> int128::uint128
{
    return static_cast<int128::uint128>(static_cast<Basis>(pattern));
}

template <typename Basis>
constexpr auto negative_pattern(const int128::uint128 pattern) noexcept -> bool
{
    return (pattern & (int128::uint128{1U} << (width_of<Basis> - 1))) != int128::uint128{0U};
}

enum class operation
{
    add,
    sub,
    mul
};

template <typename Basis>
auto signed_model(const operation op, const Basis lhs, const Basis rhs) -> outcome
{
    const auto a {static_cast<int128::uint128>(lhs)};
    const auto b {static_cast<int128::uint128>(rhs)};
    const auto a_negative {negative_pattern<Basis>(a)};
    const auto b_negative {negative_pattern<Basis>(b)};

    if (op == operation::mul)
    {
        const auto wrapped {extend<Basis>(a * b)};
        const auto a_magnitude {a_negative ? int128::uint128{0U} - a : a};
        const auto b_magnitude {b_negative ? int128::uint128{0U} - b : b};
        const auto negative {a_negative != b_negative};
        const auto limit {(mask<Basis>() >> 1) + int128::uint128{negative ? 1U : 0U}};
        const auto overflows {a_magnitude != int128::uint128{0U} && b_magnitude > limit / a_magnitude};

        return outcome{wrapped, !overflows ? side::none : (negative ? side::below : side::above)};
    }

    const auto wrapped {extend<Basis>(op == operation::add ? a + b : a - b)};
    const auto signs_allow_overflow {op == operation::add ? a_negative == b_negative : a_negative != b_negative};
    const auto overflows {signs_allow_overflow && negative_pattern<Basis>(wrapped) != a_negative};

    return outcome{wrapped, !overflows ? side::none : (a_negative ? side::below : side::above)};
}

template <typename Basis>
auto unsigned_model(const operation op, const Basis lhs, const Basis rhs) -> outcome
{
    const auto a {static_cast<int128::uint128>(lhs)};
    const auto b {static_cast<int128::uint128>(rhs)};
    const auto limit {mask<Basis>()};

    if (op == operation::sub)
    {
        return outcome{(a - b) & limit, b > a ? side::below : side::none};
    }

    if (op == operation::add)
    {
        return outcome{(a + b) & limit, b > limit - a ? side::above : side::none};
    }

    return outcome{(a * b) & limit, a != int128::uint128{0U} && b > limit / a ? side::above : side::none};
}

template <typename Safe>
auto apply(const operation op, const Safe lhs, const Safe rhs) -> Safe
{
    if (op == operation::add)
    {
        return lhs + rhs;
    }

    if (op == operation::sub)
    {
        return lhs - rhs;
    }

    return lhs * rhs;
}

int mismatches {0};

template <typename Safe>
void check(const operation op, const typename Safe::basis_type lhs, const typename Safe::basis_type rhs, const outcome expected)
{
    using basis = typename Safe::basis_type;

    calls = 0;
    last_value = int128::uint128{0U};
    const auto result {static_cast<basis>(apply(op, Safe{lhs}, Safe{rhs}))};

    const auto expected_calls {expected.left == side::none ? 0 : 1};
    const auto expected_kind {expected.left == side::above ? error_kind::overflow : error_kind::underflow};
    const auto fallback_matches {expected_calls == 0 || (last_kind == expected_kind && last_value == expected.wrapped)};

    if (calls != expected_calls || !fallback_matches || static_cast<int128::uint128>(result) != expected.wrapped)
    {
        ++mismatches;
    }
}

// The largest value whose square does not pass the maximum
template <typename Basis>
auto root_of(const int128::uint128 limit) -> Basis
{
    int128::uint128 root {0U};
    for (int bit {width_of<Basis> / 2}; bit >= 0; --bit)
    {
        const auto trial {root | (int128::uint128{1U} << bit)};
        if (trial <= limit / trial)
        {
            root = trial;
        }
    }

    return static_cast<Basis>(root);
}

template <typename Safe>
void check_signed()
{
    using basis = typename Safe::basis_type;

    const auto max {static_cast<basis>(mask<basis>() >> 1)};
    const auto min {static_cast<basis>(-max - static_cast<basis>(1))};
    const auto root {root_of<basis>(mask<basis>() >> 1)};
    const auto one {static_cast<basis>(1)};
    const auto two {static_cast<basis>(2)};
    const auto three {static_cast<basis>(3)};
    const auto half {static_cast<basis>(max / two)};

    const std::array<basis, 18> values {{
        min, static_cast<basis>(min + one), static_cast<basis>(min / two), static_cast<basis>(-root - one),
        static_cast<basis>(-root), static_cast<basis>(-three), static_cast<basis>(-two), static_cast<basis>(-one),
        static_cast<basis>(0), one, two, three, root, static_cast<basis>(root + one), half,
        static_cast<basis>(half + one), static_cast<basis>(max - one), max}};

    for (const auto a : values)
    {
        for (const auto b : values)
        {
            for (const auto op : {operation::add, operation::sub, operation::mul})
            {
                check<Safe>(op, a, b, signed_model<basis>(op, a, b));
            }
        }
    }
}

template <typename Safe>
void check_unsigned()
{
    using basis = typename Safe::basis_type;

    const auto max {static_cast<basis>(mask<basis>())};
    const auto root {root_of<basis>(mask<basis>())};
    const auto one {static_cast<basis>(1U)};
    const auto two {static_cast<basis>(2U)};
    const auto half {static_cast<basis>(max / two)};

    const std::array<basis, 9> values {{
        static_cast<basis>(0U), one, two, root, static_cast<basis>(root + one), half, static_cast<basis>(half + one),
        static_cast<basis>(max - one), max}};

    for (const auto a : values)
    {
        for (const auto b : values)
        {
            for (const auto op : {operation::add, operation::sub, operation::mul})
            {
                check<Safe>(op, a, b, unsigned_model<basis>(op, a, b));
            }
        }
    }
}

// Constant evaluation hands over the wrapped product too
static_assert(wrap_i64{INT64_MAX} * wrap_i64{INT64_C(2)} == wrap_i64{INT64_C(-2)});
static_assert(wrap_i64{INT64_C(-3037000500)} * wrap_i64{INT64_C(3037000500)} == wrap_i64{INT64_C(9223372036709301616)});
static_assert(wrap_i64{INT64_MIN} * wrap_i64{INT64_C(2)} == wrap_i64{INT64_C(0)});
static_assert(wrap_i64{INT64_C(2)} * wrap_i64{INT64_MIN + 1} == wrap_i64{INT64_C(2)});
static_assert(wrap_i64{INT64_C(-3)} * wrap_i64{INT64_MIN + 1} == wrap_i64{INT64_MAX - INT64_C(2)});

int main()
{
    volatile std::int64_t v_max {INT64_MAX};
    volatile std::int64_t v_two {2};
    volatile std::int64_t v_neg {-3037000500LL};
    volatile std::int64_t v_pos {3037000500LL};

    BOOST_TEST(wrap_i64{v_max} * wrap_i64{v_two} == wrap_i64{INT64_C(-2)});
    BOOST_TEST(wrap_i64{v_neg} * wrap_i64{v_pos} == wrap_i64{INT64_C(9223372036709301616)});

    auto acc {wrap_i64{v_max}};
    acc *= wrap_i64{v_two};
    BOOST_TEST(acc == wrap_i64{INT64_C(-2)});

    check_signed<basic_i8<recording_handler>>();
    check_signed<basic_i16<recording_handler>>();
    check_signed<basic_i32<recording_handler>>();
    check_signed<basic_i64<recording_handler>>();
    check_signed<basic_i128<recording_handler>>();
    BOOST_TEST_EQ(mismatches, 0);

    check_unsigned<basic_u8<recording_handler>>();
    check_unsigned<basic_u16<recording_handler>>();
    check_unsigned<basic_u32<recording_handler>>();
    check_unsigned<basic_u64<recording_handler>>();
    check_unsigned<basic_u128<recording_handler>>();
    BOOST_TEST_EQ(mismatches, 0);

    return boost::report_errors();
}
