// L08-F3-02: simd::vec comparisons with an operand that converts implicitly to the same vec.
//
// vec.hpp:283-284 says of the six comparisons: "Same-type comparisons are hidden friends so that
// implicit conversions (e.g. from std::reference_wrapper) work. Each returns a per lane mask."
// The scalar types accept such an operand (C.API.REFWRAP.1, test/test_reference_wrapper_operators.cpp).
//
// Without CONTROL this TU compares a vec with a std::reference_wrapper of a vec of the same type
// and checks every lane of the mask. With -DCONTROL it does the same with the unwrapped vector and
// with the scalar element type through std::reference_wrapper (both must build and pass).
// Prints "VIOLATION: ..." and returns 1 when a mask lane is wrong, returns 0 when all are right.
// When the wrapped comparison does not compile, run.sh reports the violation.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>

using namespace boost::safe_numbers;

int main()
{
    using vec4 = simd::vec<u32, 4>;

    const vec4 a {std::array<std::uint32_t, 4> {1U, 5U, 3U, 9U}};
    const vec4 b {std::array<std::uint32_t, 4> {1U, 4U, 7U, 9U}};
    int bad {};

#ifdef CONTROL
    // The scalar element type through std::reference_wrapper
    const u32 x {1U};
    const u32 y {2U};
    if (!(x < std::cref(y)) || (x == std::cref(y)) || static_cast<std::uint32_t>(x + std::cref(y)) != 3U)
    {
        std::printf("VIOLATION: scalar comparison or addition through std::reference_wrapper\n");
        ++bad;
    }

    const auto eq {a == b};
    const auto ne {a != b};
    const auto lt {a < b};
    const auto le {a <= b};
    const auto gt {a > b};
    const auto ge {a >= b};
    const auto eq_rev {b == a};
#else
    const auto eq {a == std::cref(b)};
    const auto ne {a != std::cref(b)};
    const auto lt {a < std::cref(b)};
    const auto le {a <= std::cref(b)};
    const auto gt {a > std::cref(b)};
    const auto ge {a >= std::cref(b)};
    const auto eq_rev {std::cref(b) == a};
#endif

    for (int i {}; i < 4; ++i)
    {
        const u32 p {a[i]};
        const u32 q {b[i]};
        if (eq[i] != (p == q) || ne[i] != (p != q) || lt[i] != (p < q) || le[i] != (p <= q) ||
            gt[i] != (p > q) || ge[i] != (p >= q) || eq_rev[i] != (q == p))
        {
            std::printf("VIOLATION: lane %d of a comparison mask differs from the scalar comparison\n", i);
            ++bad;
        }
    }

    return bad != 0 ? 1 : 0;
}
