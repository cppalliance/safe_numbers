// Shape bisect 2: the full cmp_bits body with switchable parts.
#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include <compare>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

template <class T>
[[gnu::noinline]] int cmp_bits(const T a, const T b)
{
    int r {0};
#ifdef P_OPS
    r |= (a == b) ? 1 : 0;
    r |= (a != b) ? 2 : 0;
    r |= (a < b) ? 4 : 0;
    r |= (a <= b) ? 8 : 0;
    r |= (a > b) ? 16 : 0;
    r |= (a >= b) ? 32 : 0;
#endif
    const auto o {a <=> b};
#ifdef P_FOUR
    r |= (o == std::partial_ordering::less) ? 64 : 0;
    r |= (o == std::partial_ordering::greater) ? 128 : 0;
#endif
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;
#ifdef P_IS
    r |= std::is_lt(o) ? 1024 : 0;
    r |= std::is_lteq(o) ? 2048 : 0;
    r |= std::is_gt(o) ? 4096 : 0;
    r |= std::is_gteq(o) ? 8192 : 0;
    r |= std::is_eq(o) ? 16384 : 0;
    r |= std::is_neq(o) ? 32768 : 0;
#endif
#ifdef P_ZERO
    r |= (o <= 0) ? (1 << 16) : 0;
    r |= (o >= 0) ? (1 << 17) : 0;
#endif
#ifdef P_PRED
    r |= isgreater(a, b) ? (1 << 18) : 0;
    r |= isgreaterequal(a, b) ? (1 << 19) : 0;
    r |= isless(a, b) ? (1 << 20) : 0;
    r |= islessequal(a, b) ? (1 << 21) : 0;
    r |= islessgreater(a, b) ? (1 << 22) : 0;
    r |= isunordered(a, b) ? (1 << 23) : 0;
#endif
    return r;
}

int main()
{
    const float nan {std::numeric_limits<float>::quiet_NaN()};
    const int r32 {cmp_bits(f32 {sn::opaque(1.0f)}, f32 {sn::opaque(nan)})};
    const int r64 {cmp_bits(f64 {sn::opaque(1.0)}, f64 {sn::opaque(std::numeric_limits<double>::quiet_NaN())})};
    const int b32 {cmp_bits(sn::opaque(1.0f), sn::opaque(nan))};
    std::printf("f32 0x%x (equiv=%d unordered=%d)  f64 0x%x (equiv=%d unordered=%d)\n", r32, (r32 >> 8) & 1, (r32 >> 9) & 1, r64, (r64 >> 8) & 1, (r64 >> 9) & 1);
    return ((r32 >> 9) & 1) && ((r64 >> 9) & 1) ? 0 : 1;
}
