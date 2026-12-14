// Natural comparison shapes on f32/f64 and on the bare types, against the expected NaN semantics.
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include <algorithm>
#include <array>
#include <compare>
#include <cstdio>
#include <limits>
#include <tuple>
#include <utility>

using namespace boost::safe_numbers;

template <class T>
struct point
{
    T x;
    T y;
    friend auto operator<=>(const point&, const point&) = default;
    friend bool operator==(const point&, const point&) = default;
};

// each shape returns a small code; expected is computed from the operand classes by ref_*
template <class T> [[gnu::noinline]] int sh_sign(const T a, const T b) { return (a > b) - (a < b); }
template <class T> [[gnu::noinline]] int sh_three(const T a, const T b)
{
    const auto o {a <=> b};
    if (o < 0) { return -1; }
    if (o > 0) { return 1; }
    if (o == 0) { return 0; }
    return 2;
}
template <class T> [[gnu::noinline]] int sh_eq_then_three(const T a, const T b)
{
    if (a == b) { return 0; }
    const auto o {a <=> b};
    return o < 0 ? -1 : o > 0 ? 1 : std::is_eq(o) ? 5 : 2;
}
template <class T> [[gnu::noinline]] int sh_ne_then_three(const T a, const T b)
{
    if (a != b)
    {
        const auto o {a <=> b};
        return o < 0 ? -1 : o > 0 ? 1 : o == 0 ? 5 : 2;
    }
    return 0;
}
template <class T> [[gnu::noinline]] int sh_le_ge(const T a, const T b)
{
    // "equal if neither less nor greater" idiom next to <=>
    const bool le {a <= b};
    const bool ge {a >= b};
    const auto o {a <=> b};
    return (le ? 1 : 0) | (ge ? 2 : 0) | (o == std::partial_ordering::unordered ? 4 : 0) | (std::is_eq(o) ? 8 : 0);
}
template <class T> [[gnu::noinline]] int sh_point_lt(const T a, const T b, const T c, const T d)
{
    const point<T> p {a, b};
    const point<T> q {c, d};
    return (p < q ? 1 : 0) | (p <= q ? 2 : 0) | (p > q ? 4 : 0) | (p >= q ? 8 : 0) | (p == q ? 16 : 0) |
           ((p <=> q) == std::partial_ordering::unordered ? 32 : 0);
}
template <class T> [[gnu::noinline]] int sh_pair(const T a, const T b, const T c, const T d)
{
    const std::pair<T, T> p {a, b};
    const std::pair<T, T> q {c, d};
    return (p < q ? 1 : 0) | (p <= q ? 2 : 0) | (p > q ? 4 : 0) | (p >= q ? 8 : 0) | (p == q ? 16 : 0) |
           ((p <=> q) == std::partial_ordering::unordered ? 32 : 0);
}
template <class T> [[gnu::noinline]] int sh_minmax(const T a, const T b)
{
    const auto [lo, hi] {std::minmax(a, b)};
    return (lo == a ? 1 : 0) | (hi == b ? 2 : 0) | (lo <= hi ? 4 : 0) | ((lo <=> hi) == std::partial_ordering::unordered ? 8 : 0);
}
template <class T> [[gnu::noinline]] int sh_all6_three(const T a, const T b)
{
    int r {0};
    r |= (a == b) ? 1 : 0;
    r |= (a != b) ? 2 : 0;
    r |= (a < b) ? 4 : 0;
    r |= (a <= b) ? 8 : 0;
    r |= (a > b) ? 16 : 0;
    r |= (a >= b) ? 32 : 0;
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;
    return r;
}
template <class T> [[gnu::noinline]] int sh_lt_gt_three(const T a, const T b)
{
    int r {0};
    r |= (a < b) ? 4 : 0;
    r |= (a > b) ? 16 : 0;
    r |= (a >= b) ? 32 : 0;
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;
    return r;
}

template <class T, class B>
void run(const char* ty)
{
    const B nan {std::numeric_limits<B>::quiet_NaN()};
    const B vals[] {B {1}, B {2}, nan};
    for (const B x : vals)
    {
        for (const B y : vals)
        {
            const T a {sn::opaque(x)};
            const T b {sn::opaque(y)};
            std::printf("%-6s (%g,%g): sign=%d three=%d eq3=%d ne3=%d le_ge=0x%x minmax=0x%x all6=0x%03x ltgt=0x%03x pt=0x%02x/0x%02x pair=0x%02x/0x%02x\n", ty,
                        static_cast<double>(x), static_cast<double>(y), sh_sign(a, b), sh_three(a, b), sh_eq_then_three(a, b),
                        sh_ne_then_three(a, b), sh_le_ge(a, b), sh_minmax(a, b), sh_all6_three(a, b), sh_lt_gt_three(a, b),
                        sh_point_lt(a, T {sn::opaque(B {1})}, b, T {sn::opaque(B {1})}),
                        sh_point_lt(T {sn::opaque(B {1})}, a, T {sn::opaque(B {1})}, b),
                        sh_pair(a, T {sn::opaque(B {1})}, b, T {sn::opaque(B {1})}),
                        sh_pair(T {sn::opaque(B {1})}, a, T {sn::opaque(B {1})}, b));
        }
    }
}

int main()
{
    run<f32, float>("f32");
    run<float, float>("float");
    run<f64, double>("f64");
    run<double, double>("double");
    return 0;
}
