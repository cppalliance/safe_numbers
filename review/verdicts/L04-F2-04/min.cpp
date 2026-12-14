// L04-F2-04 validator minimization. No harness headers.
//
// Contract C.POLICY.WIDEN.2 (a): shr<overflow_policy::widen> must be a compile error.
//
// Modes:
//   (no macro)        uses shr<widen>; building at all is the violation (exit 1)
//   -DMIN_CONSTEXPR   count == width in a constexpr initializer; the build must fail
//   -DMIN_RUNTIME     count == width with runtime operands; run under UBSan only
//   -DMIN_CONTROL=sub (or div, mod) the documented neighbors; the build must fail

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <type_traits>

using namespace boost::safe_numbers;

#if defined(MIN_CONSTEXPR)

constexpr auto r {shr<overflow_policy::widen>(u8 {1}, u8 {8})};

int main()
{
    return 0;
}

#elif defined(MIN_RUNTIME)

int main()
{
    volatile std::uint8_t raw_lhs {1};
    volatile std::uint8_t raw_rhs {8};
    const u8 lhs {static_cast<std::uint8_t>(raw_lhs)};
    const u8 rhs {static_cast<std::uint8_t>(raw_rhs)};
    std::printf("before the call\n");
    std::fflush(stdout);
    const auto res {shr<overflow_policy::widen>(lhs, rhs)};
    std::printf("returned %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(res)));
    return 0;
}

#elif defined(MIN_CONTROL)

int main()
{
    const auto res {MIN_CONTROL<overflow_policy::widen>(u8 {4}, u8 {2})};
    static_cast<void>(res);
    return 0;
}

#else

// The call is accepted, is a constant expression for a count below the width,
// and returns the operand type instead of a wider one.
constexpr auto in_range {shr<overflow_policy::widen>(u8 {64}, u8 {3})};
static_assert(std::is_same_v<decltype(in_range), const u8>);
static_assert(in_range == u8 {8});
static_assert(noexcept(shr<overflow_policy::widen>(u8 {64}, u8 {3})));

int main()
{
    volatile std::uint8_t raw_lhs {64};
    volatile std::uint8_t raw_rhs {3};
    const u8 lhs {static_cast<std::uint8_t>(raw_lhs)};
    const u8 rhs {static_cast<std::uint8_t>(raw_rhs)};
    const auto res {shr<overflow_policy::widen>(lhs, rhs)};
    const auto got {static_cast<unsigned>(static_cast<std::uint8_t>(res))};

    // 64 >> 3 == 8
    std::printf("VIOLATION: shr<overflow_policy::widen>(u8{64}, u8{3}) compiled and returned %u (a u8)\n", got);
    return 1;
}

#endif
