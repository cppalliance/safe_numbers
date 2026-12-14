// Minimal: f32 <=> with a NaN operand at gcc -O2
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include <compare>
#include <cstdio>
#include <cstdint>
#include <bit>
#include <limits>

using namespace boost::safe_numbers;

template <class T>
[[gnu::noinline]] const char* ord(const T a, const T b)
{
    const auto o {a <=> b};
    if (o == std::partial_ordering::less) { return "less"; }
    if (o == std::partial_ordering::greater) { return "greater"; }
    if (o == std::partial_ordering::equivalent) { return "equivalent"; }
    if (o == std::partial_ordering::unordered) { return "unordered"; }
    return "???";
}

template <class T>
[[gnu::noinline]] bool is_unordered(const T a, const T b)
{
    return (a <=> b) == std::partial_ordering::unordered;
}

template <class T>
[[gnu::noinline]] bool is_equiv(const T a, const T b)
{
    return (a <=> b) == std::partial_ordering::equivalent;
}

template <class T>
[[gnu::noinline]] bool iseq(const T a, const T b)
{
    return std::is_eq(a <=> b);
}

template <class T>
[[gnu::noinline]] bool lteq(const T a, const T b)
{
    return (a <=> b) <= 0;
}

template <class T>
[[gnu::noinline]] bool gteq(const T a, const T b)
{
    return std::is_gteq(a <=> b);
}

template <class T>
[[gnu::noinline]] std::partial_ordering raw(const T a, const T b)
{
    return a <=> b;
}

int main()
{
    const float nan {std::numeric_limits<float>::quiet_NaN()};
    const float vals[] {1.0f, 0.0f, -1.0f, 1e-45f, -1e-45f, nan, std::numeric_limits<float>::infinity()};
    for (const float x : vals)
    {
        for (const float y : {nan, 1.0f})
        {
            const auto xo {sn::opaque(x)};
            const auto yo {sn::opaque(y)};
            std::printf("f32   %g <=> %g: ord=%s unordered=%d equiv=%d is_eq=%d (<=0)=%d is_gteq=%d rawbyte=%d\n", x, y,
                        ord(f32 {xo}, f32 {yo}), is_unordered(f32 {xo}, f32 {yo}), is_equiv(f32 {xo}, f32 {yo}),
                        iseq(f32 {xo}, f32 {yo}), lteq(f32 {xo}, f32 {yo}), gteq(f32 {xo}, f32 {yo}),
                        static_cast<int>(std::bit_cast<signed char>(raw(f32 {xo}, f32 {yo}))));
            std::printf("float %g <=> %g: ord=%s unordered=%d equiv=%d is_eq=%d (<=0)=%d is_gteq=%d rawbyte=%d\n", x, y,
                        ord(xo, yo), is_unordered(xo, yo), is_equiv(xo, yo), iseq(xo, yo), lteq(xo, yo), gteq(xo, yo),
                        static_cast<int>(std::bit_cast<signed char>(raw(xo, yo))));
        }
    }
    return 0;
}
