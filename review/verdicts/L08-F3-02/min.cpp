// L08-F3-02 validator minimization. No harness headers.
//
// Default build: a vec compared with a std::reference_wrapper of the same vec type.
//   Expected if the conversion named at vec.hpp:283-284 worked: compiles, masks as below.
//   Observed: the build fails on the static_assert at vec.hpp:494 / :502.
// -DUNWRAPPED:    the same comparisons with the plain vec (must build and return 0).
// -DBOTH_WRAPPED: both operands wrapped (builds and returns 0: the hidden friend is reached).

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>

using namespace boost::safe_numbers;
using vec4 = simd::vec<u32, 4>;

int main()
{
    const vec4 a {std::array<std::uint32_t, 4> {1U, 5U, 3U, 9U}};
    const vec4 b {std::array<std::uint32_t, 4> {1U, 4U, 7U, 9U}};

#if defined(UNWRAPPED)
    const auto eq {a == b};
    const auto lt {a < b};
    const auto eq_rev {b == a};
#elif defined(BOTH_WRAPPED)
    const auto eq {std::cref(a) == std::cref(b)};
    const auto lt {std::cref(a) < std::cref(b)};
    const auto eq_rev {std::cref(b) == std::cref(a)};
#else
    const auto eq {a == std::cref(b)};
    const auto lt {a < std::cref(b)};
    const auto eq_rev {std::cref(b) == a};
#endif

    // Literal expectations: 1==1, 5!=4, 3!=7, 9==9; only 3<7
    const bool want_eq[4] {true, false, false, true};
    const bool want_lt[4] {false, false, true, false};

    int bad {};
    for (int i {}; i < 4; ++i)
    {
        if (eq[i] != want_eq[i] || lt[i] != want_lt[i] || eq_rev[i] != want_eq[i])
        {
            std::printf("wrong mask in lane %d\n", i);
            ++bad;
        }
    }

    std::printf(bad == 0 ? "ok\n" : "FAIL\n");
    return bad != 0 ? 1 : 0;
}
