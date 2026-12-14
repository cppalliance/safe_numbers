// L04-F3-01 minimized by the validator. Public library header and the standard library only.
//
//   min <case>     exit 0: contract holds, 1: contract violated, other: killed or setup problem
//
//   case 1: gcd(i32{MIN}, i32{6})         exact result 2, representable
//   case 2: gcd(i8{-128}, i8{6})          exact result 2, representable
//   case 3: lcm(u32{65536}, u32{65537})   exact result 4295032832, not representable
//   case 4: gcd(i32{MIN}, i32{0})         exact result 2147483648, not representable
//   case 5: gcd(i32{MIN}, i32{6})         as case 1, but with literal operands the optimizer can see
//
// With -DCE_GCD the TU is one constexpr initializer of case 1. It builds only if the call is a
// constant expression. With -DCE_CONTROL the same initializer uses MIN + 1 (exact result 1).

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

#if defined(CE_GCD)

constexpr auto r {gcd(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {6})};
static_assert(r == i32 {2});

int main()
{
    return 0;
}

#elif defined(CE_CONTROL)

constexpr auto r {gcd(i32 {std::numeric_limits<std::int32_t>::min() + 1}, i32 {6})};
static_assert(r == i32 {1});

int main()
{
    return 0;
}

#else

// Operands are read from volatile objects, so nothing is folded at compile time
volatile std::int32_t v_i32_min {std::numeric_limits<std::int32_t>::min()};
volatile std::int32_t v_i32_six {6};
volatile std::int32_t v_i32_zero {0};
volatile std::int8_t v_i8_min {-128};
volatile std::int8_t v_i8_six {6};
volatile std::uint32_t v_u32_a {65536U};
volatile std::uint32_t v_u32_b {65537U};

volatile std::int32_t v_sink {};

// An ordinary runtime call (not a constant expression) with literal operands. Exact result 2.
[[gnu::noinline]] auto gcd_min_six() -> std::int32_t
{
    const i32 a {std::numeric_limits<std::int32_t>::min()};
    const i32 b {6};
    return static_cast<std::int32_t>(gcd(a, b));
}

int main(int argc, char** argv)
{
    const int which {argc > 1 ? std::atoi(argv[1]) : 0};

    try
    {
        if (which == 1)
        {
            const std::int32_t m {v_i32_min};
            const std::int32_t n {v_i32_six};
            const auto g {static_cast<std::int32_t>(gcd(i32 {m}, i32 {n}))};
            std::printf("gcd(i32{MIN}, i32{6}) returned %d, expected 2\n", static_cast<int>(g));
            return g == 2 ? 0 : 1;
        }
        if (which == 2)
        {
            const std::int8_t m {v_i8_min};
            const std::int8_t n {v_i8_six};
            const auto g {static_cast<std::int8_t>(gcd(i8 {m}, i8 {n}))};
            std::printf("gcd(i8{-128}, i8{6}) returned %d, expected 2\n", static_cast<int>(g));
            return g == 2 ? 0 : 1;
        }
        if (which == 3)
        {
            const std::uint32_t m {v_u32_a};
            const std::uint32_t n {v_u32_b};
            const auto l {static_cast<std::uint32_t>(lcm(u32 {m}, u32 {n}))};
            std::printf("VIOLATION: lcm(u32{65536}, u32{65537}) returned %u with no error; exact result 4295032832 does not fit\n",
                        static_cast<unsigned>(l));
            return 1;
        }
        if (which == 4)
        {
            const std::int32_t m {v_i32_min};
            const std::int32_t n {v_i32_zero};
            const auto g {static_cast<std::int32_t>(gcd(i32 {m}, i32 {n}))};
            std::printf("VIOLATION: gcd(i32{MIN}, i32{0}) returned %d with no error; exact result 2147483648 does not fit\n",
                        static_cast<int>(g));
            return 1;
        }
        if (which == 5)
        {
            // The result goes through a volatile object, so the check below sees a definite value
            v_sink = gcd_min_six();
            const std::int32_t g {v_sink};
            if (g != 2)
            {
                std::printf("VIOLATION: gcd(i32{MIN}, i32{6}) with literal operands returned %d with no error; exact result 2\n",
                            static_cast<int>(g));
                return 1;
            }
            std::printf("gcd(i32{MIN}, i32{6}) with literal operands returned 2, expected 2\n");
            return 0;
        }
    }
    catch (const std::exception& e)
    {
        // An error that reaches the caller is conforming for cases 3 and 4 only
        std::printf("threw: %s\n", e.what());
        return (which == 3 || which == 4) ? 0 : 1;
    }

    std::printf("usage: min <1..5>\n");
    return 2;
}

#endif
