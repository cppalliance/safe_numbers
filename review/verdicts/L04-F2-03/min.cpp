// L04-F2-03 validator minimization. No harness headers.
//
// shl<overflow_policy::widen>(lhs, rhs) with bit_width(lhs) + rhs >= N executes
// BOOST_SAFE_NUMBERS_UNREACHABLE (__builtin_unreachable()).
//
//   (no macro)        runtime operands. Under UBSan the marker is reported and the process aborts.
//                     Without a sanitizer the checks below show what the optimizer made of it.
//   -DMIN_CONSTEXPR   one constexpr initializer in the error set. The build must fail, and the
//                     compiler names __builtin_unreachable as the reason.
//
// Exit 0: no violation seen; 1: violation.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

// Controls, both modes: outside the error set the call is a constant expression with the exact value
static_assert(static_cast<std::uint64_t>(shl<overflow_policy::widen>(u8 {1}, u8 {6})) == 64U);
static_assert(static_cast<std::uint64_t>(shl<overflow_policy::widen>(u8 {3}, u8 {5})) == 96U);
static_assert(static_cast<std::uint64_t>(shl<overflow_policy::widen>(u8 {0}, u8 {7})) == 0U);

#if defined(MIN_CONSTEXPR)

// bit_width(1) + 7 == 8 == N: in the error set of C.UINT.SHL.1
constexpr auto r {shl<overflow_policy::widen>(u8 {1}, u8 {7})};

int main()
{
    return 0;
}

#else

// Returns v through a volatile, so the optimizer cannot see the operand
[[gnu::noinline]] std::uint8_t hide(const std::uint8_t v)
{
    volatile std::uint8_t x {v};
    return x;
}

// Calls shl<widen>, discards the result, then says whether the count was 8 or more.
// With defined behavior this either does not return (throw, exit) or returns the true answer.
[[gnu::noinline]] int count_is_8_or_more(const u8 a, const u8 b)
{
    const auto res {shl<overflow_policy::widen>(a, b)};
    static_cast<void>(res);
    return static_cast<std::uint8_t>(b) >= 8U ? 1 : 0;
}

int main()
{
    int violations {};

    // 1. lhs = 3, rhs = 7: exact result 384. Any normal return must carry 384.
    try
    {
        const u8 a {hide(3)};
        const u8 b {hide(7)};
        std::printf("calling shl<widen>(u8{3}, u8{7})\n");
        std::fflush(stdout);
        const auto res {shl<overflow_policy::widen>(a, b)};
        const auto got {static_cast<std::uint64_t>(res)};
        std::printf("  returned %llu in a %zu-byte result, no error reported; exact value 384\n",
                    static_cast<unsigned long long>(got), sizeof(res));
        if (got != 384U)
        {
            std::printf("VIOLATION: shl<widen>(u8{3}, u8{7}) returned %llu with no error, exact value 384\n",
                        static_cast<unsigned long long>(got));
            ++violations;
        }
    }
    catch (const std::exception& e)
    {
        std::printf("  error reported: %s\n", e.what());
    }

    // 2. rhs = 200: after a normal return the count is still 200, so the answer must be 1
    try
    {
        const u8 a {hide(1)};
        const u8 b {hide(200)};
        std::printf("calling shl<widen>(u8{1}, u8{200}), then testing count >= 8\n");
        std::fflush(stdout);
        const auto answer {count_is_8_or_more(a, b)};
        std::printf("  returned normally; count >= 8 evaluated to %d, expected 1\n", answer);
        if (answer != 1)
        {
            std::printf("VIOLATION: after shl<widen>(u8{1}, u8{200}) the test 200 >= 8 is false\n");
            ++violations;
        }
    }
    catch (const std::exception& e)
    {
        std::printf("  error reported: %s\n", e.what());
    }

    return violations != 0 ? 1 : 0;
}

#endif
