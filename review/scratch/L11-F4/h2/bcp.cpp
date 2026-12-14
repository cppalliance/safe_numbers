// Standalone probe (no library): what __builtin_constant_p answers after inlining for the
// three guard shapes the library uses.
#include <cstdio>
#include <limits>

template <class B>
[[gnu::always_inline]] inline int with_call(const B lhs, const B rhs)
{
    // shape of signed_integer_basis.hpp:2234: the condition calls numeric_limits<B>::min()
    return __builtin_constant_p(!(lhs == std::numeric_limits<B>::min() && rhs == static_cast<B>(-1)));
}

template <class B>
[[gnu::always_inline]] inline int with_local(const B lhs, const B rhs)
{
    constexpr B lowest {std::numeric_limits<B>::min()};
    return __builtin_constant_p(!(lhs == lowest && rhs == static_cast<B>(-1)));
}

template <class B>
[[gnu::always_inline]] inline int with_operands(const B lhs, const B rhs)
{
    return __builtin_constant_p(lhs) && __builtin_constant_p(rhs);
}

template <class B>
[[gnu::always_inline]] inline int zero_cond(const B rhs)
{
    return __builtin_constant_p(rhs != B {0});
}

int main()
{
    std::printf("with_call=%d with_local=%d with_operands=%d zero_cond=%d\n",
                with_call<int>(std::numeric_limits<int>::min(), -1),
                with_local<int>(std::numeric_limits<int>::min(), -1),
                with_operands<int>(std::numeric_limits<int>::min(), -1),
                zero_cond<int>(0));
    return 0;
}
