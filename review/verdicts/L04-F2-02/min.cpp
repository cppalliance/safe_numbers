// L04-F2-02 minimized: what() of the exception thrown by floor(f64{-inf}) in constant
// evaluation versus at runtime, with f64 addition as the control.
// Needs C++26 constexpr exceptions (GCC 16 with -std=c++26).
// Exit 0: texts agree, or the comparison is not available; 1: texts differ; 2: unexpected result.

#include <boost/safe_numbers.hpp>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

#if defined(__cpp_constexpr_exceptions) && __cpp_constexpr_exceptions >= 202411L

using text = std::array<char, 64>;

constexpr auto copy_what(const std::exception& e) -> text
{
    text out {};
    const char* w {e.what()};
    for (std::size_t i {}; w[i] != '\0' && i + 1 < out.size(); ++i)
    {
        out[i] = w[i];
    }
    return out;
}

// Result of std::floor(-inf) is -inf: std::underflow_error (C.CMATH.VALUE.1)
constexpr auto what_of_floor(const double v) -> text
{
    try
    {
        static_cast<void>(floor(f64{v}));
    }
    catch (const std::underflow_error& e)
    {
        return copy_what(e);
    }
    return text {};
}

// Control: -inf + -inf is -inf: std::underflow_error (C.FLOAT.THROW.1)
constexpr auto what_of_add(const double v) -> text
{
    try
    {
        static_cast<void>(f64{v} + f64{v});
    }
    catch (const std::underflow_error& e)
    {
        return copy_what(e);
    }
    return text {};
}

constexpr double neg_inf {-std::numeric_limits<double>::infinity()};

// Constant evaluation: both initializers are constant expressions up to the caught throw
constexpr text ct_floor {what_of_floor(neg_inf)};
constexpr text ct_add {what_of_add(neg_inf)};

int main()
{
    volatile double v_inf {neg_inf};
    const text rt_floor {what_of_floor(v_inf)};
    const text rt_add {what_of_add(v_inf)};

    std::printf("floor(f64{-inf}) constant evaluation: \"%s\"\n", ct_floor.data());
    std::printf("floor(f64{-inf}) runtime:             \"%s\"\n", rt_floor.data());
    std::printf("f64 -inf + -inf  constant evaluation: \"%s\"\n", ct_add.data());
    std::printf("f64 -inf + -inf  runtime:             \"%s\"\n", rt_add.data());

    // Control and runtime text must be the literals the contract derives
    if (std::strcmp(ct_add.data(), "Underflow detected in f64 addition") != 0 ||
        std::strcmp(rt_add.data(), "Underflow detected in f64 addition") != 0 ||
        std::strcmp(rt_floor.data(), "Underflow detected in f64 floor") != 0)
    {
        std::printf("SETUP: control or runtime text is not the expected literal\n");
        return 2;
    }

    if (std::strcmp(ct_floor.data(), "Underflow detected in f64 floor") != 0)
    {
        std::printf("VIOLATION: constant evaluation text differs from the runtime text\n");
        return 1;
    }

    return 0;
}

#else

int main()
{
    std::printf("not available: no constexpr exceptions in this compiler and standard mode\n");
    return 0;
}

#endif
