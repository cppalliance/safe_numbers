// L03-F1-01, validator minimization. No harness headers.
//
// C.CONV.LIT.3: a _u128 or _i128 token that is not a plain digit string must return its
// language value or throw std::invalid_argument. Exit 1 when a row does neither, else 0.
//
// -DMIN_CONSTANT_OBSERVED: asserts today's wrong values as constants (builds today).
// -DMIN_CONSTANT_EXPECTED: asserts the language values as constants (does not build today).

#include <boost/safe_numbers/literals.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

// The compiler's own reading of the tokens
static_assert(0xFF == 255 && 0XFF == 255 && 0b101 == 5 && 1'000 == 1000 && 1'000'000 == 1000000);
static_assert(1e3 == 1000.0);

namespace
{

// Reads the two words of the basis directly, without library arithmetic or comparison
constexpr auto lo(const u128 v) -> std::uint64_t
{
    return static_cast<boost::int128::uint128>(v).low;
}

constexpr auto hi(const u128 v) -> std::uint64_t
{
    return static_cast<boost::int128::uint128>(v).high;
}

constexpr auto lo(const i128 v) -> std::uint64_t
{
    return static_cast<boost::int128::int128>(v).low;
}

constexpr auto hi(const i128 v) -> std::uint64_t
{
    return static_cast<std::uint64_t>(static_cast<boost::int128::int128>(v).high);
}

int bad {0};

// expected_valid is false for a token that has no integer value: only the exception conforms
template <class F>
void row(const char* what, const bool expected_valid, const std::uint64_t expected, F f)
{
    try
    {
        const auto v {f()};
        if (expected_valid && hi(v) == 0U && lo(v) == expected)
        {
            return;
        }

        ++bad;
        std::printf("VIOLATION: %s returned high=%llu low=%llu, no exception; ", what,
                    static_cast<unsigned long long>(hi(v)), static_cast<unsigned long long>(lo(v)));
        if (expected_valid)
        {
            std::printf("expected %llu or std::invalid_argument\n", static_cast<unsigned long long>(expected));
        }
        else
        {
            std::printf("expected std::invalid_argument\n");
        }
    }
    catch (const std::invalid_argument&)
    {
        // Conforming
    }
    catch (const std::exception& e)
    {
        ++bad;
        std::printf("VIOLATION: %s threw another exception: %s\n", what, e.what());
    }
}

// A pointer the optimizer cannot fold through
auto runtime_text(const char* s) -> const char*
{
    const char* volatile p {s};
    return p;
}

} // namespace

#ifdef MIN_CONSTANT_OBSERVED
static_assert(hi(0xFF_u128) == 0U && lo(0xFF_u128) == 0U);
static_assert(hi(0b101_u128) == 0U && lo(0b101_u128) == 0U);
static_assert(hi(1'000_u128) == 0U && lo(1'000_u128) == 1U);
static_assert(hi(1'000'000_i128) == 0U && lo(1'000'000_i128) == 1U);
static_assert(hi(0xFF_i128) == 0U && lo(0xFF_i128) == 0U);
static_assert(lo(1.5_u128) == 1U && lo(.5_u128) == 0U && lo(1e3_u128) == 1U);
#endif

#ifdef MIN_CONSTANT_EXPECTED
static_assert(hi(0xFF_u128) == 0U && lo(0xFF_u128) == 255U);
#endif

int main()
{
    // Controls: decimal tokens, and the same non-decimal tokens through the 64-bit literal
    row("255_u128", true, 255U, [] { return 255_u128; });
    row("1000_i128", true, 1000U, [] { return 1000_i128; });
    if (static_cast<std::uint64_t>(0xFF_u64) != 255U || static_cast<std::uint64_t>(1'000_u64) != 1000U ||
        static_cast<std::uint64_t>(0b101_u64) != 5U)
    {
        std::printf("control failed: _u64 does not return the language value\n");
        return 2;
    }

    // Hexadecimal and binary prefixes
    row("0xFF_u128", true, 255U, [] { return 0xFF_u128; });
    row("0xFF_i128", true, 255U, [] { return 0xFF_i128; });
    row("0XFF_u128", true, 255U, [] { return 0XFF_u128; });
    row("0b101_u128", true, 5U, [] { return 0b101_u128; });
    row("0b101_i128", true, 5U, [] { return 0b101_i128; });

    // Digit separators
    row("1'000_u128", true, 1000U, [] { return 1'000_u128; });
    row("1'000_i128", true, 1000U, [] { return 1'000_i128; });
    row("1'000'000_u128", true, 1000000U, [] { return 1'000'000_u128; });

    // The same text through a direct operator call with a runtime pointer
    row("operator\"\"_u128(\"0xFF\")", true, 255U, [] { return operator""_u128(runtime_text("0xFF")); });
    row("operator\"\"_i128(\"1'000\")", true, 1000U, [] { return operator""_i128(runtime_text("1'000")); });

    // Floating-form tokens also select the raw operator
    row("1e3_u128", true, 1000U, [] { return 1e3_u128; });
    row("1.5_u128", false, 0U, [] { return 1.5_u128; });
    row(".5_i128", false, 0U, [] { return .5_i128; });

    if (bad != 0)
    {
        std::printf("%d violations\n", bad);
        return 1;
    }

    std::printf("ok\n");
    return 0;
}
