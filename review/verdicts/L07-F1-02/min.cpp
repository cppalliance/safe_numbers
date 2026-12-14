// L07-F1-02 validator minimum: a float literal that is not the target value nearest to its token.
// Expected values are literal hex floats, confirmed with exact cpp_int arithmetic (exact.cpp).
// Returns 1 when a literal differs from the correctly rounded token, 0 otherwise.
// 53-bit long double (arm64 macOS): the _f32 row differs. 64-bit (x86-64 Linux): the _f64 row differs.

#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <cfloat>
#include <cstdio>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

// Constant-evaluated copies, so the result does not depend on the run-time FPU
constexpr auto ct_a {1.0000000596046448_f32};
constexpr auto ct_b {0.939637_f64};

int main()
{
    auto differs {0};
    std::printf("LDBL_MANT_DIG = %d\n", LDBL_MANT_DIG);

    // The token is above the midpoint 1 + 2^-24, so the nearest float is 1 + 2^-23
    const auto a {static_cast<float>(1.0000000596046448_f32)};
    if (a != 0x1.000002p+0f || static_cast<float>(ct_a) != 0x1.000002p+0f)
    {
        ++differs;
        std::printf("VIOLATION: 1.0000000596046448_f32 is %a (constexpr %a), nearest float to the token is 0x1.000002p+0\n",
                    static_cast<double>(a), static_cast<double>(static_cast<float>(ct_a)));
    }

    // Nearest double to 0.939637 is 0x1.e11819d2391d5p-1
    const auto b {static_cast<double>(0.939637_f64)};
    if (b != 0x1.e11819d2391d5p-1 || static_cast<double>(ct_b) != 0x1.e11819d2391d5p-1)
    {
        ++differs;
        std::printf("VIOLATION: 0.939637_f64 is %a (constexpr %a), nearest double to the token is 0x1.e11819d2391d5p-1\n",
                    b, static_cast<double>(ct_b));
    }

    // Same comparison against the builtin literals with the same tokens
    std::printf("1.0000000596046448_f32 == f32{1.0000000596046448f}: %d\n",
                static_cast<int>(1.0000000596046448_f32 == f32 {1.0000000596046448f}));
    std::printf("0.939637_f64 == f64{0.939637}: %d\n", static_cast<int>(0.939637_f64 == f64 {0.939637}));

    return differs == 0 ? 0 : 1;
}
