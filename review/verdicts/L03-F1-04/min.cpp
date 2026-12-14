// L03-F1-04 minimized, written independently of the finding's reproducer and of the harness headers.
//
// bounded_float<0.0f, 1.0f> is constructed from a double whose value is above Max = 1.
// f32, the basis type, rejects a double argument at compile time (static_asserts below).
//
// Exit 0: the construction throws std::domain_error.
// Exit 1: the construction is accepted with no error (prints VIOLATION).
// Exit 2: setup problem.

#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

// Controls: the float types reject every argument that is not the exact basis type
static_assert(!std::is_constructible_v<f32, double>);
static_assert(!std::is_constructible_v<f32, int>);
static_assert(!std::is_constructible_v<f32, bool>);
static_assert(!std::is_constructible_v<f64, float>);

int main()
{
    // volatile: the value is not a compile-time constant at the call
    volatile double src {1.0000000001};
    const double arg {src};

    // The argument itself is above Max, compared in double with no rounding
    if (!(arg > 1.0))
    {
        std::printf("setup problem: the argument is not above Max\n");
        return 2;
    }

    // Control: the exact basis type with an out-of-range value throws
    try
    {
        volatile float above {1.5f};
        const bounded_float<0.0f, 1.0f> c(static_cast<float>(above));
        static_cast<void>(c);
        std::printf("setup problem: 1.5f was accepted\n");
        return 2;
    }
    catch (const std::domain_error&)
    {
    }

    try
    {
        const bounded_float<0.0f, 1.0f> b(arg);
        const auto held {static_cast<float>(b)};
        std::printf("VIOLATION: bounded_float<0.0f, 1.0f>(double %.17g) is accepted and holds %.9g (%s 1.0f)\n",
                    arg, static_cast<double>(held), held == 1.0f ? "==" : "!=");
        return 1;
    }
    catch (const std::domain_error&)
    {
        std::printf("ok: throws std::domain_error\n");
        return 0;
    }
}
