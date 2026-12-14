// L11-F4-01 validator probe of the cause. No library code.
// Prints what __builtin_constant_p answers, after inlining with constant arguments, for the
// guard argument used at signed_integer_basis.hpp:2234 and for three variations of it.

#include <climits>
#include <cstdio>
#include <limits>

// The argument as written in the library: a call to numeric_limits::min() inside it.
template <typename B>
[[gnu::always_inline]] inline auto guard_with_call(const B lhs, const B rhs) -> int
{
    return __builtin_constant_p(!(lhs == std::numeric_limits<B>::min() && rhs == static_cast<B>(-1)));
}

// The same comparison with no call inside the argument.
template <typename B>
[[gnu::always_inline]] inline auto guard_without_call(const B lhs, const B rhs) -> int
{
    constexpr B min_value {std::numeric_limits<B>::min()};
    return __builtin_constant_p(!(lhs == min_value && rhs == static_cast<B>(-1)));
}

// The operands named one by one, as the zero-divisor check at :2229 does.
template <typename B>
[[gnu::always_inline]] inline auto guard_named_operands(const B lhs, const B rhs) -> int
{
    return __builtin_constant_p(lhs) && __builtin_constant_p(rhs);
}

// The zero-divisor condition.
template <typename B>
[[gnu::always_inline]] inline auto guard_zero_divisor(const B, const B rhs) -> int
{
    return __builtin_constant_p(rhs != B{0});
}

int main()
{
    std::printf("with call inside argument : %d\n", guard_with_call<int>(INT_MIN, -1));
    std::printf("without call              : %d\n", guard_without_call<int>(INT_MIN, -1));
    std::printf("named operands            : %d\n", guard_named_operands<int>(INT_MIN, -1));
    std::printf("zero divisor condition    : %d\n", guard_zero_divisor<int>(INT_MIN, -1));
    return 0;
}
