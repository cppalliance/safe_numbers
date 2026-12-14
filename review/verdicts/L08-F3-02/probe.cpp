// L08-F3-02 validator probes. One construct per -DCASE=n; the build result is the observation.
#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>

using namespace boost::safe_numbers;
using vec4 = simd::vec<u32, 4>;

// A user type that converts implicitly to the vector
struct holder
{
    vec4 v;
    operator const vec4&() const noexcept { return v; }
};

int main()
{
    vec4 a {std::array<std::uint32_t, 4> {1U, 5U, 3U, 9U}};
    vec4 b {std::array<std::uint32_t, 4> {1U, 4U, 7U, 9U}};
    u32 x {1U};
    u32 y {2U};
    const holder h {b};

#if CASE == 1
    // scalar control: one wrapped operand, comparison and arithmetic
    const bool ok {(x < std::cref(y)) && !(x == std::cref(y)) && (std::cref(x) != y) && static_cast<std::uint32_t>(x + std::ref(y)) == 3U};
    std::printf(ok ? "ok\n" : "FAIL\n");
    return ok ? 0 : 1;
#elif CASE == 2
    // vec, wrapper on the right, non-const wrapper
    const auto m {a == std::ref(b)};
    return m[0] ? 0 : 1;
#elif CASE == 3
    // vec, user type with an implicit conversion to vec
    const auto m {a == h};
    return m[0] ? 0 : 1;
#elif CASE == 4
    // both operands convert: only the hidden friend is viable
    const auto m {h == std::cref(a)};
    return m[0] ? 0 : 1;
#elif CASE == 5
    // arithmetic with one wrapped operand (not covered by the vec.hpp:283 comment)
    const auto s {a + std::ref(b)};
    return static_cast<std::uint32_t>(s[0]) == 2U ? 0 : 1;
#elif CASE == 6
    // the documented workaround: unwrap by hand
    const auto m {a == std::cref(b).get()};
    return m[0] ? 0 : 1;
#elif CASE == 7
    // builtin operand, which the docs promise is rejected with a static_assert (simd.adoc:200)
    const auto m {a == 1U};
    return m[0] ? 0 : 1;
#endif
}
